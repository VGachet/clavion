// SPDX-License-Identifier: GPL-3.0-or-later
#include "PluginProcessor.h"
#include "PluginEditor.h"

ClavionProcessor::ClavionProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
    std::lock_guard<std::mutex> lock(stateMutex_);
    publishLocked();
}

ClavionProcessor::~ClavionProcessor() = default;

std::vector<clv::Note>& ClavionProcessor::clipboard()
{
    static std::vector<clv::Note> notes;
    return notes;
}

void ClavionProcessor::prepareToPlay(double, int)
{
    scheduler_.reset();
    scratch_.ensureSize(4096);
    if (state_.outputMode == clv::OutputMode::Mpe)
        sendMpeSetup_.store(true);
}

void ClavionProcessor::releaseResources()
{
    // No block is in flight here: safe to free every retired render list.
    render_.reclaimAll();
}

bool ClavionProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

namespace {

juce::MidiMessage shortMessage(std::uint8_t status, std::uint8_t d1, std::uint8_t d2)
{
    const auto kind = status & 0xf0;
    if (kind == 0xc0 || kind == 0xd0)
        return juce::MidiMessage(status, d1); // program change, channel pressure: 2 bytes
    return juce::MidiMessage(status, d1, d2);
}

/** MPE lower zone, 15 member channels, member bend range (MPE spec, RPN 6 + RPN 0). */
void addMpeSetup(juce::MidiBuffer& midi, int bendRange)
{
    const auto cc = [&](int ch, int num, int val) {
        midi.addEvent(juce::MidiMessage::controllerEvent(ch, num, val), 0);
    };
    // MPE Configuration Message on the master channel (1).
    cc(1, 101, 0);
    cc(1, 100, 6);
    cc(1, 6, 15);
    cc(1, 101, 127);
    cc(1, 100, 127);
    for (int ch = 2; ch <= 16; ++ch)
    {
        cc(ch, 101, 0);
        cc(ch, 100, 0);
        cc(ch, 6, juce::jlimit(1, 96, bendRange));
        cc(ch, 38, 0);
        cc(ch, 101, 127);
        cc(ch, 100, 127);
    }
}

} // namespace

void ClavionProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    // Incoming MIDI is passed through (play a keyboard into Clavion and hear
    // it on the track that listens to Clavion). Recording comes later.
    auto& out = scratch_;
    out.clear();
    for (const auto m : midi)
        out.addEvent(m.getMessage(), m.samplePosition);

    if (sendMpeSetup_.exchange(false))
        addMpeSetup(out, mpeBendRangeAudio_.load(std::memory_order_relaxed));

    // Audition notes queued by the editor.
    fifo_.read(fifo_.getNumReady()).forEach([&](int i) {
        const auto& m = fifoData_[static_cast<std::size_t>(i)];
        out.addEvent(shortMessage(m.status, m.data1, m.data2), 0);
    });

    clv::TransportState t;
    t.numSamples = buffer.getNumSamples();
    t.sampleRate = getSampleRate();

    if (auto* playHead = getPlayHead())
    {
        if (const auto pos = playHead->getPosition())
        {
            const auto ppq = pos->getPpqPosition();
            t.playing = pos->getIsPlaying() && ppq.hasValue();
            t.ppq = ppq.orFallback(0.0);
            t.bpm = pos->getBpm().orFallback(120.0);
        }
    }

    std::uint32_t sent = 0;
    const auto* list = render_.beginRead();
    scheduler_.process(list, t, [&](int offset, std::uint8_t status, std::uint8_t d1, std::uint8_t d2) {
        out.addEvent(shortMessage(status, d1, d2), offset);
        if ((status & 0xf0) == 0x90)
            ++sent;
    });
    render_.endRead();

    // MonoBend: a stop can leave the channel bent mid-glide; recentre it so
    // MIDI thru and the next notes are in tune.
    if (wasPlayingAudio_ && ! t.playing)
        if (const int ch = monoBendChannelAudio_.load(std::memory_order_relaxed); ch >= 0)
            out.addEvent(juce::MidiMessage::pitchWheel(ch + 1, 8192), 0);
    wasPlayingAudio_ = t.playing;

    midi.swapWith(out);

    stats.playing.store(t.playing, std::memory_order_relaxed);
    stats.ppq.store(t.ppq, std::memory_order_relaxed);
    stats.bpm.store(t.bpm, std::memory_order_relaxed);
    stats.notesSent.fetch_add(sent, std::memory_order_relaxed);
    stats.blocks.fetch_add(1, std::memory_order_relaxed);
}

