// SPDX-License-Identifier: GPL-3.0-or-later
// Behavioural tests of the v1 processing tools. Where FL Studio's exact
// behaviour is still unknown ([?] in SPEC_PARITE.md), these tests pin down
// Clavion's documented behaviour; golden FL fixtures will refine them (M6).
#include "clavion/tools/Tools.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>

using namespace clv;

namespace {

Note mk(Tick start, Tick length, int key, float vel = 0.8f)
{
    Note n;
    n.start = start;
    n.length = length;
    n.key = static_cast<std::uint8_t>(key);
    n.velocity = vel;
    return n;
}

std::vector<Note> sortedByStartKey(const Pattern& p)
{
    return p.notes(); // pattern keeps (start, key) order
}

} // namespace

// ---------------------------------------------------------------------------
TEST_CASE("Quantize: grid, amounts, sensitivity and modes", "[tools][quantize]")
{
    QuantizeParams q;
    q.grid = 240;

    SECTION("full start quantize, leave duration")
    {
        Pattern p;
        const auto a = p.add(mk(100, 300, 60));
        quantize(p, { a }, q);
        CHECK(p.find(a)->start == 0);
        CHECK(p.find(a)->length == 300);
    }
    SECTION("half strength")
    {
        Pattern p;
        const auto a = p.add(mk(100, 300, 60));
        q.start = 0.5f;
        quantize(p, { a }, q);
        CHECK(p.find(a)->start == 50);
    }
    SECTION("zero sensitivity leaves notes alone")
    {
        Pattern p;
        const auto a = p.add(mk(100, 300, 60));
        q.sensitivity = 0.0f;
        quantize(p, { a }, q);
        CHECK(p.find(a)->start == 100);
    }
    SECTION("low sensitivity only catches notes close to the grid")
    {
        Pattern p;
        const auto near = p.add(mk(250, 100, 60)); // 10 ticks from 240
        const auto far = p.add(mk(110, 100, 62));  // 110 ticks from 0
        q.sensitivity = 0.25f;                     // threshold 30 ticks
        quantize(p, { near, far }, q);
        CHECK(p.find(near)->start == 240);
        CHECK(p.find(far)->start == 110);
    }
    SECTION("leave end time keeps the end")
    {
        Pattern p;
        const auto a = p.add(mk(100, 300, 60)); // end 400
        q.mode = QuantizeMode::LeaveEndTime;
        quantize(p, { a }, q);
        CHECK(p.find(a)->start == 0);
        CHECK(p.find(a)->end() == 400);
    }
    SECTION("quantize duration rounds the length")
    {
        Pattern p;
        const auto a = p.add(mk(100, 300, 60));
        q.mode = QuantizeMode::QuantizeDuration;
        quantize(p, { a }, q);
        CHECK(p.find(a)->length == 240);
    }
    SECTION("quantize end time snaps the end")
    {
        Pattern p;
        const auto a = p.add(mk(100, 300, 60)); // end 400 -> 480
        q.mode = QuantizeMode::QuantizeEndTime;
        quantize(p, { a }, q);
        CHECK(p.find(a)->start == 0);
        CHECK(p.find(a)->end() == 480);
    }
}

TEST_CASE("Quantize: groove template moves off-beats and mixes levels", "[tools][quantize]")
{
    const auto& grooves = grooveTemplates();
    const auto swing = std::find_if(grooves.begin(), grooves.end(), [](const Template& t) { return t.name == "Swing 16ths 66% (triplet)"; });
    REQUIRE(swing != grooves.end());

    Pattern p;
    const auto on = p.add(mk(0, 100, 60, 1.0f));
    const auto off = p.add(mk(240, 100, 60, 1.0f));
    QuantizeParams q;
    q.groove = &*swing;
    q.levels.velocity = 1.0f;
    quantize(p, { on, off }, q);
    CHECK(p.find(on)->start == 0);
    CHECK(p.find(off)->start == 320); // 2/3 of an 8th
    CHECK(p.find(off)->velocity == swing->notes[1].velocity);
}

