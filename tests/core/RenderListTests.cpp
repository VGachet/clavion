// SPDX-License-Identifier: GPL-3.0-or-later
#include "clavion/render/RenderList.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <vector>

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

    RenderOptions o;
    o.midiChannel = 3;
    const auto list = buildRenderList(p, o);
    REQUIRE(list.events.size() == 4);
    CHECK(list.events[1].tick == 480);
    CHECK(list.events[1].type == RenderEventType::NoteOff);
    CHECK(list.events[2].tick == 480);
    CHECK(list.events[2].type == RenderEventType::NoteOn);
    for (const auto& e : list.events)
        CHECK(e.channel() == 3);
}

TEST_CASE("Repeats expand into retriggered notes", "[render]")
{
    CHECK(repeatLength(0) == 0);
    CHECK(repeatLength(1) == kPPQ);
    CHECK(repeatLength(7) == kPPQ / 4);
    CHECK(repeatLength(14) == kPPQ / 24);
    CHECK(repeatLength(15) == 0);

    Pattern p;
    Note n; n.start = 0; n.length = kPPQ; n.repeats = 7; // 1/16 inside a quarter
    p.add(n);
    const auto list = buildRenderList(p);
    int ons = 0;
    for (const auto& e : list.events)
        ons += e.type == RenderEventType::NoteOn ? 1 : 0;
    CHECK(ons == 4);
}

TEST_CASE("Slide notes do not sound in plain mode", "[render]")
{
    Pattern p;
    Note a; a.start = 0; a.length = kPPQ * 2; a.key = 60;
    Note s; s.start = kPPQ; s.length = kPPQ / 2; s.key = 67; s.slide = true;
    p.add(a);
    p.add(s);
    const auto list = buildRenderList(p);
    CHECK(list.events.size() == 2);
}

TEST_CASE("Pitch-bend values", "[render]")
{
    CHECK(pitchBendValue(0.0, 48) == 8192);
    CHECK(pitchBendValue(48.0, 48) == 16383);
    CHECK(pitchBendValue(-48.0, 48) == 0);
    CHECK(pitchBendValue(12.0, 48) == 8192 + 2048);
    CHECK(pitchBendValue(1000.0, 48) == 16383);
}

namespace {

std::vector<RenderEvent> ofStatus(const RenderList& l, int high)
{
    std::vector<RenderEvent> out;
    for (const auto& e : l.events)
        if ((e.status & 0xf0) == high)
            out.push_back(e);
    return out;
}

} // namespace

TEST_CASE("MPE puts overlapping notes on separate member channels with expression", "[render][mpe]")
{
    Pattern p;
    Note a; a.start = 0; a.length = kPPQ; a.key = 60; a.fineTune = 120; a.pan = 0.0f; a.modX = 1.0f; a.modY = 0.5f;
    Note b; b.start = 0; b.length = kPPQ; b.key = 64; b.fineTune = -120;
    p.add(a);
    p.add(b);

    RenderOptions o;
    o.mode = OutputMode::Mpe;
    const auto list = buildRenderList(p, o);

    const auto ons = ofStatus(list, 0x90);
    REQUIRE(ons.size() == 2);
    CHECK(ons[0].channel() != ons[1].channel());
    for (const auto& on : ons)
    {
        CHECK(on.channel() >= 1);
        CHECK(on.channel() <= 15);
    }

    // each note-on is preceded (same tick) by its pitch bend on its own channel
    const auto bends = ofStatus(list, 0xE0);
    REQUIRE(bends.size() == 2);
    for (const auto& on : ons)
    {
        const auto it = std::find_if(bends.begin(), bends.end(), [&](const RenderEvent& e) { return e.channel() == on.channel(); });
        REQUIRE(it != bends.end());
        const int value = it->data1 | (it->data2 << 7);
        const double semis = on.key() == 60 ? 12.0 : -12.0;
        CHECK(value == pitchBendValue(semis, 48));
    }

    // pressure after note-on, CC74 = modX, CC10 = pan
    CHECK(ofStatus(list, 0xD0).size() == 2);
    bool sawModX = false, sawPan = false;
    for (const auto& e : ofStatus(list, 0xB0))
    {
        if (e.data1 == 74 && e.data2 == 127) sawModX = true;
        if (e.data1 == 10 && e.data2 == 0) sawPan = true;
    }
    CHECK(sawModX);
    CHECK(sawPan);

    // ordering at tick 0: controls, then note-ons, then pressure
    bool seenOn = false;
    for (const auto& e : list.events)
    {
        if (e.tick != 0) break;
        if (e.type == RenderEventType::NoteOn) seenOn = true;
        if (e.type == RenderEventType::Control) CHECK_FALSE(seenOn);
    }
}

