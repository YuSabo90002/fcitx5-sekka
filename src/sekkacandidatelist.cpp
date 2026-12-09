// SPDX-FileCopyrightText: 2026 yuta <yusabo90002@gmail.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

// sekkacandidatelist.cpp - Sekka candidate list implementation
#include "sekkacandidatelist.h"

#include <cstring>
#include <string>

namespace fcitx {

// === SekkaCandidateWord implementation ===

SekkaCandidateList::SekkaCandidateWord::SekkaCandidateWord(
    const std::string &text, SekkaCandidateList *owner, int absoluteIndex)
    : owner_(owner), absoluteIndex_(absoluteIndex) {
    setText(Text(text));
}

void SekkaCandidateList::SekkaCandidateWord::select(
    InputContext * /*ic*/) const {
    if (owner_) {
        owner_->selectAt(absoluteIndex_);
    }
}

// === SekkaCandidateList implementation ===

SekkaCandidateList::SekkaCandidateList(SekkaContextFfi *ctx,
                                       SelectCallback onSelect,
                                       CandidateLayoutHint layout)
    : ctx_(ctx), layout_(layout), onSelect_(std::move(onSelect)) {
    setPageable(this);
    setCursorMovable(this);
    loadCandidates();
}

void SekkaCandidateList::loadCandidates() {
    labels_.clear();
    candidates_.clear();
    selectedIndex_ = -1;
    pageHead_ = 0;
    pageCount_ = 0;
    currentPage_ = 0;

    if (!ctx_) {
        return;
    }

    // M024: the page holding libsekka's selected candidate (D-08, M013) and everything
    // about it is read from libsekka; while the window is closed the page start is -1
    // and the counts are 0, which leaves the list empty.
    const int head = sekka_context_get_page_start(ctx_);
    const int count = sekka_context_get_page_candidate_count(ctx_);
    if (head < 0 || count <= 0) {
        return;
    }
    selectedIndex_ = sekka_context_get_candidate_index(ctx_);
    pageHead_ = head;
    pageCount_ = sekka_context_get_page_count(ctx_);
    currentPage_ = sekka_context_get_current_page(ctx_);

    // Each candidate is labeled with the label libsekka gives its position (the
    // selection key at that position in fcitx5's "key-dot-space" form), since
    // pressing that key commits it.
    for (int i = 0; i < count; ++i) {
        char *label = sekka_context_get_page_label(ctx_, i);
        labels_.emplace_back(Text(label ? std::string(label) : std::string()));
        if (label) {
            sekka_free_string(label);
        }
    }

    // Fetch the candidates of the page from libsekka.
    std::vector<char *> rawCandidates(count, nullptr);
    int fetched =
        sekka_context_get_candidates(ctx_, rawCandidates.data(), count, pageHead_);

    for (int i = 0; i < fetched; ++i) {
        std::string text;
        if (rawCandidates[i]) {
            text = rawCandidates[i];
        }
        candidates_.emplace_back(
            std::make_unique<SekkaCandidateWord>(text, this, pageHead_ + i));
    }

    // Pad the remainder with empty candidates.
    for (int i = fetched; i < count; ++i) {
        candidates_.emplace_back(
            std::make_unique<SekkaCandidateWord>("", this, pageHead_ + i));
    }

    // Free the strings.
    sekka_free_candidate_list(rawCandidates.data(), fetched);
}

void SekkaCandidateList::selectAt(int absoluteIndex) {
    if (!ctx_) {
        return;
    }
    // sekka_context_select_candidate takes an absolute index
    // (libsekka/src/capi.rs:836-849 compares it against get_candidates().len()).
    // Passing the position within the page would select a different candidate from the
    // second page on (T-05-03-03).
    // It returns without doing anything when state != Selecting, so a click arriving
    // outside reselection is harmless: confirm_candidate merely calls finalize_staged
    // (see the comment at capi.rs:825-839).
    sekka_context_select_candidate(ctx_, absoluteIndex);
    sekka_context_confirm_candidate(ctx_);
    // The callback is always invoked exactly once, at the very end, and nothing touches
    // this object's own members after it returns. The callback can replace the candidate
    // list itself through InputPanel::setCandidateList(). fcitx5's
    // InputPanel::candidateList() returns a std::shared_ptr<CandidateList>
    // (5.1.16 inputpanel.h:67), so the object stays alive while the UI holds it, but the
    // code is written not to rely on that discipline (T-05-03-02).
    if (onSelect_) {
        onSelect_();
    }
}

const Text &SekkaCandidateList::label(int idx) const {
    return labels_.at(idx);
}

const CandidateWord &SekkaCandidateList::candidate(int idx) const {
    return *candidates_.at(idx);
}

int SekkaCandidateList::size() const {
    return static_cast<int>(candidates_.size());
}

int SekkaCandidateList::cursorIndex() const {
    // libsekka's page always holds its selected candidate, so the cursor is that
    // candidate's position on the page (-1 when nothing is selected).
    if (selectedIndex_ < pageHead_ || selectedIndex_ >= pageHead_ + size()) {
        return -1;
    }
    return selectedIndex_ - pageHead_;
}

CandidateLayoutHint SekkaCandidateList::layoutHint() const { return layout_; }

void SekkaCandidateList::afterMove(bool moved) {
    if (!moved) {
        return;
    }
    loadCandidates();
    // As in selectAt(): the callback runs last and nothing touches this object after it,
    // since it can replace the candidate list itself.
    if (onSelect_) {
        onSelect_();
    }
}

void SekkaCandidateList::prevCandidate() {
    // libsekka ignores a negative index or one past its last candidate and changes
    // nothing, so no bound is checked here.
    if (!ctx_) {
        return;
    }
    const int before = sekka_context_get_candidate_index(ctx_);
    if (before < 0) {
        return;
    }
    sekka_context_select_candidate(ctx_, before - 1);
    afterMove(sekka_context_get_candidate_index(ctx_) != before);
}

void SekkaCandidateList::nextCandidate() {
    if (!ctx_) {
        return;
    }
    const int before = sekka_context_get_candidate_index(ctx_);
    if (before < 0) {
        return;
    }
    sekka_context_select_candidate(ctx_, before + 1);
    afterMove(sekka_context_get_candidate_index(ctx_) != before);
}

bool SekkaCandidateList::hasPrev() const { return currentPage_ > 0; }

bool SekkaCandidateList::hasNext() const { return currentPage_ + 1 < pageCount_; }

// M013/M024: a page move from the UI (the page buttons or the scroll wheel of the
// candidate window) moves libsekka's selection to the head of the new page - the same
// place Ctrl-N/Ctrl-P select - instead of only scrolling this list. libsekka decides
// whether the page exists; nothing is committed.
void SekkaCandidateList::prev() {
    afterMove(ctx_ && sekka_context_prev_page(ctx_) != 0);
}

void SekkaCandidateList::next() {
    afterMove(ctx_ && sekka_context_next_page(ctx_) != 0);
}

int SekkaCandidateList::totalPages() const { return pageCount_; }

int SekkaCandidateList::currentPage() const { return currentPage_; }

void SekkaCandidateList::setPage(int page) {
    afterMove(ctx_ && sekka_context_select_page(ctx_, page) != 0);
}

} // namespace fcitx