// ---------------------------------------------------------------------------
TEST_CASE("Chop: pattern pieces, transposition, absolute vs relative", "[tools][chop]")
{
    Template t;
    t.length = 240;
    Note a = mk(0, 120, 60);
    Note b = mk(120, 120, 72);
    t.notes = { a, b };

    SECTION("absolute")
    {
        Pattern p;
        const auto n = p.add(mk(0, 480, 50));
        ChopParams c;
        c.pattern = &t;
        const auto out = chop(p, { n }, c);
        CHECK(out.size() == 4);
        const auto notes = sortedByStartKey(p);
        CHECK(notes[0].key == 50);
        CHECK(notes[1].key == 62); // +12 from the template's C6
        CHECK(notes[1].start == 120);
        CHECK(notes[3].end() == 480);
    }
    SECTION("relative follows the note start")
    {
        Pattern p;
        const auto n = p.add(mk(60, 240, 50));
        ChopParams c;
        c.pattern = &t;
        c.absolute = false;
        chop(p, { n }, c);
        REQUIRE(p.size() == 2);
        CHECK(p.notes()[0].start == 60);
        CHECK(p.notes()[1].start == 180);
    }
    SECTION("absolute aligns to the grid, cutting the first piece")
    {
        Pattern p;
        const auto n = p.add(mk(60, 240, 50));
        ChopParams c;
        c.pattern = &t;
        chop(p, { n }, c);
        REQUIRE(p.size() == 3);
        CHECK(p.notes()[0].start == 60);
        CHECK(p.notes()[0].length == 60);
    }
    SECTION("time multiplier and grouping")
    {
        Pattern p;
        const auto n = p.add(mk(0, 480, 50));
        ChopParams c;
        c.pattern = &t;
        c.timeMul = 1; // 2x slower: 480 ticks per cycle
        c.groupNotes = true;
        chop(p, { n }, c);
        REQUIRE(p.size() == 2);
        CHECK(p.notes()[0].length == 240);
        CHECK(p.notes()[0].group != 0);
        CHECK(p.notes()[0].group == p.notes()[1].group);
    }
    SECTION("yellow sets length, blue keeps the original pitch")
    {
        Template y;
        y.length = 9999;
        Note blue = mk(0, 120, 72);
        blue.color = kTemplateBlue;
        Note yellow = mk(0, 480, 60);
        yellow.color = kTemplateYellow;
        y.notes = { blue, yellow };
        CHECK(y.effectiveLength() == 480);

        Pattern p;
        const auto n = p.add(mk(0, 960, 50));
        ChopParams c;
        c.pattern = &y;
        chop(p, { n }, c);
        REQUIRE(p.size() == 2);
        CHECK(p.notes()[0].key == 50);
        CHECK(p.notes()[1].start == 480);
    }
}

