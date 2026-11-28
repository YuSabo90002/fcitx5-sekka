// SPDX-FileCopyrightText: 2026 yuta <yusabo90002@gmail.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

// key_options_test.cpp - SandS and sticky shift across the C ABI (M010)
//
// Checks `sekka_context_set_key_options` and the passing of key releases at the FFI
// boundary, with the same declarations the frontend uses (`sekka.h`).

#include <gtest/gtest.h>

#include <cstdint>
#include <string>

#include "sekka.h"

namespace {

constexpr uint32_t kSpace = 0x20;
constexpr uint32_t kSemicolon = ';';
constexpr uint32_t kBackSpace = 0xFF08;
constexpr uint32_t kShift = 0x1;
constexpr uint32_t kCtrl = 0x4;

std::string takeString(char *str) {
    std::string result(str ? str : "");
    sekka_free_string(str);
    return result;
}

std::string preedit(SekkaContextFfi *ctx) {
    return takeString(sekka_context_get_preedit(ctx));
}

std::string output(SekkaContextFfi *ctx) {
    return takeString(sekka_context_poll_output(ctx));
}

int press(SekkaContextFfi *ctx, uint32_t keysym, uint32_t modifiers = 0) {
    return sekka_context_process_key_event(ctx, keysym, modifiers, 0);
}

int release(SekkaContextFfi *ctx, uint32_t keysym, uint32_t modifiers = 0) {
    return sekka_context_process_key_event(ctx, keysym, modifiers, 1);
}

class KeyOptionsTest : public ::testing::Test {
protected:
    void SetUp() override {
        ctx_ = sekka_context_new();
        ASSERT_NE(ctx_, nullptr);
    }
    void TearDown() override { sekka_context_free(ctx_); }

    SekkaContextFfi *ctx_ = nullptr;
};

} // namespace

TEST(KeyOptionsNullTest, NullContextReturnsZero) {
    EXPECT_EQ(sekka_context_set_key_options(nullptr, 1, kSemicolon, 1), 0);
}

TEST_F(KeyOptionsTest, ReturnValueReportsAcceptedStickyKey) {
    EXPECT_EQ(sekka_context_set_key_options(ctx_, 0, 0, 0), 1);
    EXPECT_EQ(sekka_context_set_key_options(ctx_, 1, kSemicolon, 0), 1);
    // A letter, a digit and Space are not accepted as the sticky shift key.
    EXPECT_EQ(sekka_context_set_key_options(ctx_, 1, 'a', 0), 0);
    EXPECT_EQ(sekka_context_set_key_options(ctx_, 1, '1', 0), 0);
    EXPECT_EQ(sekka_context_set_key_options(ctx_, 1, kSpace, 0), 0);
}

TEST_F(KeyOptionsTest, RejectedStickyKeyKeepsStickyShiftOff) {
    EXPECT_EQ(sekka_context_set_key_options(ctx_, 0, 'a', 0), 0);
    EXPECT_EQ(press(ctx_, 'a'), 1);
    EXPECT_EQ(preedit(ctx_), "a");
}

TEST_F(KeyOptionsTest, ReleasesAreIgnoredWhenBothAreOff) {
    EXPECT_EQ(release(ctx_, kSpace), 0);
    EXPECT_EQ(release(ctx_, 'a'), 0);
    EXPECT_EQ(press(ctx_, 'a'), 1);
    EXPECT_EQ(release(ctx_, 'a'), 0);
    EXPECT_EQ(preedit(ctx_), "a");
}

TEST_F(KeyOptionsTest, SandsShiftsALetterWhileSpaceIsHeld) {
    ASSERT_EQ(sekka_context_set_key_options(ctx_, 1, 0, 0), 1);
    EXPECT_EQ(press(ctx_, kSpace), 1);
    EXPECT_EQ(press(ctx_, 'k'), 1);
    EXPECT_EQ(release(ctx_, 'k'), 0);
    EXPECT_EQ(release(ctx_, kSpace), 1);
    EXPECT_EQ(press(ctx_, 'a'), 1);
    EXPECT_EQ(preedit(ctx_), "Ka");
    EXPECT_EQ(output(ctx_), "");
}

TEST_F(KeyOptionsTest, SandsTapGivesOneSpaceOnRelease) {
    ASSERT_EQ(sekka_context_set_key_options(ctx_, 1, 0, 0), 1);
    EXPECT_EQ(press(ctx_, 'a'), 1);
    EXPECT_EQ(press(ctx_, kSpace), 1);
    // Auto-repeat presses are swallowed.
    EXPECT_EQ(press(ctx_, kSpace), 1);
    EXPECT_EQ(press(ctx_, kSpace), 1);
    EXPECT_EQ(output(ctx_), "");
    EXPECT_EQ(release(ctx_, kSpace), 1);

    // The same as one Space press with SandS off.
    SekkaContextFfi *plain = sekka_context_new();
    ASSERT_NE(plain, nullptr);
    press(plain, 'a');
    press(plain, kSpace);
    const std::string expected = output(plain);
    sekka_context_free(plain);
    EXPECT_FALSE(expected.empty());
    EXPECT_EQ(output(ctx_), expected);
}

