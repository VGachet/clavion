// SPDX-License-Identifier: GPL-3.0-or-later
#include "PluginProcessor.h"
#include "PluginEditor.h"

ClavionProcessor::ClavionProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
    std::lock_guard<std::mutex> lock(stateMutex_);
    state_.pattern = clv::makeDemoPattern(); // M0: routing test pattern
    publishLocked();
}

ClavionProcessor::~ClavionProcessor() = default;

void ClavionProcessor::prepareToPlay(double, int)
{
    scheduler_.reset();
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

void ClavionProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    midi.clear(); // M0: incoming MIDI is ignored (recording / thru come in M7)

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
        midi.addEvent(juce::MidiMessage(status, d1, d2), offset);
        if ((status & 0xf0) == 0x90)
            ++sent;
    });
    render_.endRead();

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
    const auto bytes = clv::encodeState(state_);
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

    std::lock_guard<std::mutex> lock(stateMutex_);
    state_ = std::move(*decoded);
    publishLocked();
}

clv::PluginState ClavionProcessor::copyState() const
{
    std::lock_guard<std::mutex> lock(stateMutex_);
    return state_;
}

void ClavionProcessor::setPattern(clv::Pattern pattern)
{
    std::lock_guard<std::mutex> lock(stateMutex_);
    state_.pattern = std::move(pattern);
    publishLocked();
}

void ClavionProcessor::setMidiChannel(int channel0to15)
{
    std::lock_guard<std::mutex> lock(stateMutex_);
    state_.midiChannel = static_cast<std::uint8_t>(juce::jlimit(0, 15, channel0to15));
    publishLocked();
}

void ClavionProcessor::publishLocked()
{
    auto list = std::make_unique<clv::RenderList>(
        clv::buildRenderList(state_.pattern, { state_.midiChannel }));
    list->generation = ++generation_;
    render_.publish(std::move(list));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ClavionProcessor();
}
