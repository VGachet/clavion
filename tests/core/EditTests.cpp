// SPDX-License-Identifier: GPL-3.0-or-later
#include "clavion/edit/EditOps.h"
#include "clavion/edit/History.h"
#include "clavion/model/Scale.h"
#include "clavion/model/Snap.h"

#include <catch2/catch_test_macros.hpp>

using namespace clv;

namespace {

Note mk(Tick start, Tick length, int key, std::uint8_t color = 0)
{
    Note n;
    n.start = start;
    n.length = length;
    n.key = static_cast<std::uint8_t>(key);
    n.color = color;
    return n;
}

const Note& at(const Pattern& p, std::size_t i) { return p.notes()[i]; }

} // namespace

// ---------------------------------------------------------------------------
TEST_CASE("History: diff, undo and redo restore exact states", "[history]")
{
    Pattern p;
    const auto a = p.add(mk(0, 240, 60));
    p.add(mk(240, 240, 62));
    const Pattern original = p;

    Pattern edited = p;
    transpose(edited, { a }, 5);
    edited.add(mk(960, 120, 70));
    edited.remove(edited.notes()[1].id);
    edited.setLength(kPPQ * 8);

    History h;
    h.push(diffPatterns(p, edited, "Edit"));
    p = edited;

    CHECK(h.undo(p) == "Edit");
    REQUIRE(p.size() == original.size());
    for (std::size_t i = 0; i < p.size(); ++i)
        CHECK(at(p, i) == at(original, i));
    CHECK(p.length() == original.length());

    CHECK(h.redo(p) == "Edit");
    CHECK(p.size() == edited.size());
    CHECK(p.length() == kPPQ * 8);
}

TEST_CASE("History: empty edits are ignored, new edit clears redo, memory cap", "[history]")
{
    Pattern p;
    p.add(mk(0, 240, 60));
    History h(1); // tiny cap: keeps only the latest edit
    h.push(diffPatterns(p, p, "nothing"));
    CHECK_FALSE(h.canUndo());

    Pattern q = p;
    q.add(mk(480, 240, 64));
    h.push(diffPatterns(p, q, "one"));
    Pattern r = q;
    r.add(mk(960, 240, 67));
    h.push(diffPatterns(q, r, "two"));
    CHECK(h.size() == 1);
    CHECK(h.undoName() == "two");

    History h2;
    h2.push(diffPatterns(p, q, "one"));
    Pattern work = q;
    h2.undo(work);
    CHECK(h2.canRedo());
    h2.push(diffPatterns(work, r, "branch"));
    CHECK_FALSE(h2.canRedo());
}

// ---------------------------------------------------------------------------
TEST_CASE("Snap grids and rounding", "[snap]")
{
    SnapContext ctx;
    CHECK(snapGrid(SnapMode::Step1) == kPPQ / 4);
    CHECK(snapGrid(SnapMode::Beat1) == kPPQ);
    CHECK(snapGrid(SnapMode::Beat3) == kPPQ / 3);
    CHECK(snapGrid(SnapMode::Bar) == kPPQ * 4);
    CHECK(snapGrid(SnapMode::Bar, 3, 4) == kPPQ * 3);
    CHECK(snapGrid(SnapMode::Beat1, 6, 8) == kPPQ / 2);

    CHECK(snapNearest(130, SnapMode::Step1, ctx) == 240);
    CHECK(snapNearest(110, SnapMode::Step1, ctx) == 0);
    CHECK(snapFloor(239, SnapMode::Step1, ctx) == 0);
    CHECK(snapNearest(123, SnapMode::None, ctx) == 123);

    ctx.globalMode = SnapMode::Beat1;
    CHECK(snapNearest(700, SnapMode::Main, ctx) == 960);
    CHECK(effectiveGrid(SnapMode::Main, ctx) == kPPQ);

    ctx.lineGrid = 120;
    CHECK(snapNearest(170, SnapMode::Line, ctx) == 120);
    CHECK(snapNearest(170, SnapMode::Cell, ctx) == 120);
    CHECK(snapNearest(230, SnapMode::Cell, ctx) == 120);

    Pattern p;
    p.add(mk(100, 50, 60));
    ctx.pattern = &p;
    CHECK(snapNearest(140, SnapMode::Events, ctx) == 150);
    ctx.markers = { 1000, 2000 };
    CHECK(snapNearest(1600, SnapMode::Markers, ctx) == 2000);
}

