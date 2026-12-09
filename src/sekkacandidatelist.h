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
void sekka_free_string(char *str);
int sekka_context_get_page_start(SekkaContextFfi *ctx);
int sekka_context_get_page_candidate_count(SekkaContextFfi *ctx);
int sekka_context_get_page_count(SekkaContextFfi *ctx);
int sekka_context_get_current_page(SekkaContextFfi *ctx);
char *sekka_context_get_page_label(SekkaContextFfi *ctx, int position);
int sekka_context_next_page(SekkaContextFfi *ctx);
int sekka_context_prev_page(SekkaContextFfi *ctx);
int sekka_context_select_page(SekkaContextFfi *ctx, int page);
}

namespace fcitx {

/// Sekka candidate list
///
/// Implements fcitx5's CandidateList, CursorMovableCandidateList and
/// PageableCandidateList. It fetches candidates from libsekka's SekkaContextFfi and
/// displays them.
///
/// M013/M024: the page shown, its candidates, their labels (`a. `, `1. ` and so on) and
/// the page moves of the UI all come from libsekka's page functions; this list holds no
/// page arithmetic of its own and only mirrors what libsekka returns.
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

    /// The list is a snapshot of libsekka's candidate window page when it is built (and
    /// again after a page or cursor move made through it).
    explicit SekkaCandidateList(
        SekkaContextFfi *ctx, SelectCallback onSelect = {},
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
    /// Reads the page of libsekka's candidate window - its head, candidates, labels,
    /// page count and current page - and the selected candidate.
    void loadCandidates();

    /// Performs a click commit. `absoluteIndex` is the absolute position among all
    /// candidates (not the position within the page).
    void selectAt(int absoluteIndex);

    /// Shows the page libsekka now holds and runs the callback, after a page or cursor
    /// move from the UI has changed libsekka's selection. Does nothing when `moved` is
    /// false (libsekka changed nothing).
    void afterMove(bool moved);

    SekkaContextFfi *ctx_;
    /// libsekka's selected candidate (absolute index), -1 when none.
    int selectedIndex_ = -1;
    /// The absolute index of the first candidate on the page, as libsekka returned it.
    int pageHead_ = 0;
    /// The page count and the current page, as libsekka returned them.
    int pageCount_ = 0;
    int currentPage_ = 0;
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
