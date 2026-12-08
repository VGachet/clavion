// SPDX-License-Identifier: GPL-3.0-or-later
#include "clavion/model/Pattern.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <limits>

using namespace clv;

TEST_CASE("Pattern keeps notes sorted by start, then key", "[pattern]")
{
    Pattern p;
    Note a; a.start = 960; a.key = 60;
    Note b; b.start = 0;   b.key = 64;
    Note c; c.start = 0;   c.key = 48;
    p.add(a);
    p.add(b);
    p.add(c);

    REQUIRE(p.size() == 3);
    CHECK(p.notes()[0].key == 48);
    CHECK(p.notes()[1].key == 64);
    CHECK(p.notes()[2].start == 960);
}

TEST_CASE("Pattern assigns unique ids", "[pattern]")
{
    Pattern p;
    const auto id1 = p.add({});
    const auto id2 = p.add({});
    CHECK(id1 != kInvalidNoteId);
    CHECK(id1 != id2);

    Note withId; withId.id = id1; // duplicate id gets a fresh one
    const auto id3 = p.add(withId);
    CHECK(id3 != id1);
    CHECK(id3 != id2);

    Note explicitId; explicitId.id = 500; // unused explicit id is kept
    CHECK(p.add(explicitId) == 500);
    CHECK(p.add({}) == 501);
}

TEST_CASE("Pattern remove, find and update", "[pattern]")
{
    Pattern p;
    Note n; n.start = 100; n.key = 60;
    const auto id = p.add(n);

    REQUIRE(p.find(id) != nullptr);

    Note moved = *p.find(id);
    moved.start = 0;
    moved.key = 72;
    CHECK(p.update(moved));
    CHECK(p.find(id)->key == 72);

    CHECK(p.remove(id));
    CHECK_FALSE(p.remove(id));
    CHECK(p.find(id) == nullptr);
    CHECK_FALSE(p.update(moved));
}

TEST_CASE("Notes are sanitized to their legal ranges", "[pattern]")
{
    Note n;
    n.start = -10;
    n.length = 0;
    n.key = 200;
    n.velocity = 2.0f;
    n.pan = -1.0f;
    n.release = std::numeric_limits<float>::quiet_NaN();
    n.fineTune = 500;
    n.color = 99;
    n.repeats = 99;

    const auto s = sanitized(n);
    CHECK(s.start == 0);
    CHECK(s.length == 1);
    CHECK(s.key == kMaxKey);
    CHECK(s.velocity == 1.0f);
    CHECK(s.pan == 0.0f);
    CHECK(s.release == 0.5f);
    CHECK(s.fineTune == 120);
    CHECK(s.color == 15);
    CHECK(s.repeats == 14);
}

TEST_CASE("Pattern length has a minimum", "[pattern]")
{
    Pattern p;
    p.setLength(1);
    CHECK(p.length() == Pattern::kMinLength);
}

TEST_CASE("Demo pattern is one bar of eight notes", "[pattern]")
{
    const auto p = makeDemoPattern();
    CHECK(p.length() == ticksPerBar());
    CHECK(p.size() == 8);
    for (const auto& n : p.notes())
        CHECK(n.end() <= p.length());
}
