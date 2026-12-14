// SPDX-FileCopyrightText: 2026 yuta <yusabo90002@gmail.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

// selection_keys_test.cpp - GoogleTest for the candidate selection keys and the paged
// candidate window (M013)
//
// Pins the return values of `sekka_context_set_selection_keys` across the FFI boundary,
// and how `SekkaCandidateList` mirrors libsekka's pages: one page holds as many
// candidates as there are selection keys, each candidate is labeled with its key, the page
// shown is the one holding libsekka's selected candidate, and a page move from the UI
// moves libsekka's selection to the head of the new page. Also pins the label key commit,
// the Enter commit-and-forward of the candidate window, the layout hint, the defaults
// of the two settings, and how the string setting reaches
// `sekka_context_set_selection_keys_v2` (a rejected value falls back to `asdfjkl`).

#include "sekkacandidatelist.h"
#include "sekkaconfig.h"

#include "sekka.h"

#include <fcitx-config/rawconfig.h>
#include <gtest/gtest.h>

#include <string>

namespace {

using fcitx::CandidateLayoutHint;
using fcitx::SekkaCandidateList;

constexpr uint32_t kCtrl = 0x4;
constexpr uint32_t kReturn = 0xFF0D;

// 'K' 'a' Ctrl-J Ctrl-J opens the candidate window with at least two candidates
// (か first, カ second) without a dictionary, as in candidate_list_test.cpp.
SekkaContextFfi *openCandidateWindow(const char *keys) {
    auto *ctx = sekka_context_new();
    if (keys) {
        EXPECT_EQ(sekka_context_set_selection_keys(ctx, keys), 1);
    }
    sekka_context_process_key_event(ctx, 'K', 0, 0);
    sekka_context_process_key_event(ctx, 'a', 0, 0);
    sekka_context_trigger(ctx);
    sekka_context_trigger(ctx);
    return ctx;
}

std::string takeOutput(SekkaContextFfi *ctx) {
    char *output = sekka_context_poll_output(ctx);
    std::string text(output ? output : "");
    if (output) {
        sekka_free_string(output);
    }
    return text;
}

std::string candidateAt(SekkaContextFfi *ctx, int index) {
    char *raw = nullptr;
    const int fetched = sekka_context_get_candidates(ctx, &raw, 1, index);
    std::string text(fetched == 1 && raw ? raw : "");
    sekka_free_candidate_list(&raw, fetched);
    return text;
}

} // namespace

TEST(SelectionKeysNullTest, NullContextOrKeysReturnZero) {
    EXPECT_EQ(sekka_context_set_selection_keys(nullptr, "asdfjkl"), 0);
    auto *ctx = sekka_context_new();
    EXPECT_EQ(sekka_context_set_selection_keys(ctx, nullptr), 0);
    sekka_context_free(ctx);
}

TEST(SelectionKeysTest, ReturnValueReportsAcceptedKeys) {
    auto *ctx = sekka_context_new();
    EXPECT_EQ(sekka_context_set_selection_keys(ctx, "asdfjkl"), 1);
    EXPECT_EQ(sekka_context_set_selection_keys(ctx, "1234567890"), 1);
    EXPECT_EQ(sekka_context_set_selection_keys(ctx, "a"), 1);
    EXPECT_EQ(sekka_context_set_selection_keys(ctx, ""), 0);
    EXPECT_EQ(sekka_context_set_selection_keys(ctx, "aa"), 0);
    EXPECT_EQ(sekka_context_set_selection_keys(ctx, "A"), 0);
    EXPECT_EQ(sekka_context_set_selection_keys(ctx, "a;"), 0);
    EXPECT_EQ(sekka_context_set_selection_keys(ctx, "abcdefghijk"), 0);
    sekka_context_free(ctx);
}

// A rejected value keeps the previous keys: after "as" and a rejected "aa", a page still
// holds two candidates, so `d` (not a key any more) is not a label.
TEST(SelectionKeysTest, RejectedKeysKeepThePreviousKeys) {
    auto *ctx = openCandidateWindow("as");
    EXPECT_EQ(sekka_context_set_selection_keys(ctx, "aa"), 0);
    const std::string second = candidateAt(ctx, 1);
    EXPECT_EQ(sekka_context_process_key_event(ctx, 's', 0, 0), 1);
    EXPECT_EQ(takeOutput(ctx), second);
    EXPECT_EQ(sekka_context_take_forward_key(ctx), 0);
    sekka_context_free(ctx);
}

TEST(SelectionKeysTest, LabelsAndPageSizeFollowTheKeys) {
    auto *ctx = openCandidateWindow("1234567890");
    SekkaCandidateList list(ctx);
    ASSERT_GE(list.size(), 2);
    EXPECT_EQ(list.label(0).toString(), "1. ");
    EXPECT_EQ(list.label(1).toString(), "2. ");
    EXPECT_EQ(list.totalPages(), 1);
    EXPECT_EQ(list.cursorIndex(), 0);
    sekka_context_free(ctx);
}

