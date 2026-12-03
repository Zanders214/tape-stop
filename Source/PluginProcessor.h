#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "TapeStopEngine.h"
#include "TempoSync.h"
#include "Zanders/ZandersPresetManager.h"

/**
    TapeStopAudioProcessor

    Thin host wrapper around TapeStopEngine. Owns the parameter tree (APVTS) and
    feeds the engine each block; the real DSP lives in TapeStopEngine.h. Its
    presets (Zanders::PresetManager) are .tapestop files holding Stop Time,
    Start Time, Curve, Return, Sync and the Stop / Start note values; the STOP
    key is the performance and stays out of them.

    With Sync on, the Stop and Start times come from the note values (see
    TempoSync.h) at the host's tempo, read each block, instead of from the ms
    parameters. Each parameter keeps one meaning, so automation lanes and
    presets read the same either way, and switching Sync off brings back the
    ms times as they were.
*/
class TapeStopAudioProcessor : public juce::AudioProcessor
{
public:
    TapeStopAudioProcessor();
    ~TapeStopAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override
    {
        // Nothing to free: the engine's buffers are reused until the next prepareToPlay.
    }
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    using juce::AudioProcessor::processBlock;   // keep the double-precision overload visible
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; } // NOSONAR: JUCE's signature returns const String

    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override
    {
        // Single program: there is nothing to switch to.
    }
    const juce::String getProgramName (int) override { return {}; } // NOSONAR: JUCE's signature returns const String
    void changeProgramName (int, const juce::String&) override
    {
        // Single, unnamed program: renaming is not supported.
    }

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override; // NOSONAR: JUCE's signature takes const void*

    /** The parameter tree, for the editor's attachments. */
    juce::AudioProcessorValueTreeState& getApvts() noexcept { return apvts; }

    /** The presets: the factory ones, the user's, and the one in use. */
    Zanders::PresetManager& getPresets() noexcept { return presets; }

    /** What Tape Stop's presets are: the file type, what they leave out, the factory set. */
    static Zanders::PresetManager::Config presetConfig();

    // Live engine state for the editor (read-only, thread-safe). Not parameters:
    // these are derived DSP state, polled by the editor's animation timer.
    float getSpeed() const noexcept { return engine.getSpeed(); }
    float getPhase() const noexcept { return engine.getPhase(); }

    // The Stop and Start times the engine was last given, in ms: the ms
    // parameters, or with Sync on the note values at the host's tempo.
    float getStopTimeMs()  const noexcept { return stopTimeMsInUse.load (std::memory_order_relaxed); }
    float getStartTimeMs() const noexcept { return startTimeMsInUse.load (std::memory_order_relaxed); }

    /** The tempo and time signature a play head reports, with TempoSync's
        fallbacks (120 bpm, 4/4) for whatever it doesn't, or if there's none. */
    static TempoSync::Tempo tempoFrom (juce::AudioPlayHead* host);

    // The longest spin-down and spin-up, in seconds (the Stop Time and Start
    // Time ranges). Together they bound the ring-buffer size. A synced time
    // longer than this (two bars below 96 bpm in 4/4) is held to it.
    static constexpr double maxStopTimeSeconds  = 5.0;
    static constexpr double maxStartTimeSeconds = 5.0;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    juce::AudioProcessorValueTreeState apvts;
    Zanders::PresetManager presets { apvts, presetConfig() };

    TapeStopEngine engine;

    std::atomic<float>* stopParam       = nullptr;
    std::atomic<float>* stopTimeParam   = nullptr;
    std::atomic<float>* startTimeParam  = nullptr;
    std::atomic<float>* curveParam      = nullptr;
    std::atomic<float>* returnModeParam = nullptr;
    std::atomic<float>* syncParam       = nullptr;
    std::atomic<float>* stopNoteParam   = nullptr;
    std::atomic<float>* startNoteParam  = nullptr;

    std::atomic<float> stopTimeMsInUse  { 500.0f };
    std::atomic<float> startTimeMsInUse { 300.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TapeStopAudioProcessor)
};
