// SPDX-License-Identifier: GPL-3.0-or-later
#include "clavion/render/Scheduler.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <cstdint>
#include <vector>

using namespace clv;

namespace {

struct Out
{
    std::int64_t sample; // absolute sample index
    std::uint8_t status, d1, d2;

    bool isOn() const { return (status & 0xf0) == 0x90; }
    bool isOff() const { return (status & 0xf0) == 0x80; }
    bool operator==(const Out& o) const
    {
        return sample == o.sample && status == o.status && d1 == o.d1 && d2 == o.d2;
    }
};

constexpr double kRate = 48000.0;
constexpr double kBpm = 120.0;
constexpr std::int64_t kSamplesPerBeat = 24000; // 120 bpm @ 48 kHz

/** Runs the scheduler from `startSample` for `totalSamples`, block by block,
    with the host position derived exactly from the sample index. */
std::vector<Out> run(Scheduler& s, const RenderList& list, std::int64_t startSample,
                     std::int64_t totalSamples, int blockSize)
{
    std::vector<Out> out;
    for (std::int64_t pos = startSample; pos < startSample + totalSamples; pos += blockSize)
    {
        const auto n = static_cast<int>(std::min<std::int64_t>(blockSize, startSample + totalSamples - pos));
        TransportState t;
        t.playing = true;
        t.ppq = static_cast<double>(pos) / kSamplesPerBeat;
        t.bpm = kBpm;
        t.sampleRate = kRate;
        t.numSamples = n;

        s.process(&list, t, [&](int offset, std::uint8_t st, std::uint8_t a, std::uint8_t b) {
            REQUIRE(offset >= 0);
            REQUIRE(offset < n);
            out.push_back({ pos + offset, st, a, b });
        });
    }
    return out;
}

RenderList listFrom(const Pattern& p, std::uint64_t generation = 1)
{
    auto l = buildRenderList(p);
    l.generation = generation;
    return l;
}

} // namespace

TEST_CASE("Demo pattern plays 8 notes per bar at the right samples", "[scheduler]")
{
    const auto list = listFrom(makeDemoPattern());
    Scheduler s;
    const auto out = run(s, list, 0, kSamplesPerBeat * 4, 512);

    std::vector<std::int64_t> ons;
    int offs = 0;
    for (const auto& o : out)
    {
        if (o.isOn())
            ons.push_back(o.sample);
        else if (o.isOff())
            ++offs;
    }

    REQUIRE(ons.size() == 8);
    for (int i = 0; i < 8; ++i)
        CHECK(ons[static_cast<std::size_t>(i)] == i * kSamplesPerBeat / 2);

    // The last note ends inside the bar too.
    CHECK(offs == 8);
}

TEST_CASE("Output does not depend on the block size", "[scheduler]")
{
    const auto list = listFrom(makeDemoPattern());
    Scheduler ref;
    const auto expected = run(ref, list, 0, kSamplesPerBeat * 12, 256);

    const int blockSize = GENERATE(1, 63, 517, 4096, 8191);
    Scheduler s;
    const auto got = run(s, list, 0, kSamplesPerBeat * 12, blockSize);

    CHECK(got == expected);
}

TEST_CASE("A note ending at the loop end is released before the next cycle's note-on", "[scheduler]")
{
    Pattern p;
    p.setLength(kPPQ * 4);
    Note n; n.start = 0; n.length = kPPQ * 4; n.key = 60;
    p.add(n);
    const auto list = listFrom(p);

    Scheduler s;
    const auto out = run(s, list, 0, kSamplesPerBeat * 8 + 100, 333);

    // on @0, off @bar, on @bar, ...
    REQUIRE(out.size() >= 3);
    CHECK(out[0].isOn());
    CHECK(out[0].sample == 0);
    CHECK(out[1].isOff());
    CHECK(out[1].sample == kSamplesPerBeat * 4);
    CHECK(out[2].isOn());
    CHECK(out[2].sample == kSamplesPerBeat * 4);
}