// With one key a page holds one candidate: the list shows the page of libsekka's
// selected candidate, and Ctrl-N/Ctrl-P move it to the head of the next/previous page.
TEST(SelectionKeysTest, TheListShowsThePageOfTheSelectedCandidate) {
    auto *ctx = openCandidateWindow("a");
    const int total = sekka_context_get_candidate_count(ctx);
    ASSERT_GE(total, 2);
    {
        SekkaCandidateList list(ctx);
        EXPECT_EQ(list.size(), 1);
        EXPECT_EQ(list.totalPages(), total);
        EXPECT_EQ(list.currentPage(), 0);
        EXPECT_EQ(list.label(0).toString(), "a. ");
        EXPECT_FALSE(list.hasPrev());
        EXPECT_TRUE(list.hasNext());
    }
    EXPECT_EQ(sekka_context_process_key_event(ctx, 'N', kCtrl, 0), 1);
    EXPECT_EQ(sekka_context_get_candidate_index(ctx), 1);
    {
        SekkaCandidateList list(ctx);
        EXPECT_EQ(list.currentPage(), 1);
        EXPECT_EQ(list.cursorIndex(), 0);
        EXPECT_EQ(list.candidate(0).text().toString(), candidateAt(ctx, 1));
    }
    EXPECT_EQ(sekka_context_process_key_event(ctx, 'P', kCtrl, 0), 1);
    EXPECT_EQ(sekka_context_get_candidate_index(ctx), 0);
    // The previous page of the first page is the last page.
    EXPECT_EQ(sekka_context_process_key_event(ctx, 'P', kCtrl, 0), 1);
    EXPECT_EQ(sekka_context_get_candidate_index(ctx), total - 1);
    // Moving pages commits and forwards nothing.
    EXPECT_EQ(takeOutput(ctx), "");
    EXPECT_EQ(sekka_context_take_forward_key(ctx), 0);
    sekka_context_free(ctx);
}

// A page move from the UI (next()/prev()) moves libsekka's selection to the head of the
// new page and runs the callback, so a label key then picks from the page shown.
TEST(SelectionKeysTest, UiPageMoveMovesLibsekkaSelection) {
    auto *ctx = openCandidateWindow("a");
    int calls = 0;
    SekkaCandidateList list(ctx, [&calls] { ++calls; });
    ASSERT_TRUE(list.hasNext());
    list.next();
    EXPECT_EQ(calls, 1);
    EXPECT_EQ(sekka_context_get_candidate_index(ctx), 1);
    EXPECT_EQ(list.currentPage(), 1);
    EXPECT_EQ(takeOutput(ctx), "");
    list.prev();
    EXPECT_EQ(calls, 2);
    EXPECT_EQ(sekka_context_get_candidate_index(ctx), 0);

    list.setPage(1);
    EXPECT_EQ(calls, 3);
    const std::string second = candidateAt(ctx, 1);
    EXPECT_EQ(sekka_context_process_key_event(ctx, 'a', 0, 0), 1);
    EXPECT_EQ(takeOutput(ctx), second);
    sekka_context_free(ctx);
}

// A label key commits the candidate at its position on the shown page, with no Enter
// forwarded; a label with no candidate on the page is consumed and does nothing.
TEST(SelectionKeysTest, LabelKeyCommitsTheCandidateAtItsPosition) {
    auto *ctx = openCandidateWindow(nullptr);
    const int total = sekka_context_get_candidate_count(ctx);
    ASSERT_GE(total, 2);
    ASSERT_LT(total, 7) << "this test assumes the last label has no candidate";
    EXPECT_EQ(sekka_context_process_key_event(ctx, 'l', 0, 0), 1);
    EXPECT_EQ(takeOutput(ctx), "");
    EXPECT_EQ(sekka_context_get_candidate_count(ctx), total);

    const std::string second = candidateAt(ctx, 1);
    EXPECT_EQ(sekka_context_process_key_event(ctx, 's', 0, 0), 1);
    EXPECT_EQ(takeOutput(ctx), second);
    EXPECT_EQ(sekka_context_take_forward_key(ctx), 0);
    EXPECT_EQ(sekka_context_get_candidate_count(ctx), 0);
    // The committed word was sent: a Ctrl-J now does not reselect it.
    sekka_context_trigger(ctx);
    EXPECT_EQ(sekka_context_get_candidate_count(ctx), 0);
    sekka_context_free(ctx);
}

// Enter and Ctrl-M in the candidate window commit the selected candidate and are
// forwarded, the same as Enter on the first candidate.
TEST(SelectionKeysTest, EnterInTheCandidateWindowCommitsAndForwards) {
    for (const auto &[keysym, modifiers] :
         {std::pair<uint32_t, uint32_t>{kReturn, 0}, {'M', kCtrl}}) {
        auto *ctx = openCandidateWindow(nullptr);
        const std::string first = candidateAt(ctx, 0);
        EXPECT_EQ(sekka_context_process_key_event(ctx, keysym, modifiers, 0), 1);
        EXPECT_EQ(takeOutput(ctx), first);
        EXPECT_EQ(sekka_context_take_forward_key(ctx), 1);
        EXPECT_EQ(sekka_context_get_candidate_count(ctx), 0);
        sekka_context_free(ctx);
    }
}

