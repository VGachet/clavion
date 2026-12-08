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

TEST_CASE("State v1 layout is frozen", "[state]")
{
    const auto bytes = encodeState(sampleState());
    REQUIRE(bytes.size() == kHeaderSize + 2 * kNoteSizeV1);
    CHECK(bytes[0] == 'C');
    CHECK(bytes[1] == 'L');
    CHECK(bytes[2] == 'V');
    CHECK(bytes[3] == 'N');
    CHECK(bytes[4] == 1); // version, little-endian
    CHECK(bytes[5] == 0);
    CHECK(bytes[8] == 5); // MIDI channel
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