// ---------------------------------------------------------------------------
TEST_CASE("Scales: membership, snapping, names, detection", "[scale]")
{
    CHECK(inScale(60, 0, 1));      // C in C major
    CHECK_FALSE(inScale(61, 0, 1));
    CHECK(inScale(61, 1, 1));      // C# in C# major
    CHECK(snapToScale(61, 0, 1) == 62); // tie goes up
    CHECK(snapToScale(66, 0, 1) == 67);
    CHECK(snapToScale(61, 0, 0) == 61); // chromatic
    CHECK(keyName(60) == "C5");
    CHECK(keyName(69) == "A5");

    Pattern p; // A minor melody
    for (int k : { 57, 59, 60, 62, 64, 65, 67, 69, 57, 57 })
        p.add(mk(0, 480, k));
    const auto d = detectScale(p);
    CHECK(d.score > 0.99);
    CHECK(((d.root == 9 && d.type == 2) || (d.root == 0 && d.type == 1)));
}

// ---------------------------------------------------------------------------
TEST_CASE("Edit ops: move, transpose, rotate, duplicate, delete", "[editops]")
{
    Pattern p;
    const auto a = p.add(mk(0, 240, 60));
    const auto b = p.add(mk(480, 240, 64));

    transpose(p, { a }, 12);
    CHECK(p.find(a)->key == 72);
    transpose(p, { a }, 200);
    CHECK(p.find(a)->key == kMaxKey);

    shiftTime(p, { b }, -1000);
    CHECK(p.find(b)->start == 0);

    rotate(p, { a, b }, -240, 0, 960);
    CHECK(p.find(a)->start == 720);

    CHECK(duplicateInterval(p, { a, b }, kPPQ) == kPPQ);
    const auto copies = duplicate(p, { a, b }, kPPQ);
    CHECK(copies.size() == 2);
    CHECK(p.size() == 4);

    deleteNotes(p, copies);
    CHECK(p.size() == 2);
}

TEST_CASE("Edit ops: lengths, mute, colour, scale snap", "[editops]")
{
    Pattern p;
    const auto a = p.add(mk(0, 900, 61));
    discardLengths(p, { a }, 60);
    CHECK(p.find(a)->length == 60);
    toggleMuted(p, { a });
    CHECK(p.find(a)->muted);
    setMuted(p, { a }, false);
    CHECK_FALSE(p.find(a)->muted);
    setColor(p, { a }, 99);
    CHECK(p.find(a)->color == 15);
    snapKeysToScale(p, { a }, 0, 1);
    CHECK(p.find(a)->key == 62);
}

TEST_CASE("Edit ops: insert / delete space, slice", "[editops]")
{
    Pattern p;
    p.add(mk(0, 480, 60));
    const auto later = p.add(mk(960, 240, 62));
    insertSpace(p, 960, 480);
    CHECK(p.find(later)->start == 1440);
    deleteSpace(p, 480, 480);
    CHECK(p.find(later)->start == 960);

    Pattern s;
    const auto n = s.add(mk(0, 960, 60));
    const auto right = sliceAt(s, 240, 0, 127);
    REQUIRE(right.size() == 1);
    CHECK(s.find(n)->length == 240);
    CHECK(s.find(right[0])->start == 240);
    CHECK(s.find(right[0])->length == 720);

    Pattern d;
    d.add(mk(0, 960, 60));
    sliceDeleteSmallest(d, 240, 0, 127);
    REQUIRE(d.size() == 1);
    CHECK(d.notes()[0].start == 240);

    Pattern si;
    si.add(mk(0, 960, 60));
    sliceAndInsertSpace(si, 480, 240);
    REQUIRE(si.size() == 2);
    CHECK(si.notes()[1].start == 720);
}

