#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <vector>

class VelvetGlitchAudioProcessor final : public juce::AudioProcessor
{
public:
    VelvetGlitchAudioProcessor();
    ~VelvetGlitchAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Velvet Glitch"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Neo-Soul Velvet"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Lock-free telemetry for editor UI
    std::atomic<float> meterOutputRms { 0.0f };
    std::atomic<float> meterEnvLevel  { 0.0f };
    std::atomic<float> meterCutoffHz  { 310.0f };

private:
    double currentSampleRate = 44100.0;

    // Cascade 1: Tape Warble
    std::vector<float> tapeBufL, tapeBufR;
    int tapeWriteIdx = 0;
    float tapeLfoPhase = 0.0f;
    float tapeToneLpL = 0.0f, tapeToneLpR = 0.0f;
    float tapeDriftL = 0.0f, tapeDriftR = 0.0f;
    int driftCounter = 0;
    float vinylLp = 0.0f;
    juce::Random rng;

    // Cascade 2: Liquid Envelope + Opto Compressor
    juce::dsp::Compressor<float> optoCompL, optoCompR;
    juce::dsp::StateVariableTPTFilter<float> envFilterL, envFilterR;
    float envFollower = 0.0f;

    // Pre-allocated dry mix buffer for zero-allocation Master Dry/Wet
    std::vector<float> dryBufL, dryBufR;

    // Cascade 3: Stutter Cloud micro-looper + Reverb
    std::vector<float> ringL, ringR;
    int ringWriteIdx = 0;
    int sliceStartIdx = 0;
    int sliceLengthSamples = 8192;
    int sliceReadOffset = 0;
    int stepSampleAccum = 0;
    bool sliceActive = false;
    bool sliceReverse = false;
    bool sliceShimmer = false;
    bool freezeCaptured = false;
    float lastSliceL = 0.0f, lastSliceR = 0.0f;

    juce::Reverb reverb;
    juce::Reverb::Parameters reverbParams;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VelvetGlitchAudioProcessor)
};
