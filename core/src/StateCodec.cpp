// SPDX-License-Identifier: GPL-3.0-or-later
#include "clavion/io/StateCodec.h"

#include <cstring>
#include <type_traits>
#include <algorithm>
#include <limits>
#include <string>

namespace clv {

namespace {

constexpr char kMagic[4] = { 'C', 'L', 'V', 'N' };
constexpr std::uint32_t kMaxNotes = 1u << 20;

class Writer
{
public:
    explicit Writer(std::vector<std::uint8_t>& out) : out_(out) {}

    template <typename T>
    void put(T value)
    {
        static_assert(std::is_integral_v<T>);
        using U = std::make_unsigned_t<T>;
        auto u = static_cast<U>(value);
        for (std::size_t i = 0; i < sizeof(T); ++i)
            out_.push_back(static_cast<std::uint8_t>((u >> (8 * i)) & 0xff));
    }

    void putFloat(float f)
    {
        std::uint32_t bits;
        std::memcpy(&bits, &f, sizeof bits);
        put(bits);
    }

    void putBool(bool b) { put<std::uint8_t>(b ? 1 : 0); }
    void putBytes(const void* p, std::size_t n)
    {
        const auto* b = static_cast<const std::uint8_t*>(p);
        out_.insert(out_.end(), b, b + n);
    }

private:
    std::vector<std::uint8_t>& out_;
};

class Reader
{
public:
    Reader(const std::uint8_t* data, std::size_t size) : data_(data), size_(size) {}

    template <typename T>
    bool get(T& value)
    {
        static_assert(std::is_integral_v<T>);
        if (size_ - pos_ < sizeof(T))
            return false;

        using U = std::make_unsigned_t<T>;
        U u = 0;
        for (std::size_t i = 0; i < sizeof(T); ++i)
            u |= static_cast<U>(static_cast<U>(data_[pos_ + i]) << (8 * i));

        pos_ += sizeof(T);
        value = static_cast<T>(u);
        return true;
    }

    bool getFloat(float& f)
    {
        std::uint32_t bits = 0;
        if (! get(bits))
            return false;
        std::memcpy(&f, &bits, sizeof f);
        return true;
    }

    bool getBool(bool& b)
    {
        std::uint8_t v = 0;
        if (! get(v))
            return false;
        b = v != 0;
        return true;
    }

    bool getString(std::string& out, std::size_t n)
    {
        if (size_ - pos_ < n)
            return false;
        out.assign(reinterpret_cast<const char*>(data_ + pos_), n);
        pos_ += n;
        return true;
    }

