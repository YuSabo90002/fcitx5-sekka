// SPDX-FileCopyrightText: 2026 yuta <yusabo90002@gmail.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

// frontend_abi_test.cpp - GoogleTest for the C ABI fcitx5-sekka moved onto (M024)
//
// Calls the page, label, UI page move, key setting and preedit state functions, and
// the key entry point of M023, through the hand-written declarations of `sekka.h`, so
// a declaration that drifts from libsekka/src/capi.rs fails here across the FFI
// boundary (constitution II: C ABI functions are checked by the capi.rs unit tests and
// by fcitx5-sekka's GoogleTest).

#include "sekka.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <vector>

namespace {

constexpr uint32_t kCtrl = 0x4;
constexpr uint32_t kSpace = 0x20;
constexpr uint32_t kSemicolon = 0x3B;

void typeKeys(SekkaContextFfi *ctx, const char *keys) {
    for (const char *p = keys; *p; ++p) {
        sekka_context_handle_key(ctx, static_cast<uint32_t>(*p), 0, 0);
        sekka_context_handle_key(ctx, static_cast<uint32_t>(*p), 0, 1);
    }
}

void pressCtrlJ(SekkaContextFfi *ctx) {
    EXPECT_EQ(sekka_context_handle_key(ctx, 'j', kCtrl, 0), 1);
    sekka_context_handle_key(ctx, 'j', kCtrl, 1);
}

// 'K' 'a' Ctrl-J Ctrl-J opens the candidate window without a dictionary (か first,
// カ second), as in candidate_list_test.cpp.
SekkaContextFfi *openCandidateWindow(const char *selectionKeys) {
    auto *ctx = sekka_context_new();
    if (selectionKeys) {
        EXPECT_EQ(sekka_context_set_selection_keys(ctx, selectionKeys), 1);
    }
    typeKeys(ctx, "Ka");
    pressCtrlJ(ctx);
    pressCtrlJ(ctx);
    return ctx;
}

std::string takeLabel(SekkaContextFfi *ctx, int position) {
    char *label = sekka_context_get_page_label(ctx, position);
    std::string text(label ? label : "<null>");
    if (label) {
        sekka_free_string(label);
    }
    return text;
}

std::string takePreedit(SekkaContextFfi *ctx) {
    char *preedit = sekka_context_get_preedit(ctx);
    std::string text(preedit ? preedit : "");
    if (preedit) {
        sekka_free_string(preedit);
    }
    return text;
}

} // namespace

TEST(FrontendAbiTest, PagesWhileTheWindowIsClosed) {
    auto *ctx = sekka_context_new();
    EXPECT_EQ(sekka_context_get_page_start(ctx), -1);
    EXPECT_EQ(sekka_context_get_page_candidate_count(ctx), 0);
    EXPECT_EQ(sekka_context_get_page_count(ctx), 0);
    EXPECT_EQ(sekka_context_get_current_page(ctx), -1);
    EXPECT_EQ(sekka_context_get_page_label(ctx, 0), nullptr);
    EXPECT_EQ(sekka_context_next_page(ctx), 0);
    EXPECT_EQ(sekka_context_prev_page(ctx), 0);
    EXPECT_EQ(sekka_context_select_page(ctx, 0), 0);
    sekka_context_free(ctx);

    EXPECT_EQ(sekka_context_get_page_start(nullptr), -1);
    EXPECT_EQ(sekka_context_get_page_candidate_count(nullptr), 0);
    EXPECT_EQ(sekka_context_get_page_count(nullptr), 0);
    EXPECT_EQ(sekka_context_get_current_page(nullptr), -1);
    EXPECT_EQ(sekka_context_get_page_label(nullptr, 0), nullptr);
}