TEST_CASE("Stopping releases sounding notes", "[scheduler]")
{
    Pattern p;
    Note n; n.start = 0; n.length = kPPQ * 2; n.key = 64;
    p.add(n);
    const auto list = listFrom(p);

    Scheduler s;
    run(s, list, 0, 4800, 480);
    REQUIRE(s.isNoteActive(0, 64));

    std::vector<Out> out;
    TransportState stopped;
    stopped.numSamples = 480;
    s.process(&list, stopped, [&](int o, std::uint8_t a, std::uint8_t b, std::uint8_t c) {
        out.push_back({ o, a, b, c });
    });

    REQUIRE(out.size() == 1);
    CHECK(out[0].isOff());
    CHECK(out[0].d1 == 64);
    CHECK(s.activeCount() == 0);

    out.clear();
    s.process(&list, stopped, [&](int o, std::uint8_t a, std::uint8_t b, std::uint8_t c) {
        out.push_back({ o, a, b, c });
    });
    CHECK(out.empty());
}

TEST_CASE("A transport jump releases sounding notes", "[scheduler]")
{
    Pattern p;
    p.setLength(kPPQ * 16);
    Note n; n.start = 0; n.length = kPPQ * 2; n.key = 64;
    p.add(n);
    const auto list = listFrom(p);

    Scheduler s;
    run(s, list, 0, 4800, 480);
    REQUIRE(s.isNoteActive(0, 64));

    // Jump to beat 8: far from the expected position.
    const auto out = run(s, list, kSamplesPerBeat * 8, 480, 480);
    REQUIRE_FALSE(out.empty());
    CHECK(out[0].isOff());
    CHECK(out[0].sample == kSamplesPerBeat * 8);
    CHECK(s.activeCount() == 0);
}

TEST_CASE("Small host position jitter neither repeats nor skips events", "[scheduler]")
{
    const auto list = listFrom(makeDemoPattern());
    Scheduler s;

    int ons = 0;
    const int block = 480; // 4 beats = exactly 200 blocks
    for (std::int64_t pos = 0; pos < kSamplesPerBeat * 4; pos += block)
    {
        TransportState t;
        t.playing = true;
        // +-0.3 tick of noise on every block start
        const double jitter = pos == 0 ? 0.0 : ((pos / block) % 2 == 0 ? 0.3 : -0.3) / kPPQ;
        t.ppq = static_cast<double>(pos) / kSamplesPerBeat + jitter;
        t.bpm = kBpm;
        t.sampleRate = kRate;
        t.numSamples = block;
        s.process(&list, t, [&](int, std::uint8_t st, std::uint8_t, std::uint8_t) {
            if ((st & 0xf0) == 0x90)
                ++ons;
        });
    }

    CHECK(ons == 8);
}

TEST_CASE("Replacing the list releases notes that no longer have a note-off", "[scheduler]")
{
    Pattern p;
    Note n; n.start = 0; n.length = kPPQ * 2; n.key = 64;
    p.add(n);
    const auto list1 = listFrom(p, 1);

    Scheduler s;
    run(s, list1, 0, 4800, 480);
    REQUIRE(s.isNoteActive(0, 64));

    Pattern empty;
    const auto list2 = listFrom(empty, 2);
    const auto out = run(s, list2, 4800, 480, 480);
    REQUIRE(out.size() == 1);
    CHECK(out[0].isOff());
    CHECK(out[0].d1 == 64);
}

TEST_CASE("Nothing is emitted while stopped", "[scheduler]")
{
    const auto list = listFrom(makeDemoPattern());
    Scheduler s;
    TransportState t; // playing = false
    t.numSamples = 512;
    int count = 0;
    s.process(&list, t, [&](int, std::uint8_t, std::uint8_t, std::uint8_t) { ++count; });
    s.process(nullptr, t, [&](int, std::uint8_t, std::uint8_t, std::uint8_t) { ++count; });
    CHECK(count == 0);
}

TEST_CASE("Tiny loops inside a big block are bounded and correct", "[scheduler]")
{
    Pattern p;
    p.setLength(Pattern::kMinLength); // a 16th
    Note n; n.start = 0; n.length = 60; n.key = 60;
    p.add(n);
    const auto list = listFrom(p);

    Scheduler s;
    // One beat = 4 cycles of a 16th.
    const auto out = run(s, list, 0, kSamplesPerBeat, static_cast<int>(kSamplesPerBeat));
    int ons = 0;
    for (const auto& o : out)
        ons += o.isOn() ? 1 : 0;
    CHECK(ons == 4);
}
