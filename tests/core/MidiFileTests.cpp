// SPDX-License-Identifier: GPL-3.0-or-later
#include "clavion/io/MidiFile.h"

#include <catch2/catch_test_macros.hpp>

using namespace clv;

TEST_CASE("MIDI export/import round trip keeps timing, keys, velocities, channels", "[midi]")
{
    Pattern p;
    Note a; a.start = 0; a.length = 480; a.key = 60; a.velocity = 1.0f; a.release = 0.0f;
    Note b; b.start = 240; b.length = 960; b.key = 72; b.velocity = 0.5f; b.color = 3;
    Note muted; muted.start = 0; muted.key = 50; muted.muted = true;
    p.add(a);
    p.add(b);
    p.add(muted);

    MidiExportOptions o;
    o.bpm = 140.0;
    o.ppq = 96;
    const auto bytes = writeMidiFile(p, o);
    REQUIRE(bytes.size() > 22);
    CHECK(bytes[0] == 'M');

    std::string err;
    const auto r = readMidiFile(bytes.data(), bytes.size(), &err);
    REQUIRE(r.has_value());
    CHECK(err.empty());
    CHECK(r->bpm > 139.9);
    CHECK(r->bpm < 140.1);
    REQUIRE(r->pattern.size() == 2); // muted note not exported
    const auto& n0 = r->pattern.notes()[0];
    const auto& n1 = r->pattern.notes()[1];
    CHECK(n0.start == 0);
    CHECK(n0.length == 480);
    CHECK(n0.velocity == 1.0f);
    CHECK(n1.start == 240);
    CHECK(n1.length == 960);
    CHECK(n1.key == 72);
    CHECK(n1.color == 3);
    CHECK(n1.velocity > 0.49f);
    CHECK(n1.velocity < 0.51f);
    CHECK(r->pattern.length() == ticksPerBar());
}

TEST_CASE("MIDI import handles running status, note-on velocity 0, type 1 files", "[midi]")
{
    // type 1, 2 tracks, PPQ 480
    const std::vector<std::uint8_t> file {
        'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 1, 0, 2, 0x01, 0xE0,
        'M', 'T', 'r', 'k', 0, 0, 0, 11,
        0x00, 0xFF, 0x51, 0x03, 0x07, 0xA1, 0x20, // 120 bpm
        0x00, 0xFF, 0x2F, 0x00,
        'M', 'T', 'r', 'k', 0, 0, 0, 18,
        0x00, 0x91, 60, 100,        // note on ch2
        0x00, 64, 90,               // running status
        0x83, 0x60, 60, 0,          // +480: note-on vel 0 = off
        0x00, 64, 0,
        0x00, 0xFF, 0x2F, 0x00,
    };
    const auto r = readMidiFile(file.data(), file.size());
    REQUIRE(r.has_value());
    CHECK(r->bpm == 120.0);
    REQUIRE(r->pattern.size() == 2);
    CHECK(r->pattern.notes()[0].length == kPPQ); // 480 @ PPQ 480 = 1 beat
    CHECK(r->pattern.notes()[0].color == 1);
}

TEST_CASE("MIDI import rejects garbage without crashing", "[midi]")
{
    const std::vector<std::uint8_t> junk { 'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 0x80, 0x00 };
    std::string err;
    CHECK_FALSE(readMidiFile(junk.data(), junk.size(), &err).has_value());
    CHECK_FALSE(err.empty());
    CHECK_FALSE(readMidiFile(nullptr, 0).has_value());

    // truncated at every length
    Pattern p;
    p.add(Note {});
    const auto good = writeMidiFile(p);
    for (std::size_t len = 0; len < good.size(); ++len)
        (void) readMidiFile(good.data(), len); // must not crash
}
