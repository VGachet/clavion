// SPDX-License-Identifier: GPL-3.0-or-later
#include "clavion/model/Scale.h"

#include <cstdlib>

namespace clv {

namespace {

constexpr std::uint16_t maskOf(std::initializer_list<int> degrees)
{
    std::uint16_t m = 0;
    for (int d : degrees)
        m = static_cast<std::uint16_t>(m | (1u << d));
    return m;
}

} // namespace

const std::vector<ScaleType>& scaleTypes()
{
    static const std::vector<ScaleType> types {
        { "Chromatic",        maskOf({ 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 }) },
        { "Major",            maskOf({ 0, 2, 4, 5, 7, 9, 11 }) },
        { "Minor",            maskOf({ 0, 2, 3, 5, 7, 8, 10 }) },
        { "Harmonic minor",   maskOf({ 0, 2, 3, 5, 7, 8, 11 }) },
        { "Melodic minor",    maskOf({ 0, 2, 3, 5, 7, 9, 11 }) },
        { "Dorian",           maskOf({ 0, 2, 3, 5, 7, 9, 10 }) },
        { "Phrygian",         maskOf({ 0, 1, 3, 5, 7, 8, 10 }) },
        { "Lydian",           maskOf({ 0, 2, 4, 6, 7, 9, 11 }) },
        { "Mixolydian",       maskOf({ 0, 2, 4, 5, 7, 9, 10 }) },
        { "Locrian",          maskOf({ 0, 1, 3, 5, 6, 8, 10 }) },
        { "Major pentatonic", maskOf({ 0, 2, 4, 7, 9 }) },
        { "Minor pentatonic", maskOf({ 0, 3, 5, 7, 10 }) },
        { "Blues",            maskOf({ 0, 3, 5, 6, 7, 10 }) },
        { "Whole tone",       maskOf({ 0, 2, 4, 6, 8, 10 }) },
        { "Phrygian dominant", maskOf({ 0, 1, 4, 5, 7, 8, 10 }) },
        { "Hungarian minor",  maskOf({ 0, 2, 3, 6, 7, 8, 11 }) },
    };
    return types;
}

bool inScale(int key, int root, int type) noexcept
{
    const auto& types = scaleTypes();
    if (type < 0 || type >= static_cast<int>(types.size()))
        return true;
    const int pc = ((key - root) % 12 + 12) % 12;
    return (types[static_cast<std::size_t>(type)].mask >> pc) & 1u;
}

int snapToScale(int key, int root, int type) noexcept
{
    if (inScale(key, root, type))
        return key;
    for (int d = 1; d <= 6; ++d)
    {
        if (inScale(key + d, root, type))
            return key + d;
        if (inScale(key - d, root, type))
            return key - d;
    }
    return key;
}

const char* pitchClassName(int pc) noexcept
{
    static constexpr const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    return names[((pc % 12) + 12) % 12];
}

std::string keyName(int key)
{
    return std::string(pitchClassName(key)) + std::to_string(key / 12);
}

DetectedScale detectScale(const Pattern& p)
{
    std::array<double, 12> weight {};
    double total = 0.0;
    for (const auto& n : p.notes())
    {
        const double w = static_cast<double>(n.length);
        weight[static_cast<std::size_t>(n.key % 12)] += w;
        total += w;
    }

    DetectedScale best;
    if (total <= 0.0)
        return best;

    // Major and minor only (most musical); ties prefer major, then lower root.
    for (int type : { 1, 2 })
        for (int root = 0; root < 12; ++root)
        {
            double inside = 0.0;
            for (int pc = 0; pc < 12; ++pc)
                if (inScale(pc, root, type))
                    inside += weight[static_cast<std::size_t>(pc)];
            // tonic weight breaks ties between relative keys
            const double score = inside / total + 0.001 * weight[static_cast<std::size_t>(root)] / total;
            if (score > best.score)
                best = { root, type, score };
        }
    return best;
}

} // namespace clv
