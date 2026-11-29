// SPDX-FileCopyrightText: 2026 yuta <yusabo90002@gmail.com>
//
// SPDX-License-Identifier: GPL-3.0-or-later

// hint_key_test.cpp - the hint key across the C ABI (M012)
//
// Checks `sekka_context_set_hint_key` with the same declarations the frontend uses
// (`sekka.h`): its return values, that `Kandou;aida` + Ctrl-J is split at the hint key,
// that sticky shift keeps a key equal to the hint key, and that the key in effect at
// the trigger decides. No dictionary is loaded here, so a hint never keeps a candidate
// and the conversion is that of the body (`Kandou`, staged as its kana). The narrowing itself on the full
// dictionary is pinned by `e2e/test_hint_narrowing.py`.

#include <gtest/gtest.h>

#include <cstdint>
#include <ostream>
#include <string>
#include <vector>

#include "sekka.h"

namespace {

constexpr uint32_t kSemicolon = ';';
constexpr uint32_t kColon = ':';
constexpr uint32_t kPlus = '+';

std::string takeString(char *str) {
    std::string result(str ? str : "");
    sekka_free_string(str);
    return result;
}

std::string preedit(SekkaContextFfi *ctx) {
    return takeString(sekka_context_get_preedit(ctx));
}

void typeAscii(SekkaContextFfi *ctx, const std::string &text) {
    for (char c : text) {
        sekka_context_process_key_event(ctx, static_cast<uint32_t>(c), 0, 0);
    }
}

std::vector<std::string> candidates(SekkaContextFfi *ctx) {
    const int count = sekka_context_get_candidate_count(ctx);
    std::vector<std::string> result;
    if (count <= 0) {
        return result;
    }
    std::vector<char *> raw(count, nullptr);
    const int fetched = sekka_context_get_candidates(ctx, raw.data(), count, 0);
    for (int i = 0; i < fetched; ++i) {
        result.emplace_back(raw[i] ? raw[i] : "");
    }
    sekka_free_candidate_list(raw.data(), fetched);
    return result;
}

// What `text` + Ctrl-J gives: the staged preedit and the candidates.
struct Conversion {
    std::string staged;
    std::vector<std::string> candidates;

    bool operator==(const Conversion &other) const = default;
};

void PrintTo(const Conversion &c, std::ostream *os) {
    *os << "staged=\"" << c.staged << "\" candidates=" << c.candidates.size();
}

Conversion convert(SekkaContextFfi *ctx, const std::string &text) {
    typeAscii(ctx, text);
    sekka_context_trigger(ctx);
    Conversion result{preedit(ctx), candidates(ctx)};
    sekka_context_reset(ctx);
    return result;
}

// The same conversion in a fresh context with hints off and the given sticky key.
Conversion convertWithoutHint(const std::string &text, uint32_t stickyKeysym = 0) {
    SekkaContextFfi *ctx = sekka_context_new();
    EXPECT_NE(ctx, nullptr);
    sekka_context_set_key_options(ctx, 0, stickyKeysym, 0);
    Conversion result = convert(ctx, text);
    sekka_context_free(ctx);
    return result;
}

class HintKeyTest : public ::testing::Test {
protected:
    void SetUp() override {
        ctx_ = sekka_context_new();
        ASSERT_NE(ctx_, nullptr);
    }
    void TearDown() override { sekka_context_free(ctx_); }

    SekkaContextFfi *ctx_ = nullptr;
};

} // namespace

TEST(HintKeyNullTest, NullContextReturnsZero) {
    EXPECT_EQ(sekka_context_set_hint_key(nullptr, kSemicolon), 0);
    EXPECT_EQ(sekka_context_set_hint_key(nullptr, 0), 0);
}

TEST_F(HintKeyTest, ReturnValueReportsAcceptedHintKey) {
    EXPECT_EQ(sekka_context_set_hint_key(ctx_, kSemicolon), 1);
    EXPECT_EQ(sekka_context_set_hint_key(ctx_, kColon), 1);
    EXPECT_EQ(sekka_context_set_hint_key(ctx_, kPlus), 1);
    // 0 turns hints off and is applied.
    EXPECT_EQ(sekka_context_set_hint_key(ctx_, 0), 1);
    // Letters, digits, Space, `-`, `/`, `>` and anything outside 0x21-0x7E are rejected.
    for (uint32_t bad : {uint32_t{'a'}, uint32_t{'Z'}, uint32_t{'1'}, uint32_t{' '},
                         uint32_t{'-'}, uint32_t{'/'}, uint32_t{'>'}, uint32_t{0x7F},
                         uint32_t{0xFF0D}}) {
        EXPECT_EQ(sekka_context_set_hint_key(ctx_, bad), 0) << std::hex << bad;
    }
}

TEST_F(HintKeyTest, NewContextHasHintsOff) {
    const Conversion plain = convertWithoutHint("Kandou;aida");
    EXPECT_EQ(convert(ctx_, "Kandou;aida"), plain);
}

