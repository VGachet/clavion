// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "clavion/io/StateCodec.h"
#include "clavion/render/RenderList.h"
#include "clavion/render/Scheduler.h"
#include "clavion/util/RcuBox.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>
#include <mutex>

/** M0 processor: plays the pattern as MIDI, synced to Live's transport.

    Threads:
    - message thread edits `state_` (guarded by stateMutex_) and publishes an
      immutable RenderList through `render_`;
    - audio thread only reads the RenderList (no lock, no allocation). */
class ClavionProcessor final : public juce::AudioProcessor
{
public:
    ClavionProcessor();
    ~ClavionProcessor() override;

    // juce::AudioProcessor
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // ---- message-thread API ----------------------------------------------
    clv::PluginState copyState() const;
    void setPattern(clv::Pattern pattern);
    void setMidiChannel(int channel0to15);

    /** Live values for the editor (written by the audio thread). */
    struct Stats
    {
        std::atomic<bool>          playing { false };
        std::atomic<double>        ppq { 0.0 };
        std::atomic<double>        bpm { 0.0 };
        std::atomic<std::uint32_t> notesSent { 0 };
        std::atomic<std::uint32_t> blocks { 0 };
    };
    Stats stats;

private:
    void publishLocked();

    mutable std::mutex stateMutex_;
    clv::PluginState state_;
    std::uint64_t generation_ = 0;

    clv::RcuBox<clv::RenderList> render_;
    clv::Scheduler scheduler_; // audio thread only

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ClavionProcessor)
};