TEST_CASE("MPE slide note bends the overlapping note towards its pitch", "[render][mpe]")
{
    Pattern p;
    Note a; a.start = 0; a.length = kPPQ * 2; a.key = 60;
    Note s; s.start = kPPQ; s.length = kPPQ / 2; s.key = 67; s.slide = true;
    p.add(a);
    p.add(s);

    RenderOptions o;
    o.mode = OutputMode::Mpe;
    const auto list = buildRenderList(p, o);

    CHECK(ofStatus(list, 0x90).size() == 1); // the slide note itself is silent
    const auto bends = ofStatus(list, 0xE0);
    REQUIRE(bends.size() > 2);
    const auto& last = bends.back();
    CHECK(last.tick == kPPQ + kPPQ / 2);
    CHECK((last.data1 | (last.data2 << 7)) == pitchBendValue(7.0, 48));
}

TEST_CASE("MPE porta note starts at the previous pitch and glides", "[render][mpe]")
{
    Pattern p;
    Note a; a.start = 0; a.length = kPPQ; a.key = 60;
    Note b; b.start = kPPQ; b.length = kPPQ; b.key = 65; b.porta = true;
    p.add(a);
    p.add(b);

    RenderOptions o;
    o.mode = OutputMode::Mpe;
    const auto list = buildRenderList(p, o);

    std::vector<RenderEvent> bendsAtB;
    for (const auto& e : ofStatus(list, 0xE0))
        if (e.tick >= kPPQ)
            bendsAtB.push_back(e);
    REQUIRE(bendsAtB.size() >= 2);
    CHECK((bendsAtB.front().data1 | (bendsAtB.front().data2 << 7)) == pitchBendValue(-5.0, 48));
    CHECK((bendsAtB.back().data1 | (bendsAtB.back().data2 << 7)) == pitchBendValue(0.0, 48));
}

TEST_CASE("MPE uses at most 15 member channels and steals when full", "[render][mpe]")
{
    Pattern p;
    for (int k = 0; k < 20; ++k)
    {
        Note n; n.start = 0; n.length = kPPQ; n.key = static_cast<std::uint8_t>(40 + k);
        p.add(n);
    }
    RenderOptions o;
    o.mode = OutputMode::Mpe;
    const auto list = buildRenderList(p, o);
    for (const auto& e : list.events)
    {
        CHECK(e.channel() >= 1);
        CHECK(e.channel() <= 15);
    }
}

namespace {

int bendOf(const RenderEvent& e)
{
    return e.data1 | (e.data2 << 7);
}

RenderOptions monoBend(int range = 12)
{
    RenderOptions o;
    o.mode = OutputMode::MonoBend;
    o.midiChannel = 3;
    o.mpeBendRange = range;
    return o;
}

} // namespace

TEST_CASE("Mono bend: a slide bends the channel, everything on one channel", "[render][monobend]")
{
    Pattern p;
    Note a; a.start = 0; a.length = kPPQ * 2; a.key = 60;
    Note s; s.start = kPPQ; s.length = kPPQ / 2; s.key = 67; s.slide = true;
    p.add(a);
    p.add(s);

    const auto list = buildRenderList(p, monoBend());
    for (const auto& e : list.events)
        CHECK(e.channel() == 3);
    CHECK(ofStatus(list, 0x90).size() == 1); // the slide note is silent

    const auto bends = ofStatus(list, 0xE0);
    REQUIRE(bends.size() > 2);
    CHECK(bends.front().tick == 0);
    CHECK(bendOf(bends.front()) == 8192); // note-on starts in tune
    CHECK(bends.back().tick == kPPQ + kPPQ / 2);
    CHECK(bendOf(bends.back()) == pitchBendValue(7.0, 12));
    for (const auto& e : bends)
        if (e.tick > 0)
            CHECK(e.tick > kPPQ); // nothing moves before the slide starts
}

