// SPDX-FileCopyrightText: 2026 yuta <yusabo90002@gmail.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

// sekkacandidatelist.h - header of the Sekka candidate list implementation
#ifndef SEKKA_CANDIDATE_LIST_H
#define SEKKA_CANDIDATE_LIST_H

#include <fcitx/candidatelist.h>

#include <functional>
#include <string>
#include <vector>

// Forward declarations of the libsekka C ABI
extern "C" {
struct SekkaContextFfi;
int sekka_context_get_candidate_count(SekkaContextFfi *ctx);
int sekka_context_get_candidates(SekkaContextFfi *ctx, char **candidates,
                                  int max_count, int offset);
void sekka_context_select_candidate(SekkaContextFfi *ctx, int index);
void sekka_context_confirm_candidate(SekkaContextFfi *ctx);
int sekka_context_get_candidate_index(SekkaContextFfi *ctx);
void sekka_free_candidate_list(char **candidates, int count);
}

namespace fcitx {

/// Sekka candidate list
///
/// Implements fcitx5's CandidateList, CursorMovableCandidateList and
/// PageableCandidateList. It fetches candidates from libsekka's SekkaContextFfi and
/// displays them.
///
/// M013: one page holds as many candidates as there are selection keys, each candidate
/// is labeled with its key (`a. `, `1. ` and so on), and the page shown is the one that
/// holds libsekka's selected candidate. Which candidate a label key or a page key picks
/// is decided by libsekka; this list only mirrors it.
class SekkaCandidateList : public CandidateList,
                           public CursorMovableCandidateList,
                           public PageableCandidateList {
public:
    /// Callback invoked after a click commit (D-116).
    ///
    /// `select()` is a const member, and the candidate list itself can be replaced
    /// through the callback (via `InputPanel::setCandidateList()`), so rather than
    /// giving this class a direct dependency on `SekkaState` (which owns the committed
    /// output and the preedit update), the caller (`SekkaState::updatePreedit()`)
    /// injects a function object. That lets this file avoid including `sekka.h` (the
    /// definitions of `SekkaState`/`SekkaEngine`) altogether, so ctest can unit-test it
    /// without linking `sekka.cpp` (which needs `Instance`/`InputContextManager`).
    ///
    /// M013: the same callback also runs after a page move from the UI (`next()`,
    /// `prev()`, `setPage()`), which moves libsekka's selection to the head of the new
    /// page, so the preedit and the rebuilt list follow libsekka.
    using SelectCallback = std::function<void()>;

    /// The selection keys libsekka uses before any are set (`sekka_context_new`).
    static constexpr const char *kDefaultSelectionKeys = "asdfjkl";

    /// `selectionKeys` must be the string passed to `sekka_context_set_selection_keys`
    /// for `ctx`; an empty string falls back to `kDefaultSelectionKeys`.
    explicit SekkaCandidateList(
        SekkaContextFfi *ctx, SelectCallback onSelect = {},
        const std::string &selectionKeys = kDefaultSelectionKeys,
        CandidateLayoutHint layout = CandidateLayoutHint::Vertical);

    // CandidateList
    const Text &label(int idx) const override;
    const CandidateWord &candidate(int idx) const override;
    int size() const override;
    int cursorIndex() const override;
    CandidateLayoutHint layoutHint() const override;

    // CursorMovableCandidateList
    void prevCandidate() override;
    void nextCandidate() override;

    // PageableCandidateList
    bool hasPrev() const override;
    bool hasNext() const override;
    void prev() override;
    void next() override;

    bool usedNextBefore() const override { return false; }
    int totalPages() const override;
    int currentPage() const override;
    void setPage(int page) override;

private:
    /// Loads the candidates of the current page
    void loadCandidates();

    /// Performs a click commit. `absoluteIndex` is the absolute position among all
    /// candidates (not the position within the page).
    void selectAt(int absoluteIndex);

    /// Moves libsekka's selection to the head of the page starting at `start` (a page
    /// move from the UI) and shows that page.
    void moveToPage(int start);

    SekkaContextFfi *ctx_;
    int totalSize_;
    int cursorIndex_;
    int pageStart_;
    std::string selectionKeys_;
    int pageSize_;
    CandidateLayoutHint layout_;
    SelectCallback onSelect_;

    /// Wrapper around a candidate word
    class SekkaCandidateWord : public CandidateWord {
    public:
        SekkaCandidateWord(const std::string &text, SekkaCandidateList *owner,
                           int absoluteIndex);
        void select(InputContext *ic) const override;

    private:
        SekkaCandidateList *owner_;
        int absoluteIndex_;
    };

    std::vector<Text> labels_;
    std::vector<std::unique_ptr<SekkaCandidateWord>> candidates_;
};

} // namespace fcitx

#endif // SEKKA_CANDIDATE_LIST_H