TEST_F(KeyOptionsTest, ShiftSpaceIsNotSands) {
    ASSERT_EQ(sekka_context_set_key_options(ctx_, 1, 0, 0), 1);
    press(ctx_, kSpace, kShift);
    EXPECT_EQ(press(ctx_, 'k'), 1);
    EXPECT_EQ(preedit(ctx_), "k");
}

TEST_F(KeyOptionsTest, UnseenSpaceReleaseIsNotConsumed) {
    ASSERT_EQ(sekka_context_set_key_options(ctx_, 1, 0, 0), 1);
    EXPECT_EQ(release(ctx_, kSpace), 0);
}

TEST_F(KeyOptionsTest, SetKeyOptionsDropsAHeldSpace) {
    ASSERT_EQ(sekka_context_set_key_options(ctx_, 1, 0, 0), 1);
    EXPECT_EQ(press(ctx_, kSpace), 1);
    ASSERT_EQ(sekka_context_set_key_options(ctx_, 1, 0, 0), 1);
    EXPECT_EQ(release(ctx_, kSpace), 0);
    EXPECT_EQ(press(ctx_, 'k'), 1);
    EXPECT_EQ(preedit(ctx_), "k");
}

TEST_F(KeyOptionsTest, ResetDropsAHeldSpace) {
    ASSERT_EQ(sekka_context_set_key_options(ctx_, 1, 0, 0), 1);
    EXPECT_EQ(press(ctx_, kSpace), 1);
    sekka_context_reset(ctx_);
    EXPECT_EQ(release(ctx_, kSpace), 0);
    EXPECT_EQ(output(ctx_), "");
}

TEST_F(KeyOptionsTest, StickyKeyShiftsTheNextLetter) {
    ASSERT_EQ(sekka_context_set_key_options(ctx_, 0, kSemicolon, 0), 1);
    EXPECT_EQ(press(ctx_, kSemicolon), 1);
    // The pending sticky key is shown at the cursor.
    EXPECT_EQ(preedit(ctx_), ";");
    EXPECT_EQ(sekka_context_get_preedit_cursor_pos(ctx_), 1);
    EXPECT_EQ(press(ctx_, 'k'), 1);
    EXPECT_EQ(preedit(ctx_), "K");
}

TEST_F(KeyOptionsTest, StickyKeyTwiceTypesItOnce) {
    ASSERT_EQ(sekka_context_set_key_options(ctx_, 0, kSemicolon, 0), 1);
    EXPECT_EQ(press(ctx_, kSemicolon), 1);
    EXPECT_EQ(press(ctx_, kSemicolon), 1);
    EXPECT_EQ(preedit(ctx_), ";");
}

TEST_F(KeyOptionsTest, StickyKeyThenBackSpaceCancels) {
    ASSERT_EQ(sekka_context_set_key_options(ctx_, 0, kSemicolon, 0), 1);
    EXPECT_EQ(press(ctx_, 'a'), 1);
    EXPECT_EQ(press(ctx_, kSemicolon), 1);
    EXPECT_EQ(press(ctx_, kBackSpace), 1);
    EXPECT_EQ(preedit(ctx_), "a");
}

TEST_F(KeyOptionsTest, TriggerTypesAPendingStickyKey) {
    ASSERT_EQ(sekka_context_set_key_options(ctx_, 0, kSemicolon, 0), 1);
    EXPECT_EQ(press(ctx_, 'a'), 1);
    EXPECT_EQ(press(ctx_, kSemicolon), 1);
    sekka_context_trigger(ctx_);
    // The sticky key is no longer pending: the next letter is not shifted.
    EXPECT_EQ(press(ctx_, 'k'), 1);
    EXPECT_EQ(preedit(ctx_).find('K'), std::string::npos);
}

TEST_F(KeyOptionsTest, CtrlLetterWhileSpaceIsHeldUsesTheSpace) {
    ASSERT_EQ(sekka_context_set_key_options(ctx_, 1, 0, 0), 1);
    EXPECT_EQ(press(ctx_, kSpace), 1);
    press(ctx_, 'g', kCtrl);
    EXPECT_EQ(release(ctx_, kSpace), 1);
    EXPECT_EQ(output(ctx_), "");
}