TEST_CASE("Mono bend: the next note resets the bend and cuts the glide", "[render][monobend]")
{
    Pattern p;
    Note a; a.start = 0; a.length = kPPQ * 2; a.key = 60;
    Note s; s.start = kPPQ; s.length = kPPQ * 2; s.key = 72; s.slide = true; // longer than a
    Note b; b.start = kPPQ * 2; b.length = kPPQ; b.key = 55;
    p.add(a);
    p.add(s);
    p.add(b);

    const auto list = buildRenderList(p, monoBend());
    const auto bends = ofStatus(list, 0xE0);
    REQUIRE(! bends.empty());
    CHECK(bends.back().tick == kPPQ * 2);
    CHECK(bendOf(bends.back()) == 8192);

    // the reset comes before b's note-on
    bool seenReset = false;
    for (const auto& e : list.events)
    {
        if (e.tick == kPPQ * 2 && (e.status & 0xf0) == 0xE0 && bendOf(e) == 8192)
            seenReset = true;
        if (e.tick == kPPQ * 2 && (e.status & 0xf0) == 0x90)
            CHECK(seenReset);
    }
}

TEST_CASE("Mono bend: chained slides continue from the pitch reached", "[render][monobend]")
{
    Pattern p;
    Note a; a.start = 0; a.length = kPPQ * 4; a.key = 60;
    Note s1; s1.start = kPPQ; s1.length = kPPQ; s1.key = 67; s1.slide = true;
    Note s2; s2.start = kPPQ * 2; s2.length = kPPQ; s2.key = 64; s2.slide = true;
    p.add(a);
    p.add(s1);
    p.add(s2);

    const auto list = buildRenderList(p, monoBend());
    const auto bends = ofStatus(list, 0xE0);
    int at2 = -1, at3 = -1, afterS2Start = -1;
    for (const auto& e : bends)
    {
        if (e.tick == kPPQ * 2) at2 = bendOf(e);
        if (e.tick == kPPQ * 3) at3 = bendOf(e);
        if (afterS2Start < 0 && e.tick > kPPQ * 2) afterS2Start = bendOf(e);
    }
    CHECK(at2 == pitchBendValue(7.0, 12));
    CHECK(at3 == pitchBendValue(4.0, 12));
    // the second ramp starts near +7, not from zero
    CHECK(afterS2Start > pitchBendValue(6.0, 12));
    CHECK(bends.back().tick == kPPQ * 3);
}

TEST_CASE("Mono bend: slides only act on notes of their colour", "[render][monobend]")
{
    Pattern p;
    Note a; a.start = 0; a.length = kPPQ * 2; a.key = 60; a.color = 2;
    Note s; s.start = kPPQ; s.length = kPPQ / 2; s.key = 67; s.slide = true; s.color = 5;
    p.add(a);
    p.add(s);

    const auto bends = ofStatus(buildRenderList(p, monoBend()), 0xE0);
    REQUIRE(bends.size() == 1); // only the note-on reset
    CHECK(bendOf(bends.front()) == 8192);
}

TEST_CASE("Mono bend: porta and fine pitch", "[render][monobend]")
{
    Pattern p;
    Note a; a.start = 0; a.length = kPPQ; a.key = 60;
    Note b; b.start = kPPQ; b.length = kPPQ; b.key = 65; b.porta = true; b.fineTune = 5; // +0.5 semitone
    p.add(a);
    p.add(b);

    const auto bends = ofStatus(buildRenderList(p, monoBend()), 0xE0);
    std::vector<RenderEvent> atB;
    for (const auto& e : bends)
        if (e.tick >= kPPQ)
            atB.push_back(e);
    REQUIRE(atB.size() >= 2);
    CHECK(bendOf(atB.front()) == pitchBendValue(-5.0, 12));
    CHECK(bendOf(atB.back()) == pitchBendValue(0.5, 12));
}

TEST_CASE("Plain mode sends no pitch bend, even with slides", "[render]")
{
    Pattern p;
    Note a; a.start = 0; a.length = kPPQ * 2; a.key = 60;
    Note s; s.start = kPPQ; s.length = kPPQ / 2; s.key = 67; s.slide = true;
    p.add(a);
    p.add(s);
    for (const auto& e : buildRenderList(p).events)
        CHECK((e.status & 0xf0) != 0xE0);
}
