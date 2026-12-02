#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace ParamID
{
    static constexpr const char* stop       = "stop";
    static constexpr const char* stopTime   = "stopTime";
    static constexpr const char* startTime  = "startTime";
    static constexpr const char* curve      = "curve";
    static constexpr const char* returnMode = "returnMode";
}

TapeStopAudioProcessor::TapeStopAudioProcessor()
    : juce::AudioProcessor (BusesProperties()
          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    stopParam       = apvts.getRawParameterValue (ParamID::stop);
    stopTimeParam   = apvts.getRawParameterValue (ParamID::stopTime);
    startTimeParam  = apvts.getRawParameterValue (ParamID::startTime);
    curveParam      = apvts.getRawParameterValue (ParamID::curve);
    returnModeParam = apvts.getRawParameterValue (ParamID::returnMode);
}

juce::AudioProcessorValueTreeState::ParameterLayout
TapeStopAudioProcessor::createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<AudioParameterBool> (
        ParameterID { ParamID::stop, 1 }, "Stop", false));

    // Time ranges skewed toward the low end where the musically useful values live.
    auto timeRange = NormalisableRange<float> (1.0f, 5000.0f, 1.0f, 0.3f);

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamID::stopTime, 1 }, "Stop Time", timeRange, 500.0f,
        AudioParameterFloatAttributes().withLabel ("ms")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamID::startTime, 1 }, "Start Time", timeRange, 300.0f,
        AudioParameterFloatAttributes().withLabel ("ms")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamID::curve, 1 }, "Curve",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f));

    // How the tape rejoins the live signal when Stop is released.
    // Index 0 = Spin Up (turntable catch-up), 1 = Snap (instant rejoin, default).
    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { ParamID::returnMode, 1 }, "Return",
        StringArray { "Spin Up", "Snap" }, 1));

    return layout;
}

void TapeStopAudioProcessor::prepareToPlay (double sampleRate, int /*samplesPerBlock*/)
{
    engine.prepare (sampleRate, getTotalNumOutputChannels(), maxStopTimeSeconds);

    // Latency is time-varying and only non-zero while the effect is active, so
    // we report none and keep the at-rest state phase-transparent.
    setLatencySamples (0);
}

bool TapeStopAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& mainOut = layouts.getMainOutputChannelSet();

    if (mainOut != juce::AudioChannelSet::mono()
        && mainOut != juce::AudioChannelSet::stereo())
        return false;

    // Input must match output (in == out for an effect).
    return layouts.getMainInputChannelSet() == mainOut;
}

void TapeStopAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                           juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    // Clear any output channels that don't have matching input.
    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());

    engine.setStopEngaged (stopParam->load() >= 0.5f);
    engine.setTimes (stopTimeParam->load(), startTimeParam->load());
    engine.setCurve (curveParam->load());
    engine.setReturnMode (returnModeParam->load() >= 0.5f
                              ? TapeStopEngine::ReturnMode::Snap
                              : TapeStopEngine::ReturnMode::SpinUp);

    engine.process (buffer);
}

// --- Presets -----------------------------------------------------------------
// Each factory preset lists only what differs from the defaults (Stop Time
// 500 ms, Start Time 300 ms, Curve 0.5, Return Snap). Return is the choice's
// index: 0 = Spin Up, 1 = Snap.

Zanders::PresetManager::Config TapeStopAudioProcessor::presetConfig()
{
    Zanders::PresetManager::Config config;
    config.pluginName    = "TapeStop";
    config.fileExtension = ".tapestop";
    config.presetTag     = "TAPESTOP_PRESET";
    config.leftOut       = { ParamID::stop };   // the STOP key is the performance, not the sound

    constexpr float spinUp = 0.0f;
    constexpr float snap   = 1.0f;
    config.factory = {
        // A turntable's platter braked by hand: quick, almost straight, and it spins straight back up.
        { "Vinyl Brake",    { { ParamID::stopTime, 220.0f },  { ParamID::startTime, 160.0f },  { ParamID::curve, 0.15f }, { ParamID::returnMode, spinUp } } },
        // A tape machine's transport stopping: the classic, with a gentle restart.
        { "Tape Halt",      { { ParamID::stopTime, 650.0f },  { ParamID::startTime, 450.0f },  { ParamID::curve, 0.45f }, { ParamID::returnMode, spinUp } } },
        // The power cut out: a long sag that drops off at the end, then straight back in.
        { "Power Down",     { { ParamID::stopTime, 1800.0f }, { ParamID::curve, 0.8f },        { ParamID::returnMode, snap } } },
        // A slow, steady wind-down for breakdowns and endings.
        { "Long Wind-Down", { { ParamID::stopTime, 4000.0f }, { ParamID::startTime, 2000.0f }, { ParamID::curve, 0.3f },  { ParamID::returnMode, spinUp } } },
        // Very short stops for rhythmic stutters and glitches.
        { "Stutter Stop",   { { ParamID::stopTime, 60.0f },   { ParamID::startTime, 40.0f },   { ParamID::curve, 0.0f },  { ParamID::returnMode, snap } } },
        // A normal stop, then the tape takes its time getting back to speed.
        { "Lazy Restart",   { { ParamID::stopTime, 350.0f },  { ParamID::startTime, 1500.0f }, { ParamID::curve, 0.6f },  { ParamID::returnMode, spinUp } } },
    };
    return config;
}

juce::AudioProcessorEditor* TapeStopAudioProcessor::createEditor()
{
    return new TapeStopAudioProcessorEditor (*this); // NOSONAR: JUCE takes ownership of the raw pointer it asks for
}

void TapeStopAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // The preset's name goes into the copy, not the live tree: a host may call
    // this on any thread.
    auto state = apvts.copyState();
    presets.writeCurrentName (state);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void TapeStopAudioProcessor::setStateInformation (const void* data, int sizeInBytes) // NOSONAR: JUCE's signature
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            const auto state = juce::ValueTree::fromXml (*xml);
            presets.readCurrentName (state);
            apvts.replaceState (state);
        }
}

// This creates new instances of the plugin.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TapeStopAudioProcessor(); // NOSONAR: the JUCE plug-in entry point returns an owning raw pointer
}
