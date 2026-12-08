// SPDX-License-Identifier: GPL-3.0-or-later
#include "clavion/io/StateCodec.h"

#include <catch2/catch_test_macros.hpp>

using namespace clv;

namespace {

constexpr std::size_t kHeaderSize = 4 + 4 + 1 + 8 + 4;
constexpr std::size_t kNoteSizeV1 = 4 + 8 + 8 + 1 + 5 * 4 + 2 + 1 + 1 + 4 + 3;

PluginState sampleState()
{
    PluginState s;
    s.midiChannel = 5;
    s.pattern.setLength(kPPQ * 8);
    Note n;
    n.start = 123;
    n.length = 456;
    n.key = 131;
    n.velocity = 0.25f;
    n.release = 0.75f;
    n.pan = 0.1f;
    n.modX = 0.2f;
    n.modY = 0.3f;
    n.fineTune = -77;
    n.color = 9;
    n.repeats = 7;
    n.group = 42;
    n.slide = true;
    n.porta = false;
    n.muted = true;
    s.pattern.add(n);
    s.pattern.add(Note {});
    return s;
}

} // namespace

TEST_CASE("State round-trips every note property", "[state]")
{
    const auto in = sampleState();
    const auto bytes = encodeState(in);
    const auto out = decodeState(bytes.data(), bytes.size());

    REQUIRE(out.has_value());
    CHECK(out->midiChannel == 5);
    CHECK(out->pattern.length() == in.pattern.length());
    REQUIRE(out->pattern.size() == in.pattern.size());
    for (std::size_t i = 0; i < in.pattern.size(); ++i)
        CHECK(out->pattern.notes()[i] == in.pattern.notes()[i]);
}

TEST_CASE("State v2 layout: v1 prefix is frozen, extension follows", "[state]")
{
    const auto bytes = encodeState(sampleState());
    constexpr std::size_t v1Size = kHeaderSize + 2 * kNoteSizeV1;
    REQUIRE(bytes.size() == v1Size + 11 + 4); // 11 x u8 settings + u32 markerCount (0)
    CHECK(bytes[0] == 'C');
    CHECK(bytes[1] == 'L');
    CHECK(bytes[2] == 'V');
    CHECK(bytes[3] == 'N');
    CHECK(bytes[4] == 2); // version, little-endian
    CHECK(bytes[5] == 0);
    CHECK(bytes[8] == 5); // MIDI channel
}

TEST_CASE("v1 states (M0) still load with v2 defaults", "[state][migration]")
{
    auto bytes = encodeState(sampleState());
    bytes.resize(kHeaderSize + 2 * kNoteSizeV1);
    bytes[4] = 1;
    const auto out = decodeState(bytes.data(), bytes.size());
    REQUIRE(out.has_value());
    CHECK(out->midiChannel == 5);
    CHECK(out->pattern.size() == 2);
    CHECK(out->outputMode == OutputMode::Plain);
    CHECK(out->mpeBendRange == 48);
    CHECK(out->markers.empty());
}

TEST_CASE("v2 settings and markers round-trip", "[state]")
{
    auto in = sampleState();
    in.outputMode = OutputMode::Mpe;
    in.mpeBendRange = 24;
    in.scale.root = 9;
    in.scale.type = 2;
    in.scale.snapNotes = true;
    in.tsNumerator = 7;
    in.tsDenominator = 8;
    in.globalSnap = SnapMode::Beat3;
    in.keyboardLayout = KeyboardLayout::AzertyMac;
    in.markers = { { 960, "Drop \xc3\xa9", MarkerType::Normal }, { 3840, "", MarkerType::PatternLength } };
    const auto bytes = encodeState(in);
    const auto out = decodeState(bytes.data(), bytes.size());
    REQUIRE(out.has_value());
    CHECK(out->outputMode == OutputMode::Mpe);
    CHECK(out->mpeBendRange == 24);
    CHECK(out->scale.root == 9);
    CHECK(out->scale.type == 2);
    CHECK(out->scale.snapNotes);
    CHECK(out->tsNumerator == 7);
    CHECK(out->tsDenominator == 8);
    CHECK(out->globalSnap == SnapMode::Beat3);
    CHECK(out->keyboardLayout == KeyboardLayout::AzertyMac);
    CHECK(out->markers == in.markers);
}

TEST_CASE("Corrupt, truncated or future states are rejected", "[state]")
{
    auto bytes = encodeState(sampleState());

    SECTION("bad magic")
    {
        bytes[0] = 'X';
        CHECK_FALSE(decodeState(bytes.data(), bytes.size()).has_value());
    }

    SECTION("truncated")
    {
        for (std::size_t len = 0; len < bytes.size(); len += 7)
            CHECK_FALSE(decodeState(bytes.data(), len).has_value());
    }

    SECTION("newer version")
    {
        bytes[4] = static_cast<std::uint8_t>(kStateVersion + 1);
        CHECK_FALSE(decodeState(bytes.data(), bytes.size()).has_value());
    }

    SECTION("null")
    {
        CHECK_FALSE(decodeState(nullptr, 0).has_value());
    }
}

TEST_CASE("Mono bend output mode round-trips", "[state]")
{
    auto in = sampleState();
    in.outputMode = OutputMode::MonoBend;
    in.midiChannel = 9;
    in.mpeBendRange = 12;
    const auto bytes = encodeState(in);
    const auto out = decodeState(bytes.data(), bytes.size());
    REQUIRE(out.has_value());
    CHECK(out->outputMode == OutputMode::MonoBend);
    CHECK(out->midiChannel == 9);
    CHECK(out->mpeBendRange == 12);
}
