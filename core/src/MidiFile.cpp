// SPDX-License-Identifier: GPL-3.0-or-later
#include "clavion/io/MidiFile.h"

#include <algorithm>
#include <cmath>
#include <deque>
#include <map>
#include <tuple>

namespace clv {

namespace {

void put32(std::vector<std::uint8_t>& o, std::uint32_t v)
{
    for (int s = 24; s >= 0; s -= 8)
        o.push_back(static_cast<std::uint8_t>((v >> s) & 0xff));
}

void put16(std::vector<std::uint8_t>& o, std::uint16_t v)
{
    o.push_back(static_cast<std::uint8_t>(v >> 8));
    o.push_back(static_cast<std::uint8_t>(v & 0xff));
}

void putVarLen(std::vector<std::uint8_t>& o, std::uint32_t v)
{
    std::uint8_t buf[5];
    int n = 0;
    buf[n++] = static_cast<std::uint8_t>(v & 0x7f);
    while ((v >>= 7) != 0)
        buf[n++] = static_cast<std::uint8_t>(0x80 | (v & 0x7f));
    while (n > 0)
        o.push_back(buf[--n]);
}

struct Ev
{
    std::int64_t tick;
    int order; // 0 meta, 1 off, 2 on
    std::uint8_t b0, b1, b2;
};

} // namespace

std::vector<std::uint8_t> writeMidiFile(const Pattern& p, const MidiExportOptions& o)
{
    const int ppq = std::clamp(o.ppq, 24, 32767);
    const auto toFile = [&](Tick t) { return static_cast<std::int64_t>(std::llround(static_cast<double>(t) * ppq / kPPQ)); };

    std::vector<Ev> evs;
    for (const auto& n : p.notes())
    {
        if ((n.muted && ! o.includeMuted) || n.key > kMaxMidiKey || n.slide)
            continue;
        const int ch = o.colorAsChannel ? (n.color & 15) : 0;
        const auto vel = static_cast<std::uint8_t>(std::clamp(static_cast<int>(std::lround(n.velocity * 127.0f)), 1, 127));
        const auto rel = static_cast<std::uint8_t>(std::clamp(static_cast<int>(std::lround(n.release * 127.0f)), 0, 127));
        const auto on = toFile(n.start);
        const auto off = std::max(on + 1, toFile(n.end()));
        evs.push_back({ on, 2, static_cast<std::uint8_t>(0x90 | ch), n.key, vel });
        evs.push_back({ off, 1, static_cast<std::uint8_t>(0x80 | ch), n.key, rel });
    }
    std::stable_sort(evs.begin(), evs.end(), [](const Ev& a, const Ev& b) { return std::tie(a.tick, a.order) < std::tie(b.tick, b.order); });

    std::vector<std::uint8_t> track;
    // tempo
    const auto usPerQuarter = static_cast<std::uint32_t>(std::lround(60000000.0 / std::clamp(o.bpm, 10.0, 999.0)));
    putVarLen(track, 0);
    track.insert(track.end(), { 0xFF, 0x51, 0x03 });
    track.push_back(static_cast<std::uint8_t>(usPerQuarter >> 16));
    track.push_back(static_cast<std::uint8_t>(usPerQuarter >> 8));
    track.push_back(static_cast<std::uint8_t>(usPerQuarter));
    // time signature
    int dd = 0;
    for (int d = std::max(1, o.tsDenominator); d > 1; d >>= 1)
        ++dd;
    putVarLen(track, 0);
    track.insert(track.end(), { 0xFF, 0x58, 0x04, static_cast<std::uint8_t>(o.tsNumerator), static_cast<std::uint8_t>(dd), 24, 8 });

    std::int64_t last = 0;
    for (const auto& e : evs)
    {
        putVarLen(track, static_cast<std::uint32_t>(e.tick - last));
        last = e.tick;
        track.insert(track.end(), { e.b0, e.b1, e.b2 });
    }
    putVarLen(track, 0);
    track.insert(track.end(), { 0xFF, 0x2F, 0x00 });

    std::vector<std::uint8_t> out { 'M', 'T', 'h', 'd' };
    put32(out, 6);
    put16(out, 0);
    put16(out, 1);
    put16(out, static_cast<std::uint16_t>(ppq));
    out.insert(out.end(), { 'M', 'T', 'r', 'k' });
    put32(out, static_cast<std::uint32_t>(track.size()));
    out.insert(out.end(), track.begin(), track.end());
    return out;
}

namespace {

class Cursor
{
public:
    Cursor(const std::uint8_t* d, std::size_t n) : d_(d), n_(n) {}
    bool has(std::size_t k) const { return n_ - p_ >= k; }
    std::size_t pos() const { return p_; }
    bool u8(std::uint8_t& v) { if (! has(1)) return false; v = d_[p_++]; return true; }
    bool peek(std::uint8_t& v) const { if (! has(1)) return false; v = d_[p_]; return true; }
    bool u16(std::uint16_t& v) { if (! has(2)) return false; v = static_cast<std::uint16_t>((d_[p_] << 8) | d_[p_ + 1]); p_ += 2; return true; }
    bool u32(std::uint32_t& v)
    {
        if (! has(4)) return false;
        v = (std::uint32_t(d_[p_]) << 24) | (std::uint32_t(d_[p_ + 1]) << 16) | (std::uint32_t(d_[p_ + 2]) << 8) | d_[p_ + 3];
        p_ += 4;
        return true;
    }
    bool varLen(std::uint32_t& v)
    {
        v = 0;
        for (int i = 0; i < 4; ++i)
        {
            std::uint8_t b;
            if (! u8(b)) return false;
            v = (v << 7) | (b & 0x7f);
            if ((b & 0x80) == 0) return true;
        }
        return false;
    }
    bool skip(std::size_t k) { if (! has(k)) return false; p_ += k; return true; }
    bool tag(const char* t)
    {
        if (! has(4) || d_[p_] != t[0] || d_[p_ + 1] != t[1] || d_[p_ + 2] != t[2] || d_[p_ + 3] != t[3])
            return false;
        p_ += 4;
        return true;
    }
    const std::uint8_t* here() const { return d_ + p_; }

private:
    const std::uint8_t* d_;
    std::size_t n_;
    std::size_t p_ = 0;
};

bool fail(std::string* error, const char* msg)
{
    if (error != nullptr)
        *error = msg;
    return false;
}

} // namespace

std::optional<MidiImportResult> readMidiFile(const std::uint8_t* data, std::size_t size, std::string* error)
{
    if (data == nullptr)
        return fail(error, "no data"), std::nullopt;

    Cursor c(data, size);
    std::uint32_t headerLen = 0;
    std::uint16_t format = 0, tracks = 0, division = 0;
    if (! c.tag("MThd") || ! c.u32(headerLen) || headerLen < 6 || ! c.u16(format) || ! c.u16(tracks) || ! c.u16(division))
        return fail(error, "not a MIDI file"), std::nullopt;
    if ((division & 0x8000) != 0 || division == 0)
        return fail(error, "SMPTE time division is not supported"), std::nullopt;
    if (! c.skip(headerLen - 6) || format > 2)
        return fail(error, "unsupported MIDI format"), std::nullopt;

    MidiImportResult result;
    struct Open { std::int64_t tick; std::uint8_t vel; };
    std::map<std::pair<int, int>, std::deque<Open>> open;
    struct Raw { std::int64_t start, end; int ch, key; std::uint8_t vel, rel; };
    std::vector<Raw> raws;

    for (int t = 0; t < tracks; ++t)
    {
        std::uint32_t len = 0;
        if (! c.tag("MTrk") || ! c.u32(len) || ! c.has(len))
            return fail(error, "truncated track"), std::nullopt;
        Cursor tc(c.here(), len);
        c.skip(len);

        std::int64_t tick = 0;
        std::uint8_t running = 0;
        while (tc.has(1))
        {
            std::uint32_t delta = 0;
            if (! tc.varLen(delta))
                return fail(error, "bad delta time"), std::nullopt;
            tick += delta;

            std::uint8_t status = 0;
            if (! tc.peek(status))
                break;
            if (status & 0x80)
                tc.u8(status);
            else if (running != 0)
                status = running;
            else
                return fail(error, "running status without status"), std::nullopt;

            if (status == 0xFF)
            {
                std::uint8_t type = 0;
                std::uint32_t mlen = 0;
                if (! tc.u8(type) || ! tc.varLen(mlen) || ! tc.has(mlen))
                    return fail(error, "bad meta event"), std::nullopt;
                const auto* m = tc.here();
                if (type == 0x51 && mlen == 3 && result.bpm == 0.0)
                {
                    const auto us = (std::uint32_t(m[0]) << 16) | (std::uint32_t(m[1]) << 8) | m[2];
                    if (us > 0)
                        result.bpm = 60000000.0 / us;
                }
                else if (type == 0x58 && mlen >= 2)
                {
                    result.tsNumerator = std::max(1, int(m[0]));
                    result.tsDenominator = 1 << std::min(5, int(m[1]));
                }
                tc.skip(mlen);
                if (type == 0x2F)
                    break;
                continue;
            }
            if (status == 0xF0 || status == 0xF7)
            {
                std::uint32_t slen = 0;
                if (! tc.varLen(slen) || ! tc.skip(slen))
                    return fail(error, "bad sysex"), std::nullopt;
                continue;
            }

            running = status;
            const int kind = status & 0xF0;
            const int ch = status & 0x0F;
            const int dataBytes = (kind == 0xC0 || kind == 0xD0) ? 1 : 2;
            std::uint8_t d1 = 0, d2 = 0;
            if (! tc.u8(d1) || (dataBytes == 2 && ! tc.u8(d2)))
                return fail(error, "truncated event"), std::nullopt;

            if (kind == 0x90 && d2 > 0)
                open[{ ch, d1 }].push_back({ tick, d2 });
            else if (kind == 0x80 || (kind == 0x90 && d2 == 0))
            {
                auto& q = open[{ ch, d1 }];
                if (! q.empty())
                {
                    const auto o = q.front();
                    q.pop_front();
                    raws.push_back({ o.tick, tick, ch, d1, o.vel, kind == 0x80 ? d2 : std::uint8_t { 64 } });
                }
            }
        }
    }

    Tick lastEnd = 0;
    for (const auto& r : raws)
    {
        Note n;
        n.start = static_cast<Tick>(std::llround(static_cast<double>(r.start) * kPPQ / division));
        n.length = std::max<Tick>(1, static_cast<Tick>(std::llround(static_cast<double>(r.end - r.start) * kPPQ / division)));
        n.key = static_cast<std::uint8_t>(r.key);
        n.velocity = r.vel / 127.0f;
        n.release = r.rel / 127.0f;
        n.color = static_cast<std::uint8_t>(r.ch);
        result.pattern.add(n);
        lastEnd = std::max(lastEnd, n.end());
    }

    const Tick bar = kPPQ * 4 * result.tsNumerator / std::max(1, result.tsDenominator);
    result.pattern.setLength(std::max(bar, ((lastEnd + bar - 1) / bar) * bar));
    return result;
}

} // namespace clv