TEST(FrontendAbiTest, PageAndLabelsWithTheDefaultKeys) {
    auto *ctx = openCandidateWindow(nullptr);
    const int total = sekka_context_get_candidate_count(ctx);
    ASSERT_GE(total, 2);
    ASSERT_LE(total, 7) << "this test assumes the candidates fit on one page";
    EXPECT_EQ(sekka_context_get_page_start(ctx), 0);
    EXPECT_EQ(sekka_context_get_page_candidate_count(ctx), total);
    EXPECT_EQ(sekka_context_get_page_count(ctx), 1);
    EXPECT_EQ(sekka_context_get_current_page(ctx), 0);
    EXPECT_EQ(takeLabel(ctx, 0), "a. ");
    EXPECT_EQ(takeLabel(ctx, 1), "s. ");
    EXPECT_EQ(takeLabel(ctx, total), "<null>");
    EXPECT_EQ(takeLabel(ctx, -1), "<null>");
    sekka_context_free(ctx);
}

// One selection key gives one candidate per page: the UI page moves stop at the first
// and the last page and commit nothing.
TEST(FrontendAbiTest, UiPageMovesStopAtTheEnds) {
    auto *ctx = openCandidateWindow("a");
    const int total = sekka_context_get_candidate_count(ctx);
    ASSERT_GE(total, 2);
    EXPECT_EQ(sekka_context_get_page_count(ctx), total);
    EXPECT_EQ(sekka_context_prev_page(ctx), 0);
    EXPECT_EQ(sekka_context_get_candidate_index(ctx), 0);

    EXPECT_EQ(sekka_context_next_page(ctx), 1);
    EXPECT_EQ(sekka_context_get_candidate_index(ctx), 1);
    EXPECT_EQ(sekka_context_get_page_start(ctx), 1);
    EXPECT_EQ(sekka_context_get_current_page(ctx), 1);
    EXPECT_EQ(takeLabel(ctx, 0), "a. ");

    EXPECT_EQ(sekka_context_select_page(ctx, total - 1), 1);
    EXPECT_EQ(sekka_context_next_page(ctx), 0);
    EXPECT_EQ(sekka_context_get_candidate_index(ctx), total - 1);
    EXPECT_EQ(sekka_context_select_page(ctx, total), 0);
    EXPECT_EQ(sekka_context_select_page(ctx, -1), 0);
    EXPECT_EQ(sekka_context_get_candidate_index(ctx), total - 1);

    EXPECT_EQ(sekka_context_prev_page(ctx), 1);
    EXPECT_EQ(sekka_context_get_candidate_index(ctx), total - 2);

    char *output = sekka_context_poll_output(ctx);
    EXPECT_EQ(output, nullptr);
    if (output) {
        sekka_free_string(output);
    }
    EXPECT_EQ(sekka_context_get_candidate_count(ctx), total);
    sekka_context_free(ctx);
}

TEST(FrontendAbiTest, PreeditState) {
    EXPECT_EQ(SEKKA_PREEDIT_EMPTY, 0);
    EXPECT_EQ(SEKKA_PREEDIT_INPUT, 1);
    EXPECT_EQ(SEKKA_PREEDIT_CONVERTED, 2);
    EXPECT_EQ(sekka_context_get_preedit_state(nullptr), SEKKA_PREEDIT_EMPTY);

    auto *ctx = sekka_context_new();
    EXPECT_EQ(sekka_context_get_preedit_state(ctx), SEKKA_PREEDIT_EMPTY);
    typeKeys(ctx, "Ka");
    EXPECT_EQ(sekka_context_get_preedit_state(ctx), SEKKA_PREEDIT_INPUT);
    pressCtrlJ(ctx);
    EXPECT_EQ(sekka_context_get_preedit_state(ctx), SEKKA_PREEDIT_CONVERTED);
    pressCtrlJ(ctx);
    EXPECT_GT(sekka_context_get_candidate_count(ctx), 0);
    EXPECT_EQ(sekka_context_get_preedit_state(ctx), SEKKA_PREEDIT_CONVERTED);
    sekka_context_free(ctx);
}