    bool expectBytes(const void* p, std::size_t n)
    {
        if (size_ - pos_ < n || std::memcmp(data_ + pos_, p, n) != 0)
            return false;
        pos_ += n;
        return true;
    }

private:
    const std::uint8_t* data_;
    std::size_t size_;
    std::size_t pos_ = 0;
};

void writeNote(Writer& w, const Note& n)
{
    w.put(n.id);
    w.put(n.start);
    w.put(n.length);
    w.put(n.key);
    w.putFloat(n.velocity);
    w.putFloat(n.release);
    w.putFloat(n.pan);
    w.putFloat(n.modX);
    w.putFloat(n.modY);
    w.put(n.fineTune);
    w.put(n.color);
    w.put(n.repeats);
    w.put(n.group);
    w.putBool(n.slide);
    w.putBool(n.porta);
    w.putBool(n.muted);
}

bool readNote(Reader& r, Note& n)
{
    return r.get(n.id) && r.get(n.start) && r.get(n.length) && r.get(n.key)
        && r.getFloat(n.velocity) && r.getFloat(n.release) && r.getFloat(n.pan)
        && r.getFloat(n.modX) && r.getFloat(n.modY) && r.get(n.fineTune)
        && r.get(n.color) && r.get(n.repeats) && r.get(n.group)
        && r.getBool(n.slide) && r.getBool(n.porta) && r.getBool(n.muted);
}

} // namespace

std::vector<std::uint8_t> encodeState(const PluginState& state)
{
    std::vector<std::uint8_t> out;
    Writer w(out);
    w.putBytes(kMagic, sizeof kMagic);
    w.put(kStateVersion);
    w.put(state.midiChannel);
    w.put(state.pattern.length());
    w.put(static_cast<std::uint32_t>(state.pattern.size()));
    for (const auto& n : state.pattern.notes())
        writeNote(w, n);

    // ---- v2 ----
    w.put(static_cast<std::uint8_t>(state.outputMode));
    w.put(state.mpeBendRange);
    w.put(state.scale.root);
    w.put(state.scale.type);
    w.putBool(state.scale.snapNotes);
    w.putBool(state.scale.snapInput);
    w.put(state.scale.shading);
    w.put(state.tsNumerator);
    w.put(state.tsDenominator);
    w.put(static_cast<std::uint8_t>(state.globalSnap));
    w.put(static_cast<std::uint8_t>(state.keyboardLayout));
    w.put(static_cast<std::uint32_t>(state.markers.size()));
    for (const auto& m : state.markers)
    {
        w.put(m.time);
        w.put(static_cast<std::uint8_t>(m.type));
        const auto len = static_cast<std::uint16_t>(std::min<std::size_t>(m.name.size(), 0xffff));
        w.put(len);
        w.putBytes(m.name.data(), len);
    }
    return out;
}

std::optional<PluginState> decodeState(const std::uint8_t* data, std::size_t size)
{
    if (data == nullptr)
        return std::nullopt;

    Reader r(data, size);
    std::uint32_t version = 0;
    if (! r.expectBytes(kMagic, sizeof kMagic) || ! r.get(version))
        return std::nullopt;

    if (version == 0 || version > kStateVersion)
        return std::nullopt; // newer than this build: refuse rather than corrupt

    PluginState state;
    Tick length = 0;
    std::uint32_t count = 0;
    if (! r.get(state.midiChannel) || ! r.get(length) || ! r.get(count) || count > kMaxNotes)
        return std::nullopt;

    state.midiChannel = static_cast<std::uint8_t>(state.midiChannel & 15);
    state.pattern.setLength(length);

    for (std::uint32_t i = 0; i < count; ++i)
    {
        Note n;
        if (! readNote(r, n))
            return std::nullopt;
        state.pattern.add(n);
    }

    if (version < 2)
        return state; // v1: everything else keeps its default

    std::uint8_t mode = 0, snap = 0, layout = 0;
    std::uint32_t markerCount = 0;
    if (! r.get(mode) || ! r.get(state.mpeBendRange) || ! r.get(state.scale.root) || ! r.get(state.scale.type)
        || ! r.getBool(state.scale.snapNotes) || ! r.getBool(state.scale.snapInput) || ! r.get(state.scale.shading)
        || ! r.get(state.tsNumerator) || ! r.get(state.tsDenominator) || ! r.get(snap) || ! r.get(layout)
        || ! r.get(markerCount) || markerCount > 65536)
        return std::nullopt;

    state.outputMode = mode == 1 ? OutputMode::Mpe : (mode == 2 ? OutputMode::MonoBend : OutputMode::Plain);
    state.mpeBendRange = static_cast<std::uint8_t>(std::clamp<int>(state.mpeBendRange, 1, 96));
    state.scale.root = static_cast<std::uint8_t>(state.scale.root % 12);
    state.scale.type = static_cast<std::uint8_t>(std::min<int>(state.scale.type, static_cast<int>(scaleTypes().size()) - 1));
    state.scale.shading = static_cast<std::uint8_t>(std::min<int>(state.scale.shading, 2));
    state.tsNumerator = static_cast<std::uint8_t>(std::clamp<int>(state.tsNumerator, 1, 32));
    state.tsDenominator = static_cast<std::uint8_t>(std::clamp<int>(state.tsDenominator, 1, 32));
    state.globalSnap = snap <= static_cast<std::uint8_t>(SnapMode::Markers) ? static_cast<SnapMode>(snap) : SnapMode::Step1;
    state.keyboardLayout = layout <= static_cast<std::uint8_t>(KeyboardLayout::Qwertz)
                             ? static_cast<KeyboardLayout>(layout) : KeyboardLayout::Auto;

    for (std::uint32_t i = 0; i < markerCount; ++i)
    {
        Marker m;
        std::uint8_t type = 0;
        std::uint16_t len = 0;
        if (! r.get(m.time) || ! r.get(type) || ! r.get(len) || ! r.getString(m.name, len))
            return std::nullopt;
        m.type = static_cast<MarkerType>(std::min<int>(type, 3));
        state.markers.push_back(std::move(m));
    }

    return state;
}

} // namespace clv