TEST_CASE("Select helpers", "[select]")
{
    Pattern p;
    const auto a = p.add(mk(0, 480, 60, 2));
    const auto b = p.add(mk(0, 480, 64));
    const auto c = p.add(mk(240, 480, 67));
    Note m = mk(1920, 240, 72);
    m.muted = true;
    const auto d = p.add(m);

    CHECK(selectInRect(p, 0, 100, 59, 61) == Ids { a });
    CHECK(selectByColor(p, 2) == Ids { a });
    CHECK(selectMuted(p) == Ids { d });

    const auto stacked = selectStacked(p);
    CHECK(stacked == Ids { b });

    const auto overlapping = selectOverlapping(p);
    CHECK(std::find(overlapping.begin(), overlapping.end(), a) == overlapping.end());
    CHECK(std::find(overlapping.begin(), overlapping.end(), c) != overlapping.end());

    CHECK(selectOdd(p, kPPQ / 4) == Ids { c }); // starts 0, 0, 240 (odd step), 1920
    Pattern q;
    const auto e = q.add(mk(240, 10, 60));
    q.add(mk(480, 10, 60));
    CHECK(selectOdd(q, kPPQ / 4) == Ids { e });

    Selection s;
    s.add(a);
    CHECK(selectInvert(p, s).size() == 3);
    CHECK(selectOneMoreAtRandom(p, s, 7).size() == 2);
}

TEST_CASE("Groups expand selection", "[group]")
{
    Pattern p;
    const auto a = p.add(mk(0, 480, 60));
    const auto b = p.add(mk(480, 480, 62));
    p.add(mk(960, 480, 64));
    groupNotes(p, { a, b });
    CHECK(p.find(a)->group != 0);
    CHECK(expandToGroups(p, { a }).size() == 2);
    ungroupNotes(p, { a, b });
    CHECK(expandToGroups(p, { a }).size() == 1);
}

TEST_CASE("Glue merges touching notes of same key and colour only", "[tools][glue]")
{
    Pattern p;
    p.add(mk(0, 240, 60));
    p.add(mk(240, 240, 60));
    p.add(mk(480, 480, 60));
    p.add(mk(1200, 240, 60));            // gap: stays apart
    p.add(mk(0, 960, 64));
    p.add(mk(960, 960, 65));             // other key: no glue
    glue(p, selectAll(p));

    CHECK(p.size() == 4);
    CHECK(p.notes()[0].length == 960); // 60: 0..960
}

TEST_CASE("Quick chop and quick quantize", "[tools][quick]")
{
    Pattern p;
    p.add(mk(100, 700, 60));
    const auto added = quickChop(p, selectAll(p), 240);
    CHECK(added.size() == 3); // 100-240, 240-480, 480-720, 720-800
    CHECK(p.size() == 4);
    CHECK(p.notes()[0].length == 140);
    CHECK(p.notes()[3].end() == 800);

    Pattern q;
    const auto n = q.add(mk(130, 200, 60));
    quickQuantize(q, { n }, 240, true);
    CHECK(q.find(n)->start == 240);
    CHECK(q.find(n)->length == 200);

    Pattern r;
    const auto m = r.add(mk(130, 200, 60)); // end 330 -> 240
    quickQuantize(r, { m }, 240, false);
    CHECK(r.find(m)->start == 240);
    CHECK(r.find(m)->length == 240); // at least one grid unit
}

TEST_CASE("Property helpers", "[props]")
{
    Note n;
    setNormalized(n, NoteProperty::FineTune, 1.0f);
    CHECK(n.fineTune == 120);
    CHECK(formatProperty(NoteProperty::FineTune, 1.0f) == "Fine pitch - +1200 cents");
    CHECK(formatProperty(NoteProperty::Velocity, 0.92f) == "Velocity - 92%");
    CHECK(formatProperty(NoteProperty::Pan, 0.5f) == "Panning - centered");
    CHECK(formatProperty(NoteProperty::Pan, 0.0f) == "Panning - 100% left");
    CHECK(formatProperty(NoteProperty::Repeats, 0.5f) == "Repeats - 1/16");
    CHECK(defaultNormalized(NoteProperty::Pan) == 0.5f);
    CHECK(isBipolar(NoteProperty::Pan));
    CHECK_FALSE(isBipolar(NoteProperty::Velocity));
}