TEST(SelectionKeysTest, LayoutHintFollowsTheSetting) {
    auto *ctx = openCandidateWindow(nullptr);
    EXPECT_EQ(SekkaCandidateList(ctx).layoutHint(), CandidateLayoutHint::Vertical);
    EXPECT_EQ(SekkaCandidateList(ctx, {}, CandidateLayoutHint::Horizontal)
                  .layoutHint(),
              CandidateLayoutHint::Horizontal);
    sekka_context_free(ctx);
}

TEST(SelectionKeysConfigTest, DefaultsAreHomeRowAndVertical) {
    fcitx::SekkaConfig config;
    EXPECT_EQ(config.selectionKeys.value(), "asdfjkl");
    EXPECT_STREQ(fcitx::kDefaultSelectionKeys, "asdfjkl");
    EXPECT_EQ(config.candidateLayout.value(), fcitx::CandidateLayoutChoice::Vertical);
}

// The stored values of the former choice read back as the same strings, and any other
// string is kept as written (libsekka decides whether it is accepted).
TEST(SelectionKeysConfigTest, StoredStringsReadBackUnchanged) {
    for (const char *stored : {"asdfjkl", "1234567890", "aoeuhtns", "asdfjkl;", "ASDF"}) {
        fcitx::RawConfig raw;
        raw.setValueByPath("SelectionKeys", stored);
        fcitx::SekkaConfig config;
        config.load(raw);
        EXPECT_EQ(config.selectionKeys.value(), stored);
    }
}

// SC: the configured string goes to `sekka_context_set_selection_keys_v2` as it is, so
// the labels follow it, symbols included.
TEST(SelectionKeysConfigTest, AcceptedStringsAreAppliedAsTheyAre) {
    for (const std::string keys : {"asdfjkl;", "aoeuhtns", "1234567890", ";:,./"}) {
        auto *ctx = sekka_context_new();
        EXPECT_TRUE(fcitx::selectionKeysAccepted(keys)) << keys;
        EXPECT_TRUE(fcitx::applySelectionKeys(ctx, keys)) << keys;
        sekka_context_process_key_event(ctx, 'K', 0, 0);
        sekka_context_process_key_event(ctx, 'a', 0, 0);
        sekka_context_trigger(ctx);
        sekka_context_trigger(ctx);
        char *label = sekka_context_get_page_label(ctx, 0);
        ASSERT_NE(label, nullptr) << keys;
        EXPECT_EQ(std::string(label), std::string(1, keys[0]) + ". ") << keys;
        sekka_free_string(label);
        sekka_context_free(ctx);
    }
}

// A value libsekka rejects is replaced with the default `asdfjkl`.
TEST(SelectionKeysConfigTest, RejectedStringsFallBackToTheDefault) {
    for (const std::string keys : {"", "ASDF", "as df", "asda", "abcdefghijk", "\xe3\x81\x82"}) {
        auto *ctx = sekka_context_new();
        EXPECT_EQ(sekka_context_set_selection_keys_v2(ctx, "1234567890"), 1);
        EXPECT_FALSE(fcitx::selectionKeysAccepted(keys)) << keys;
        EXPECT_FALSE(fcitx::applySelectionKeys(ctx, keys)) << keys;
        sekka_context_process_key_event(ctx, 'K', 0, 0);
        sekka_context_process_key_event(ctx, 'a', 0, 0);
        sekka_context_trigger(ctx);
        sekka_context_trigger(ctx);
        char *label = sekka_context_get_page_label(ctx, 0);
        ASSERT_NE(label, nullptr) << keys;
        EXPECT_STREQ(label, "a. ") << keys;
        sekka_free_string(label);
        sekka_context_free(ctx);
    }
}

// A symbol selection key typed in the candidate window commits the candidate at its
// position, across the FFI boundary.
TEST(SelectionKeysTest, SymbolLabelKeyCommitsTheCandidateAtItsPosition) {
    auto *ctx = sekka_context_new();
    ASSERT_TRUE(fcitx::applySelectionKeys(ctx, ";a"));
    sekka_context_process_key_event(ctx, 'K', 0, 0);
    sekka_context_process_key_event(ctx, 'a', 0, 0);
    sekka_context_trigger(ctx);
    sekka_context_trigger(ctx);
    const std::string first = candidateAt(ctx, 0);
    EXPECT_EQ(sekka_context_process_key_event(ctx, ';', 0, 0), 1);
    EXPECT_EQ(takeOutput(ctx), first);
    EXPECT_EQ(sekka_context_take_forward_key(ctx), 0);
    EXPECT_EQ(sekka_context_get_candidate_count(ctx), 0);
    sekka_context_free(ctx);
}