// ---------------------------------------------------------------------------
TEST_CASE("Arpeggiate: order, range, sync, gate", "[tools][arp]")
{
    Template step;
    step.length = 240;
    step.notes = { mk(0, 240, 60) };

    const auto chord = [](Pattern& p, Tick len) {
        return Ids { p.add(mk(0, len, 60)), p.add(mk(0, len, 64)), p.add(mk(0, len, 67)) };
    };
    const auto keys = [](const Pattern& p) {
        std::vector<int> k;
        for (const auto& n : p.notes())
            k.push_back(n.key);
        return k;
    };

    SECTION("block sync repeats the up sequence until the chord ends")
    {
        Pattern p;
        const auto ids = chord(p, 960);
        ArpParams a;
        a.pattern = &step;
        arpeggiate(p, ids, a);
        CHECK(keys(p) == std::vector<int> { 60, 64, 67, 60 });
    }
    SECTION("range 2 and alternate range mode")
    {
        Pattern p;
        const auto ids = chord(p, 240 * 10);
        ArpParams a;
        a.pattern = &step;
        a.range = 2;
        a.rangeMode = ArpOrder::Alternate;
        arpeggiate(p, ids, a);
        CHECK(keys(p) == std::vector<int> { 60, 64, 67, 72, 76, 79, 76, 72, 67, 64 });
    }
    SECTION("flip pattern goes down")
    {
        Pattern p;
        const auto ids = chord(p, 720);
        ArpParams a;
        a.pattern = &step;
        a.patternMode = ArpOrder::Flip;
        arpeggiate(p, ids, a);
        CHECK(keys(p) == std::vector<int> { 67, 64, 60 });
    }
    SECTION("time sync plays the pattern once")
    {
        Pattern p;
        const auto ids = chord(p, 960);
        ArpParams a;
        a.pattern = &step;
        a.sync = ArpSync::Time;
        arpeggiate(p, ids, a);
        CHECK(p.size() == 1);
    }
    SECTION("chord sync stops at the first note-off")
    {
        Pattern p;
        const Ids ids { p.add(mk(0, 960, 60)), p.add(mk(0, 480, 64)) };
        ArpParams a;
        a.pattern = &step;
        a.sync = ArpSync::Chord;
        arpeggiate(p, ids, a);
        CHECK(p.size() == 2);
        CHECK(p.notes().back().end() <= 480);
    }
    SECTION("gate shortens steps, time multiplier slows them")
    {
        Pattern p;
        const auto ids = chord(p, 960);
        ArpParams a;
        a.pattern = &step;
        a.gate = 0.5f;
        a.timeMul = 1; // 2x slower
        arpeggiate(p, ids, a);
        REQUIRE(p.size() == 2);
        CHECK(p.notes()[0].length == 240);
        CHECK(p.notes()[1].start == 480);
    }
    SECTION("template pitch offsets transpose steps")
    {
        Template oct;
        oct.length = 480;
        oct.notes = { mk(0, 240, 60), mk(240, 240, 72) };
        Pattern p;
        const Ids ids { p.add(mk(0, 480, 60)) };
        ArpParams a;
        a.pattern = &oct;
        arpeggiate(p, ids, a);
        CHECK(keys(p) == std::vector<int> { 60, 72 });
    }
    SECTION("built-in presets all produce notes")
    {
        for (const auto& t : arpPatterns())
        {
            Pattern p;
            const auto ids = chord(p, 1920);
            ArpParams a;
            a.pattern = &t;
            arpeggiate(p, ids, a);
            CHECK(p.size() > 0);
            for (const auto& n : p.notes())
                CHECK(n.end() <= 1920);
        }
    }
}

// ---------------------------------------------------------------------------
TEST_CASE("Strum: offsets, direction, velocity, preserve end", "[tools][strum]")
{
    const auto make = [](Pattern& p) {
        return Ids { p.add(mk(0, 960, 60, 1.0f)), p.add(mk(0, 960, 64, 1.0f)), p.add(mk(0, 960, 67, 1.0f)) };
    };
    const auto startOf = [](const Pattern& p, int key) {
        for (const auto& n : p.notes())
            if (n.key == key) return n;
        return Note {};
    };

    SECTION("positive time strums low to high, linear")
    {
        Pattern p;
        const auto ids = make(p);
        StrumParams s;
        s.time = 0.5f; // 480 ticks over the chord
        strum(p, ids, s);
        CHECK(startOf(p, 60).start == 0);
        CHECK(startOf(p, 64).start == 240);
        CHECK(startOf(p, 67).start == 480);
        CHECK(startOf(p, 67).length == 960); // whole note shifted
    }
    SECTION("negative time strums high to low")
    {
        Pattern p;
        const auto ids = make(p);
        StrumParams s;
        s.time = -0.5f;
        strum(p, ids, s);
        CHECK(startOf(p, 67).start == 0);
        CHECK(startOf(p, 60).start == 480);
    }
    SECTION("preserve end keeps the chord end")
    {
        Pattern p;
        const auto ids = make(p);
        StrumParams s;
        s.time = 0.5f;
        s.preserveEnd = true;
        strum(p, ids, s);
        CHECK(startOf(p, 67).end() == 960);
    }
    SECTION("trigger ahead centres the strum on the beat")
    {
        Pattern p;
        const Ids ids { p.add(mk(960, 960, 60)), p.add(mk(960, 960, 64)), p.add(mk(960, 960, 67)) };
        StrumParams s;
        s.time = 0.5f;
        s.triggerAhead = true;
        strum(p, ids, s);
        CHECK(startOf(p, 60).start == 720);
        CHECK(startOf(p, 64).start == 960);
        CHECK(startOf(p, 67).start == 1200);
    }
    SECTION("positive velocity decreases along the strum")
    {
        Pattern p;
        const auto ids = make(p);
        StrumParams s;
        s.velocity = 0.5f;
        strum(p, ids, s);
        CHECK(startOf(p, 60).velocity == 1.0f);
        CHECK(startOf(p, 67).velocity < startOf(p, 64).velocity);
    }
    SECTION("single notes are not strummed; alternate flips every chord")
    {
        Pattern p;
        const auto single = p.add(mk(0, 480, 72));
        Ids ids { single };
        for (Tick t : { Tick(960), Tick(1920) })
            for (int k : { 60, 64 })
                ids.push_back(p.add(mk(t, 480, k)));
        StrumParams s;
        s.time = 0.25f;
        s.alternate = true;
        strum(p, ids, s);
        CHECK(p.find(single)->start == 0);
        // chord 1 up (60 first), chord 2 down (64 first)
        for (const auto& n : p.notes())
        {
            if (n.start >= 960 && n.start < 1920 && n.key == 60) CHECK(n.start == 960);
            if (n.start >= 1920 && n.key == 64) CHECK(n.start == 1920);
        }
    }
    SECTION("end section lengthens later notes")
    {
        Pattern p;
        const auto ids = make(p);
        StrumParams s;
        s.startOn = false;
        s.endOn = true;
        s.endTime = 0.5f;
        strum(p, ids, s);
        CHECK(startOf(p, 60).length == 960);
        CHECK(startOf(p, 67).length == 960 + 480);
    }
    SECTION("tension bends the spacing")
    {
        Pattern p;
        const auto ids = make(p);
        StrumParams s;
        s.time = 0.5f;
        s.timeTension = 1.0f;
        strum(p, ids, s);
        CHECK(startOf(p, 64).start > 240); // accelerating: middle note earlier in the curve
    }
}