TEST_F(HintKeyTest, HintKeySplitsTheBodyFromTheHint) {
    const Conversion body = convertWithoutHint("Kandou");
    const Conversion plain = convertWithoutHint("Kandou;aida");
    // Without a dictionary the body converts to its kana and the whole input, hint
    // key included, to its own kana.
    ASSERT_EQ(body.staged, "かんどう");
    ASSERT_EQ(plain.staged, "かんどう;あいだ");

    ASSERT_EQ(sekka_context_set_hint_key(ctx_, kSemicolon), 1);
    // The romaji is shown as typed until the trigger.
    typeAscii(ctx_, "Kandou;aida");
    EXPECT_EQ(preedit(ctx_), "Kandou;aida");
    sekka_context_reset(ctx_);

    // With no dictionary nothing stays after narrowing, so the candidates are exactly
    // those of the body.
    EXPECT_EQ(convert(ctx_, "Kandou;aida"), body);
}

TEST_F(HintKeyTest, NonRomajiHintKeyIsBufferedAfterTheBody) {
    const Conversion body = convertWithoutHint("Kandou");
    ASSERT_EQ(sekka_context_set_hint_key(ctx_, kPlus), 1);
    typeAscii(ctx_, "Kandou+aida");
    EXPECT_EQ(preedit(ctx_), "Kandou+aida");
    sekka_context_trigger(ctx_);
    EXPECT_EQ(preedit(ctx_), body.staged);
    EXPECT_EQ(candidates(ctx_), body.candidates);
}

TEST_F(HintKeyTest, RejectedHintKeyTurnsHintsOff) {
    const Conversion plain = convertWithoutHint("Kandou;aida");
    ASSERT_EQ(sekka_context_set_hint_key(ctx_, kSemicolon), 1);
    EXPECT_EQ(sekka_context_set_hint_key(ctx_, 'a'), 0);
    EXPECT_EQ(convert(ctx_, "Kandou;aida"), plain);
}

TEST_F(HintKeyTest, LowercaseBodyIsNotNarrowed) {
    const Conversion plain = convertWithoutHint("kandou;aida");
    ASSERT_EQ(sekka_context_set_hint_key(ctx_, kSemicolon), 1);
    EXPECT_EQ(convert(ctx_, "kandou;aida"), plain);
}

TEST_F(HintKeyTest, StickyShiftKeepsTheSameKeyWhicheverIsSetLast) {
    const Conversion sticky = convertWithoutHint("Kandou;aida", kSemicolon);
    ASSERT_EQ(sticky.staged, "かんどうあいだ");
    // Hint key first, then the sticky key.
    ASSERT_EQ(sekka_context_set_hint_key(ctx_, kSemicolon), 1);
    ASSERT_EQ(sekka_context_set_key_options(ctx_, 0, kSemicolon, 0), 1);
    typeAscii(ctx_, "Kandou;aida");
    EXPECT_EQ(preedit(ctx_), "KandouAida");
    sekka_context_reset(ctx_);
    EXPECT_EQ(convert(ctx_, "Kandou;aida"), sticky);

    // The sticky key first, then the hint key.
    SekkaContextFfi *other = sekka_context_new();
    ASSERT_NE(other, nullptr);
    ASSERT_EQ(sekka_context_set_key_options(other, 0, kSemicolon, 0), 1);
    ASSERT_EQ(sekka_context_set_hint_key(other, kSemicolon), 1);
    EXPECT_EQ(convert(other, "Kandou;aida"), sticky);
    // A different sticky key gives the hint key back.
    ASSERT_EQ(sekka_context_set_key_options(other, 0, kColon, 0), 1);
    EXPECT_EQ(convert(other, "Kandou;aida"), convertWithoutHint("Kandou"));
    sekka_context_free(other);
}

TEST_F(HintKeyTest, TheKeyInEffectAtTheTriggerDecides) {
    const Conversion body = convertWithoutHint("Kandou");
    const Conversion plain = convertWithoutHint("Kandou;aida");

    // Typed with hints off, triggered with `;`.
    typeAscii(ctx_, "Kandou;ai");
    ASSERT_EQ(sekka_context_set_hint_key(ctx_, kSemicolon), 1);
    // Setting the key keeps the romaji typed so far.
    EXPECT_EQ(preedit(ctx_), "Kandou;ai");
    typeAscii(ctx_, "da");
    sekka_context_trigger(ctx_);
    EXPECT_EQ(preedit(ctx_), body.staged);
    sekka_context_reset(ctx_);

    // Typed with `;`, triggered with hints off.
    typeAscii(ctx_, "Kandou;ai");
    ASSERT_EQ(sekka_context_set_hint_key(ctx_, 0), 1);
    typeAscii(ctx_, "da");
    sekka_context_trigger(ctx_);
    EXPECT_EQ(preedit(ctx_), plain.staged);
}
