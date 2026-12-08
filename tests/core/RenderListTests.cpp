// SPDX-License-Identifier: GPL-3.0-or-later
#include "clavion/render/RenderList.h"

#include <catch2/catch_test_macros.hpp>

using namespace clv;

TEST_CASE("Velocity and release map to MIDI", "[render]")
{
    CHECK(velocityToMidi(0.0f) == 1); // never a velocity-0 note-on
    CHECK(velocityToMidi(1.0f) == 127);
    CHECK(velocityToMidi(0.5f) == 64);
    CHECK(releaseToMidi(0.0f) == 0);
    CHECK(releaseToMidi(1.0f) == 127);
}

TEST_CASE("Muted notes and keys above 127 are not rendered", "[render]")
{
    Pattern p;
    Note muted; muted.muted = true;
    Note high; high.key = 130;
    Note ok; ok.key = 60;
    p.add(muted);
    p.add(high);
    p.add(ok);

    const auto list = buildRenderList(p);
    REQUIRE(list.events.size() == 2);
    CHECK(list.events[0].type == RenderEventType::NoteOn);
    CHECK(list.events[1].type == RenderEventType::NoteOff);
}

TEST_CASE("Notes are cut at the loop end; notes after it are dropped", "[render]")
{
    Pattern p;
    p.setLength(kPPQ * 4);
    Note longNote; longNote.start = kPPQ * 3; longNote.length = kPPQ * 4;
    Note outside;  outside.start = kPPQ * 5;
    p.add(longNote);
    p.add(outside);

    const auto list = buildRenderList(p);
    REQUIRE(list.events.size() == 2);
    CHECK(list.events[1].tick == kPPQ * 4);
}

TEST_CASE("At equal ticks, note-offs come before note-ons", "[render]")
{
    Pattern p;
    Note a; a.start = 0;   a.length = 480; a.key = 60;
    Note b; b.start = 480; b.length = 480; b.key = 60;
    p.add(a);
    p.add(b);

    const auto list = buildRenderList(p, { 3 });
    REQUIRE(list.events.size() == 4);
    CHECK(list.events[1].tick == 480);
    CHECK(list.events[1].type == RenderEventType::NoteOff);
    CHECK(list.events[2].tick == 480);
    CHECK(list.events[2].type == RenderEventType::NoteOn);
    for (const auto& e : list.events)
        CHECK(e.channel == 3);
}