// ---------------------------------------------------------------------------
TEST_CASE("Flip: horizontal mirror, preserve starts, vertical", "[tools][flip]")
{
    const auto make = [](Pattern& p) {
        return Ids { p.add(mk(240, 240, 60)), p.add(mk(480, 480, 64)), p.add(mk(960, 240, 72)) };
    };

    SECTION("horizontal mirrors inside the span [240, 1200)")
    {
        Pattern p;
        const auto ids = make(p);
        FlipParams f;
        flip(p, ids, f);
        CHECK(p.find(ids[0])->start == 960);  // 240+1200-480
        CHECK(p.find(ids[1])->start == 480);  // 240+1200-960
        CHECK(p.find(ids[2])->start == 240);
    }
    SECTION("preserve start times mirrors starts only")
    {
        Pattern p;
        const auto ids = make(p);
        FlipParams f;
        f.preserveStartTimes = true;
        flip(p, ids, f);
        CHECK(p.find(ids[0])->start == 960);
        CHECK(p.find(ids[1])->start == 720);
        CHECK(p.find(ids[1])->length == 480);
    }
    SECTION("vertical mirrors keys inside [60, 72]")
    {
        Pattern p;
        const auto ids = make(p);
        FlipParams f;
        f.horizontal = false;
        f.vertical = true;
        flip(p, ids, f);
        CHECK(p.find(ids[0])->key == 72);
        CHECK(p.find(ids[1])->key == 68);
        CHECK(p.find(ids[2])->key == 60);
    }
    SECTION("flip twice is the identity")
    {
        Pattern p;
        const auto ids = make(p);
        const Pattern before = p;
        FlipParams f;
        f.vertical = true;
        flip(p, ids, f);
        flip(p, ids, f);
        for (std::size_t i = 0; i < p.size(); ++i)
            CHECK(p.notes()[i] == before.notes()[i]);
    }
}

TEST_CASE("Built-in templates are valid", "[tools][templates]")
{
    for (const auto* list : { &grooveTemplates(), &chopPatterns(), &arpPatterns() })
        for (const auto& t : *list)
        {
            INFO(t.name);
            CHECK_FALSE(t.name.empty());
            CHECK(t.effectiveLength() > 0);
            REQUIRE_FALSE(t.notes.empty());
            for (const auto& n : t.notes)
                CHECK(n.end() <= t.effectiveLength());
        }

    Pattern p;
    p.add(mk(480, 240, 60));
    p.add(mk(960, 100, 62));
    const auto t = templateFromPattern(p, "user");
    CHECK(t.notes.front().start == 0);
    CHECK(t.length == kPPQ);
}
