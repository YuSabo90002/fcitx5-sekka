// SPDX-FileCopyrightText: 2026 yuta <yusabo90002@gmail.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

// purge_test.cpp - GoogleTest for deleting a dictionary entry with Ctrl-X (#9)
//
// Pins `sekka_context_get_purge_prompt` and the Ctrl-X / Enter keys through the C ABI
// exactly as fcitx5-sekka calls them, and `purgeAuxUpText`, which turns the prompt into
// the auxUp text. `sekka.cpp` itself is not linked (as in `registration_test.cpp`).

#include "sekka.h"

#include <gtest/gtest.h>

#include <unistd.h>

#include <filesystem>
#include <string>

namespace {

constexpr uint32_t kCtrl = 0x4;
constexpr uint32_t kReturn = 0xFF0D;

std::filesystem::path uniqueTempPath(const std::string &name) {
    auto dir = std::filesystem::temp_directory_path() /
               ("sekka_purge_test_" + std::to_string(::getpid()));
    std::filesystem::create_directories(dir);
    return dir / name;
}

std::string takeString(char *str) {
    std::string text = str ? str : "";
    if (str) {
        sekka_free_string(str);
    }
    return text;
}

std::string prompt(SekkaContextFfi *ctx) {
    return takeString(sekka_context_get_purge_prompt(ctx));
}

std::string preedit(SekkaContextFfi *ctx) { return takeString(sekka_context_get_preedit(ctx)); }

void typeText(SekkaContextFfi *ctx, const std::string &text) {
    for (char ch : text) {
        sekka_context_process_key_event(ctx, static_cast<unsigned char>(ch), 0, 0);
    }
}

} // namespace

TEST(SekkaPurgeTest, NullSafeAndEmptyPromptGivesNoAuxUp) {
    EXPECT_EQ(sekka_context_get_purge_prompt(nullptr), nullptr);
    EXPECT_TRUE(fcitx::purgeAuxUpText(nullptr).empty());

    auto *ctx = sekka_context_new();
    ASSERT_NE(ctx, nullptr);
    EXPECT_TRUE(fcitx::purgeAuxUpText(sekka_context_get_purge_prompt(ctx)).empty());
    sekka_context_free(ctx);
}

// With no dictionary the staged candidate is generated hiragana: Ctrl-X only leaves a
// notice, which goes at the next key.
TEST(SekkaPurgeTest, GeneratedCandidateLeavesANotice) {
    auto *ctx = sekka_context_new();
    ASSERT_NE(ctx, nullptr);
    typeText(ctx, "Ka");
    sekka_context_trigger(ctx);

    EXPECT_EQ(sekka_context_process_key_event(ctx, 'x', kCtrl, 0), 1);
    EXPECT_EQ(prompt(ctx), "削除 かは辞書の語ではないので消せない");
    EXPECT_EQ(fcitx::purgeAuxUpText(sekka_context_get_purge_prompt(ctx)).toString(),
              "削除 かは辞書の語ではないので消せない");

    sekka_context_process_key_event(ctx, ' ', 0, 0);
    EXPECT_EQ(prompt(ctx), "");
    EXPECT_EQ(takeString(sekka_context_poll_output(ctx)), "か ");
    sekka_context_free(ctx);
}

// A word registered into the user dictionary is staged first; Ctrl-X asks about it and
// Enter deletes it, staging the next candidate without committing anything.
TEST(SekkaPurgeTest, CtrlXThenEnterDeletesARegisteredWord) {
    auto path = uniqueTempPath("user-dict-purge.db");
    std::filesystem::remove_all(path);
    auto *dict = sekka_user_dict_new(path.c_str(), "UTF-8");
    ASSERT_NE(dict, nullptr);
    auto *ctx = sekka_context_new();
    ASSERT_NE(ctx, nullptr);
    SekkaDictionaryFfi *dicts[] = {dict};
    sekka_context_set_dictionaries(ctx, dicts, 1);

    // Register 「ki」 for か (Ctrl-R, type it, Enter).
    typeText(ctx, "Ka");
    sekka_context_trigger(ctx);
    sekka_context_process_key_event(ctx, 'r', kCtrl, 0);
    typeText(ctx, "ki");
    sekka_context_process_key_event(ctx, kReturn, 0, 0);
    EXPECT_EQ(takeString(sekka_context_poll_output(ctx)), "ki");

    typeText(ctx, "Ka");
    sekka_context_trigger(ctx);
    EXPECT_EQ(preedit(ctx), "ki");

    EXPECT_EQ(sekka_context_process_key_event(ctx, 'x', kCtrl, 0), 1);
    EXPECT_EQ(prompt(ctx), "削除 ki（か）を辞書から消す？（Enter: 消す／Esc: やめる）");

    EXPECT_EQ(sekka_context_process_key_event(ctx, kReturn, 0, 0), 1);
    EXPECT_EQ(sekka_context_take_forward_key(ctx), 0);
    EXPECT_EQ(sekka_context_poll_output(ctx), nullptr);
    EXPECT_EQ(preedit(ctx), "か");
    EXPECT_EQ(prompt(ctx), "削除 ki（か）を辞書から消した");

    sekka_context_free(ctx);
    sekka_free_dictionary(dict);
    std::filesystem::remove_all(path);
}
