// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "clavion/edit/History.h"
#include "clavion/edit/Selection.h"
#include "clavion/io/StateCodec.h"
#include "clavion/render/RenderList.h"
#include "clavion/render/Scheduler.h"
#include "clavion/util/RcuBox.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <atomic>
#include <functional>
#include <mutex>
#include <optional>

/** Clavion processor: owns the document (pattern + settings + undo history)
    and plays it as MIDI, synced to Live's transport.

    Threads:
    - the message thread edits the document. Writes take stateMutex_ so that
      getStateInformation() can copy it from any thread;
    - the audio thread only reads an immutable RenderList (RCU) and a lock-free
      FIFO of audition notes: no lock, no allocation. */
class ClavionProcessor final : public juce::AudioProcessor, public juce::ChangeBroadcaster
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

    // ---- document API (message thread) -----------------------------------
    /** Read access, message thread only (the only writer). */
    const clv::PluginState& doc() const noexcept { return state_; }
    clv::PluginState copyState() const;

    clv::Selection& selection() noexcept { return selection_; }
    const clv::History& history() const noexcept { return history_; }

    /** One undoable edit. `fn` changes a copy of the pattern; returns true if
        anything changed. */
    bool edit(const std::string& name, const std::function<void(clv::Pattern&)>& fn);

    /** Gestures with live preview (drag, tool dialogs): the pattern is
        republished on every update, and one history entry is pushed on commit. */
    void beginGesture();
    bool inGesture() const noexcept { return gestureBase_.has_value(); }
    const clv::Pattern& gestureBase() const { return *gestureBase_; }
    void updateGesture(const std::function<void(clv::Pattern&)>& fnOnBase);
    void commitGesture(const std::string& name);
    void cancelGesture();

    bool undo();
    bool redo();

    /** Non-undoable settings (output mode, scale, snap, layout...). */
    void changeSettings(const std::function<void(clv::PluginState&)>& fn);

    /** Replaces the whole pattern as one undoable edit (MIDI import, demo). */
    void replacePattern(clv::Pattern pattern, const std::string& name);

    /** Audition / typing piano: sends a note through the MIDI output now. */
    void auditionNoteOn(int key, float velocity);
    void auditionNoteOff(int key);
    void auditionAllOff();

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

    /** Shared between every Clavion instance of the process (copy/paste). */
    static std::vector<clv::Note>& clipboard();

private:
    void publishLocked();
    void notify();
    std::uint8_t auditionChannel() const noexcept;

    mutable std::mutex stateMutex_;
    clv::PluginState state_;
    clv::Selection selection_;
    clv::History history_;
    std::optional<clv::Pattern> gestureBase_;
    std::uint64_t generation_ = 0;

    clv::RcuBox<clv::RenderList> render_;
    clv::Scheduler scheduler_; // audio thread only

    // Audition FIFO: message thread writes, audio thread reads.
    struct ShortMsg { std::uint8_t status, data1, data2; };
    static constexpr int kFifoSize = 512;
    juce::AbstractFifo fifo_ { kFifoSize };
    std::array<ShortMsg, kFifoSize> fifoData_ {};
    std::array<std::uint8_t, 128> auditionDown_ {}; // message thread bookkeeping
    void push(ShortMsg m);

    std::atomic<bool> sendMpeSetup_ { false };
    std::atomic<int> mpeBendRangeAudio_ { 48 };
    std::atomic<int> monoBendChannelAudio_ { -1 }; // MonoBend output channel, -1 otherwise
    bool wasPlayingAudio_ = false;                 // audio thread only
    juce::MidiBuffer scratch_; // audio thread, pre-sized in prepareToPlay

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ClavionProcessor)
};