// Whether Space is a trigger key reaches SandS whichever of `set_trigger_keys` and
// `set_sands` is called first: a Space tapped alone then converts.
TEST(FrontendAbiTest, SandsAndTriggerKeysInEitherOrder) {
    const std::vector<uint32_t> keys = {'j', kCtrl, kSpace, 0};
    for (const bool triggerKeysFirst : {true, false}) {
        auto *ctx = sekka_context_new();
        if (triggerKeysFirst) {
            EXPECT_EQ(sekka_context_set_trigger_keys(ctx, keys.data(), 2), 1);
            EXPECT_EQ(sekka_context_set_sands(ctx, 1), 1);
        } else {
            EXPECT_EQ(sekka_context_set_sands(ctx, 1), 1);
            EXPECT_EQ(sekka_context_set_trigger_keys(ctx, keys.data(), 2), 1);
        }
        typeKeys(ctx, "Ka");
        EXPECT_EQ(sekka_context_handle_key(ctx, kSpace, 0, 0), 1);
        EXPECT_EQ(sekka_context_get_preedit_state(ctx), SEKKA_PREEDIT_INPUT)
            << "triggerKeysFirst=" << triggerKeysFirst;
        EXPECT_EQ(sekka_context_handle_key(ctx, kSpace, 0, 1), 1);
        EXPECT_EQ(sekka_context_get_preedit_state(ctx), SEKKA_PREEDIT_CONVERTED)
            << "triggerKeysFirst=" << triggerKeysFirst;
        EXPECT_EQ(sekka_context_take_forward_key(ctx), 0);
        sekka_context_free(ctx);
    }
    EXPECT_EQ(sekka_context_set_sands(nullptr, 1), 0);
}

// The trigger keys are compared after normalization (Ctrl+j and Ctrl+J are one key),
// and an empty list leaves no trigger key.
TEST(FrontendAbiTest, TriggerKeysOfTheEntryPoint) {
    auto *ctx = sekka_context_new();
    typeKeys(ctx, "Ka");
    EXPECT_EQ(sekka_context_query_key(ctx, 'J', kCtrl, 0), 1);
    EXPECT_EQ(sekka_context_get_preedit_state(ctx), SEKKA_PREEDIT_INPUT);
    EXPECT_EQ(sekka_context_handle_key(ctx, 'J', kCtrl, 0), 1);
    EXPECT_EQ(sekka_context_get_preedit_state(ctx), SEKKA_PREEDIT_CONVERTED);
    sekka_context_free(ctx);

    ctx = sekka_context_new();
    EXPECT_EQ(sekka_context_set_trigger_keys(ctx, nullptr, 0), 1);
    typeKeys(ctx, "Ka");
    sekka_context_handle_key(ctx, 'j', kCtrl, 0);
    EXPECT_NE(sekka_context_get_preedit_state(ctx), SEKKA_PREEDIT_CONVERTED);
    sekka_context_free(ctx);

    EXPECT_EQ(sekka_context_set_trigger_keys(nullptr, nullptr, 0), 0);
    EXPECT_EQ(sekka_context_handle_key(nullptr, 'a', 0, 0), 0);
}

// A sticky shift key or a hint key with modifiers is not accepted and turns the feature
// off; without modifiers it is accepted.
TEST(FrontendAbiTest, StickyAndHintKeysWithModifiersAreOff) {
    auto *ctx = sekka_context_new();
    EXPECT_EQ(sekka_context_set_sticky_key(ctx, kSemicolon, kCtrl), 0);
    EXPECT_EQ(sekka_context_set_sticky_key(ctx, kSemicolon, 0), 1);
    EXPECT_EQ(sekka_context_set_sticky_key(ctx, 0, 0), 1);
    EXPECT_EQ(sekka_context_set_hint_key_with_modifiers(ctx, kSemicolon, kCtrl), 0);
    EXPECT_EQ(sekka_context_set_hint_key_with_modifiers(ctx, kSemicolon, 0), 1);
    EXPECT_EQ(sekka_context_set_hint_key_with_modifiers(ctx, 0, 0), 1);
    sekka_context_free(ctx);

    // Ctrl+; as the hint key leaves `;` an ordinary key: `Kandou;aida` + Ctrl-J is not
    // split at it, unlike with `;` as the hint key (no dictionary: the body is staged as
    // its kana, as in hint_key_test.cpp).
    ctx = sekka_context_new();
    EXPECT_EQ(sekka_context_set_hint_key_with_modifiers(ctx, kSemicolon, kCtrl), 0);
    typeKeys(ctx, "Kandou;aida");
    pressCtrlJ(ctx);
    const std::string withoutHint = takePreedit(ctx);
    sekka_context_free(ctx);

    ctx = sekka_context_new();
    EXPECT_EQ(sekka_context_set_hint_key_with_modifiers(ctx, kSemicolon, 0), 1);
    typeKeys(ctx, "Kandou;aida");
    pressCtrlJ(ctx);
    const std::string withHint = takePreedit(ctx);
    sekka_context_free(ctx);
    EXPECT_NE(withoutHint, withHint);

    EXPECT_EQ(sekka_context_set_sticky_key(nullptr, kSemicolon, 0), 0);
    EXPECT_EQ(sekka_context_set_hint_key_with_modifiers(nullptr, kSemicolon, 0), 0);
}