juce::AudioProcessorEditor* ClavionProcessor::createEditor()
{
    return new ClavionEditor(*this);
}

void ClavionProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    std::lock_guard<std::mutex> lock(stateMutex_);
    // A gesture in progress is saved as its base (never a half-done drag).
    auto s = state_;
    if (gestureBase_)
        s.pattern = *gestureBase_;
    const auto bytes = clv::encodeState(s);
    destData.replaceAll(bytes.data(), bytes.size());
}

void ClavionProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (data == nullptr || sizeInBytes <= 0)
        return;

    auto decoded = clv::decodeState(static_cast<const std::uint8_t*>(data),
                                   static_cast<std::size_t>(sizeInBytes));
    if (! decoded)
    {
        jassertfalse; // unreadable or newer state: keep the current one
        return;
    }

    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        state_ = std::move(*decoded);
        gestureBase_.reset();
        history_.clear();
        selection_.clear();
        publishLocked();
    }
    if (state_.outputMode == clv::OutputMode::Mpe)
        sendMpeSetup_.store(true);
    notify();
}

clv::PluginState ClavionProcessor::copyState() const
{
    std::lock_guard<std::mutex> lock(stateMutex_);
    return state_;
}

// ---------------------------------------------------------------------------
// Document
// ---------------------------------------------------------------------------
void ClavionProcessor::notify()
{
    if (juce::MessageManager::existsAndIsCurrentThread())
        sendSynchronousChangeMessage();
    else
        sendChangeMessage();
}

bool ClavionProcessor::edit(const std::string& name, const std::function<void(clv::Pattern&)>& fn)
{
    jassert(! gestureBase_);
    auto after = state_.pattern;
    fn(after);
    auto e = clv::diffPatterns(state_.pattern, after, name);
    if (e.empty())
        return false;

    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        history_.push(std::move(e));
        state_.pattern = std::move(after);
        selection_.prune(state_.pattern);
        publishLocked();
    }
    notify();
    return true;
}

void ClavionProcessor::beginGesture()
{
    std::lock_guard<std::mutex> lock(stateMutex_);
    gestureBase_ = state_.pattern;
}

void ClavionProcessor::updateGesture(const std::function<void(clv::Pattern&)>& fnOnBase)
{
    if (! gestureBase_)
        return;
    auto p = *gestureBase_;
    fnOnBase(p);
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        state_.pattern = std::move(p);
        publishLocked();
    }
    notify();
}

void ClavionProcessor::commitGesture(const std::string& name)
{
    if (! gestureBase_)
        return;
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        history_.push(clv::diffPatterns(*gestureBase_, state_.pattern, name));
        gestureBase_.reset();
        selection_.prune(state_.pattern);
    }
    notify();
}

void ClavionProcessor::cancelGesture()
{
    if (! gestureBase_)
        return;
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        state_.pattern = std::move(*gestureBase_);
        gestureBase_.reset();
        selection_.prune(state_.pattern);
        publishLocked();
    }
    notify();
}

bool ClavionProcessor::undo()
{
    if (gestureBase_ || ! history_.canUndo())
        return false;
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        history_.undo(state_.pattern);
        selection_.prune(state_.pattern);
        publishLocked();
    }
    notify();
    return true;
}

bool ClavionProcessor::redo()
{
    if (gestureBase_ || ! history_.canRedo())
        return false;
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        history_.redo(state_.pattern);
        selection_.prune(state_.pattern);
        publishLocked();
    }
    notify();
    return true;
}

