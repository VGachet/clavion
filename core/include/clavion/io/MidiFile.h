// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "clavion/model/Pattern.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace clv {

struct MidiExportOptions
{
    double bpm = 120.0;
    int ppq = 960;
    int tsNumerator = 4;
    int tsDenominator = 4;
    bool colorAsChannel = true;  // FL: note colour = MIDI channel
    bool includeMuted = false;
};

/** Standard MIDI File, type 0. Velocity/release are written; other per-note
    properties cannot be represented in plain MIDI (documented limitation). */
std::vector<std::uint8_t> writeMidiFile(const Pattern& p, const MidiExportOptions& options = {});

struct MidiImportResult
{
    Pattern pattern;
    double bpm = 0.0; // 0 if the file has no tempo
    int tsNumerator = 4;
    int tsDenominator = 4;
};

/** Reads SMF type 0/1 (PPQ division). All tracks are merged; channel -> colour.
    Returns nullopt (and an error message) on malformed input. */
std::optional<MidiImportResult> readMidiFile(const std::uint8_t* data, std::size_t size, std::string* error = nullptr);

} // namespace clv