// The IBus key mapping across the FFI boundary: Ctrl with a letter is the uppercase
// letter whatever the case IBus sends, SUPER (1 << 26) is Super, the release bit is
// read, and a NULL output or keyval 0 writes nothing.
TEST(FrontendAbiTest, KeysymFromIbusKey) {
    constexpr uint32_t kShift = 0x1;
    constexpr uint32_t kSuper = 0x40;
    constexpr uint32_t kIbusLock = 1u << 1;
    constexpr uint32_t kIbusSuper = 1u << 26;
    constexpr uint32_t kIbusRelease = 1u << 30;

    struct Row {
        uint32_t keyval;
        uint32_t state;
        uint32_t keysym;
        uint32_t modifiers;
        int isRelease;
    };
    const Row rows[] = {
        {'j', kCtrl, 'J', kCtrl, 0},
        {'J', kCtrl | kShift, 'J', kCtrl | kShift, 0},
        {'J', kCtrl | kIbusLock, 'J', kCtrl, 0},
        {'K', kShift, 'K', kShift, 0},
        {'a', kIbusSuper, 'A', kSuper, 0},
        {'j', kCtrl | kIbusRelease, 'J', kCtrl, 1},
        {0xFE20, kShift, 0xFF09, kShift, 0},
    };
    for (const auto &row : rows) {
        uint32_t keysym = 0xDEAD;
        uint32_t modifiers = 0xBEEF;
        int isRelease = 7;
        EXPECT_EQ(sekka_keysym_from_ibus_key(row.keyval, 0, row.state, &keysym, &modifiers,
                                             &isRelease),
                  1);
        EXPECT_EQ(keysym, row.keysym) << row.keyval;
        EXPECT_EQ(modifiers, row.modifiers) << row.keyval;
        EXPECT_EQ(isRelease, row.isRelease) << row.keyval;
    }

    uint32_t keysym = 0xDEAD;
    uint32_t modifiers = 0xBEEF;
    int isRelease = 7;
    EXPECT_EQ(sekka_keysym_from_ibus_key('j', 0, kCtrl, nullptr, &modifiers, &isRelease), 0);
    EXPECT_EQ(sekka_keysym_from_ibus_key('j', 0, kCtrl, &keysym, nullptr, &isRelease), 0);
    EXPECT_EQ(sekka_keysym_from_ibus_key('j', 0, kCtrl, &keysym, &modifiers, nullptr), 0);
    EXPECT_EQ(sekka_keysym_from_ibus_key(0, 0, kCtrl, &keysym, &modifiers, &isRelease), 0);
    EXPECT_EQ(keysym, 0xDEADu);
    EXPECT_EQ(modifiers, 0xBEEFu);
    EXPECT_EQ(isRelease, 7);

    // The mapped Ctrl-J converts through the key entry point.
    auto *ctx = sekka_context_new();
    typeKeys(ctx, "Ka");
    ASSERT_EQ(sekka_keysym_from_ibus_key('J', 0, kCtrl | kIbusLock, &keysym, &modifiers,
                                         &isRelease),
              1);
    EXPECT_EQ(sekka_context_handle_key(ctx, keysym, modifiers, isRelease), 1);
    EXPECT_EQ(sekka_context_get_preedit_state(ctx), SEKKA_PREEDIT_CONVERTED);
    sekka_context_free(ctx);
}