void ClavionProcessor::changeSettings(const std::function<void(clv::PluginState&)>& fn)
{
    bool mpeNow = false;
    int recentre = -1;
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        const auto before = state_.outputMode;
        const auto bendBefore = state_.mpeBendRange;
        const auto channelBefore = state_.midiChannel;
        fn(state_);
        state_.midiChannel = static_cast<std::uint8_t>(state_.midiChannel & 15);
        mpeNow = state_.outputMode == clv::OutputMode::Mpe
              && (before != clv::OutputMode::Mpe || bendBefore != state_.mpeBendRange);
        if (before == clv::OutputMode::MonoBend
            && (state_.outputMode != clv::OutputMode::MonoBend || channelBefore != state_.midiChannel))
            recentre = channelBefore;
        publishLocked();
    }
    if (mpeNow)
        sendMpeSetup_.store(true);
    if (recentre >= 0) // leave the old channel in tune
        push({ static_cast<std::uint8_t>(0xE0 | recentre), 0, 64 });
    notify();
}

void ClavionProcessor::replacePattern(clv::Pattern pattern, const std::string& name)
{
    edit(name, [&](clv::Pattern& p) {
        // Keep ids diffable: clear then add, the history stores the change.
        p.clear();
        p.setLength(pattern.length());
        for (auto n : pattern.notes())
        {
            n.id = clv::kInvalidNoteId;
            p.add(n);
        }
    });
}

void ClavionProcessor::publishLocked()
{
    clv::RenderOptions o;
    o.mode = state_.outputMode;
    o.midiChannel = state_.midiChannel;
    o.mpeBendRange = state_.mpeBendRange;
    auto list = std::make_unique<clv::RenderList>(clv::buildRenderList(state_.pattern, o));
    list->generation = ++generation_;
    mpeBendRangeAudio_.store(state_.mpeBendRange, std::memory_order_relaxed);
    monoBendChannelAudio_.store(state_.outputMode == clv::OutputMode::MonoBend ? state_.midiChannel : -1,
                                std::memory_order_relaxed);
    render_.publish(std::move(list));
}

// ---------------------------------------------------------------------------
// Audition
// ---------------------------------------------------------------------------
std::uint8_t ClavionProcessor::auditionChannel() const noexcept
{
    // MPE: audition on the last member channel, away from the allocator's start.
    return state_.outputMode == clv::OutputMode::Mpe ? std::uint8_t { 15 } : state_.midiChannel;
}

void ClavionProcessor::push(ShortMsg m)
{
    const auto scope = fifo_.write(1);
    if (scope.blockSize1 > 0)
        fifoData_[static_cast<std::size_t>(scope.startIndex1)] = m;
}

void ClavionProcessor::auditionNoteOn(int key, float velocity)
{
    if (key < 0 || key > 127)
        return;
    const auto ch = auditionChannel();
    if (auditionDown_[static_cast<std::size_t>(key)] != 0)
        auditionNoteOff(key);
    if (state_.outputMode != clv::OutputMode::Plain) // pattern glides may have left the channel bent
        push({ static_cast<std::uint8_t>(0xE0 | ch), 0, 64 });
    push({ static_cast<std::uint8_t>(0x90 | ch), static_cast<std::uint8_t>(key), clv::velocityToMidi(velocity) });
    auditionDown_[static_cast<std::size_t>(key)] = static_cast<std::uint8_t>(ch + 1);
}

void ClavionProcessor::auditionNoteOff(int key)
{
    if (key < 0 || key > 127 || auditionDown_[static_cast<std::size_t>(key)] == 0)
        return;
    const auto ch = static_cast<std::uint8_t>(auditionDown_[static_cast<std::size_t>(key)] - 1);
    push({ static_cast<std::uint8_t>(0x80 | ch), static_cast<std::uint8_t>(key), 64 });
    auditionDown_[static_cast<std::size_t>(key)] = 0;
}

void ClavionProcessor::auditionAllOff()
{
    for (int k = 0; k < 128; ++k)
        auditionNoteOff(k);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ClavionProcessor();
}
