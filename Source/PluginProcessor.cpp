#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <algorithm>

static float readDelayCubic (const std::vector<float>& buf, int writeIdx, float delaySamples)
{
    const int size = static_cast<int> (buf.size());
    float readPos = static_cast<float> (writeIdx) - delaySamples;
    while (readPos < 0.0f) readPos += static_cast<float> (size);
    while (readPos >= static_cast<float> (size)) readPos -= static_cast<float> (size);

    const int i0 = static_cast<int> (readPos);
    const int i1 = (i0 + 1) % size;
    const float frac = readPos - static_cast<float> (i0);
    return buf[i0] + frac * (buf[i1] - buf[i0]);
}

static float gridToBeats (int index)
{
    switch (index)
    {
        case 0: return 0.5f;          // 1/8
        case 1: return 1.0f / 3.0f;   // 1/8T
        case 2: return 0.25f;         // 1/16
        case 3: return 1.0f / 6.0f;   // 1/16T
        default: return 0.25f;
    }
}

VelvetGlitchAudioProcessor::VelvetGlitchAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "VELVET_GLITCH_STATE", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout VelvetGlitchAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    // Master
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("inputGain",  "Input Gain",  juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("outputGain", "Output Gain", juce::NormalisableRange<float> (-18.0f, 6.0f, 0.1f),  0.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("masterMix",  "Master Mix",  juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f),  85.0f));
    p.push_back (std::make_unique<juce::AudioParameterBool>  ("bypass",     "Bypass",      false));

    // Cascade 1: Tape Warble
    p.push_back (std::make_unique<juce::AudioParameterBool>  ("tapeOn",     "Tape On",     true));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("tapeDepth",  "Tape Depth",  juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f),    32.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("tapeRate",   "Tape Rate",   juce::NormalisableRange<float> (0.1f, 5.0f, 0.05f),     0.65f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("tapeDrive",  "Tape Drive",  juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f),    28.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("tapeTone",   "Tape Tone",   juce::NormalisableRange<float> (1800.0f, 12000.0f, 50.0f, 0.4f), 6400.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("tapeVinyl",  "Tape Vinyl",  juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f),    14.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("tapeMix",    "Tape Mix",    juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f),    55.0f));

    // Cascade 2: Liquid Envelope
    p.push_back (std::make_unique<juce::AudioParameterBool>  ("envOn",      "Env On",      true));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("envSens",    "Env Sens",    juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f),    56.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("envAttack",  "Env Attack",  juce::NormalisableRange<float> (2.0f, 120.0f, 1.0f),    14.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("envRelease", "Env Release", juce::NormalisableRange<float> (40.0f, 600.0f, 5.0f),   185.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("envRes",     "Env Q",       juce::NormalisableRange<float> (0.7f, 10.0f, 0.1f),     3.1f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("envComp",    "Opto Comp",   juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f),    45.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("envBase",    "Env Base Hz", juce::NormalisableRange<float> (160.0f, 800.0f, 5.0f),  310.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("envMix",     "Env Mix",     juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f),    36.0f));

    // Cascade 3: Stutter Cloud
    p.push_back (std::make_unique<juce::AudioParameterBool>   ("stutterOn",      "Stutter On",      true));
    p.push_back (std::make_unique<juce::AudioParameterChoice> ("stutterGrid",    "Stutter Grid",    juce::StringArray { "1/8", "1/8T", "1/16", "1/16T" }, 2));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("stutterDensity", "Stutter Density", juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 38.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("stutterDecay",   "Reverb Decay",    juce::NormalisableRange<float> (0.3f, 4.5f, 0.05f),  1.45f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("stutterSize",    "Reverb Size",     juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 42.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("stutterShimmer", "Shimmer",         juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 22.0f));
    p.push_back (std::make_unique<juce::AudioParameterBool>   ("stutterReverse", "Reverse",         false));
    p.push_back (std::make_unique<juce::AudioParameterBool>   ("stutterFreeze",  "Freeze",          false));
    p.push_back (std::make_unique<juce::AudioParameterChoice> ("reverbType",     "Reverb Type",     juce::StringArray { "Room", "Plate" }, 1));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("stutterMix",     "Stutter Mix",     juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 34.0f));

    return { p.begin(), p.end() };
}

void VelvetGlitchAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    const int tapeSize = static_cast<int> (sampleRate * 0.12) + 128;
    tapeBufL.assign (tapeSize, 0.0f);
    tapeBufR.assign (tapeSize, 0.0f);
    tapeWriteIdx = 0;

    const int ringSize = static_cast<int> (sampleRate * 2.5) + 128;
    ringL.assign (ringSize, 0.0f);
    ringR.assign (ringSize, 0.0f);
    ringWriteIdx = 0;
    sliceActive = false;
    freezeCaptured = false;
    envFollower = 0.0f;

    juce::dsp::ProcessSpec monoSpec;
    monoSpec.sampleRate = sampleRate;
    monoSpec.maximumBlockSize = static_cast<juce::uint32> (samplesPerBlock);
    monoSpec.numChannels = 1;

    optoCompL.prepare (monoSpec);
    optoCompL.setAttack (18.0f);
    optoCompL.setRelease (160.0f);
    optoCompR.prepare (monoSpec);
    optoCompR.setAttack (18.0f);
    optoCompR.setRelease (160.0f);

    dryBufL.assign (static_cast<size_t> (samplesPerBlock), 0.0f);
    dryBufR.assign (static_cast<size_t> (samplesPerBlock), 0.0f);

    envFilterL.prepare (monoSpec);
    envFilterR.prepare (monoSpec);
    envFilterL.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    envFilterR.setType (juce::dsp::StateVariableTPTFilterType::lowpass);

    reverb.setSampleRate (sampleRate);
    reverb.reset();
}

void VelvetGlitchAudioProcessor::releaseResources() {}

bool VelvetGlitchAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && (layouts.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
         || layouts.getMainInputChannelSet() == juce::AudioChannelSet::mono());
}

void VelvetGlitchAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int totalInChannels = getTotalNumInputChannels();
    if (totalInChannels < 1) return;

    float* left  = buffer.getWritePointer (0);
    float* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : left;

    // Fetch live DAW tempo from Ableton PlayHead
    double hostBpm = 92.0;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
            hostBpm = pos->getBpm().orFallback (hostBpm);
    }

    const bool bypassed = apvts.getRawParameterValue ("bypass")->load() > 0.5f;
    if (bypassed) return;

    const float inGain  = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("inputGain")->load());
    const float outGain = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("outputGain")->load());
    const float masterMix = apvts.getRawParameterValue ("masterMix")->load() * 0.01f;

    // Tape Warble params
    const bool tapeOn     = apvts.getRawParameterValue ("tapeOn")->load() > 0.5f;
    const float tapeDepth = apvts.getRawParameterValue ("tapeDepth")->load() * 0.01f;
    const float tapeRate  = apvts.getRawParameterValue ("tapeRate")->load();
    const float tapeDrive = apvts.getRawParameterValue ("tapeDrive")->load() * 0.01f;
    const float tapeTone  = apvts.getRawParameterValue ("tapeTone")->load();
    const float tapeVinyl = apvts.getRawParameterValue ("tapeVinyl")->load() * 0.01f;
    const float tapeMix   = tapeOn ? apvts.getRawParameterValue ("tapeMix")->load() * 0.01f : 0.0f;

    const float driveK   = 0.6f + tapeDrive * 6.5f;
    const float bias     = tapeDrive * 0.08f;
    const float normTanh = std::tanh (driveK);
    const float toneCoef = std::exp (-juce::MathConstants<float>::twoPi * tapeTone / static_cast<float> (currentSampleRate));
    const float lfoInc   = juce::MathConstants<float>::twoPi * tapeRate / static_cast<float> (currentSampleRate);

    // Liquid Envelope params
    const bool envOn       = apvts.getRawParameterValue ("envOn")->load() > 0.5f;
    const float envSens    = apvts.getRawParameterValue ("envSens")->load() * 0.01f;
    const float envAttMs   = apvts.getRawParameterValue ("envAttack")->load();
    const float envRelMs   = apvts.getRawParameterValue ("envRelease")->load();
    const float envRes     = apvts.getRawParameterValue ("envRes")->load();
    const float envCompAmt = apvts.getRawParameterValue ("envComp")->load() * 0.01f;
    const float envBase    = apvts.getRawParameterValue ("envBase")->load();
    const float envMix     = envOn ? apvts.getRawParameterValue ("envMix")->load() * 0.01f : 0.0f;

    optoCompL.setThreshold (-6.0f - envCompAmt * 24.0f);
    optoCompL.setRatio (1.0f + envCompAmt * 4.5f);
    optoCompR.setThreshold (-6.0f - envCompAmt * 24.0f);
    optoCompR.setRatio (1.0f + envCompAmt * 4.5f);
    envFilterL.setResonance (envRes);
    envFilterR.setResonance (envRes);

    const float attCoef = std::exp (-1.0f / std::max (1.0f, static_cast<float> (currentSampleRate) * envAttMs * 0.001f));
    const float relCoef = std::exp (-1.0f / std::max (1.0f, static_cast<float> (currentSampleRate) * envRelMs * 0.001f));

    // Stutter Cloud params
    const bool stutterOn      = apvts.getRawParameterValue ("stutterOn")->load() > 0.5f;
    const int gIdx            = static_cast<int> (apvts.getRawParameterValue ("stutterGrid")->load());
    const float density       = apvts.getRawParameterValue ("stutterDensity")->load() * 0.01f;
    const float decaySec      = apvts.getRawParameterValue ("stutterDecay")->load();
    const float roomSize      = apvts.getRawParameterValue ("stutterSize")->load() * 0.01f;
    const float shimmer       = apvts.getRawParameterValue ("stutterShimmer")->load() * 0.01f;
    const bool doReverse      = apvts.getRawParameterValue ("stutterReverse")->load() > 0.5f;
    const bool doFreeze       = apvts.getRawParameterValue ("stutterFreeze")->load() > 0.5f;
    const int revType         = static_cast<int> (apvts.getRawParameterValue ("reverbType")->load());
    const float stutterMix    = stutterOn ? apvts.getRawParameterValue ("stutterMix")->load() * 0.01f : 0.0f;

    const int ringSize = static_cast<int> (ringL.size());
    const int samplesPerSlice = std::clamp (
        static_cast<int> ((60.0 / std::max (60.0, hostBpm)) * gridToBeats (gIdx) * currentSampleRate),
        512,
        ringSize - 2048
    );

    const int tapeSize = static_cast<int> (tapeBufL.size());
    float rmsAcc = 0.0f;
    float lastCut = envBase;

    // Temporary reverb feed buffer (re-used per sample via loop)
    if (static_cast<int> (dryBufL.size()) < numSamples)
    {
        dryBufL.resize (static_cast<size_t> (numSamples));
        dryBufR.resize (static_cast<size_t> (numSamples));
    }

    for (int i = 0; i < numSamples; ++i)
    {
        const float dryL = left[i] * inGain;
        const float dryR = (totalInChannels > 1 ? right[i] : left[i]) * inGain;
        dryBufL[static_cast<size_t> (i)] = dryL;
        dryBufR[static_cast<size_t> (i)] = dryR;

        // === 1. TAPE WARBLE ===
        float sL = dryL;
        float sR = dryR;
        if (tapeOn && tapeMix > 0.001f)
        {
            const float satL = (std::tanh (driveK * (sL + bias)) - std::tanh (driveK * bias)) / normTanh;
            const float satR = (std::tanh (driveK * (sR + bias)) - std::tanh (driveK * bias)) / normTanh;

            tapeToneLpL = tapeToneLpL * toneCoef + satL * (1.0f - toneCoef);
            tapeToneLpR = tapeToneLpR * toneCoef + satR * (1.0f - toneCoef);

            tapeBufL[tapeWriteIdx] = tapeToneLpL;
            tapeBufR[tapeWriteIdx] = tapeToneLpR;

            if (++driftCounter > static_cast<int> (currentSampleRate * 0.16))
            {
                driftCounter = 0;
                tapeDriftL = (rng.nextFloat() * 2.0f - 1.0f) * tapeDepth * 2.2f;
                tapeDriftR = (rng.nextFloat() * 2.0f - 1.0f) * tapeDepth * 2.2f;
            }

            const float lfo = std::sin (tapeLfoPhase);
            tapeLfoPhase += lfoInc;
            if (tapeLfoPhase >= juce::MathConstants<float>::twoPi)
                tapeLfoPhase -= juce::MathConstants<float>::twoPi;

            const float modMs = tapeDepth * 4.4f;
            const float delL = static_cast<float> (currentSampleRate * 0.001) * std::max (2.0f, 9.5f + lfo * modMs + tapeDriftL);
            const float delR = static_cast<float> (currentSampleRate * 0.001) * std::max (2.0f, 12.5f - lfo * modMs * 0.85f + tapeDriftR);

            float warbL = readDelayCubic (tapeBufL, tapeWriteIdx, delL);
            float warbR = readDelayCubic (tapeBufR, tapeWriteIdx, delR);

            // Soft vinyl dust & crackle
            if (tapeVinyl > 0.005f)
            {
                const float wn = rng.nextFloat() * 2.0f - 1.0f;
                vinylLp = vinylLp * 0.82f + wn * 0.18f;
                float crackle = vinylLp * 0.008f;
                if (rng.nextFloat() > 0.9994f)
                    crackle += (rng.nextFloat() * 2.0f - 1.0f) * 0.055f;
                warbL += crackle * tapeVinyl;
                warbR += crackle * tapeVinyl;
            }

            tapeWriteIdx = (tapeWriteIdx + 1) % tapeSize;
            sL = sL * (1.0f - tapeMix * 0.65f) + warbL * tapeMix;
            sR = sR * (1.0f - tapeMix * 0.65f) + warbR * tapeMix;
        }

        // === 2. LIQUID ENVELOPE ===
        if (envOn)
        {
            const float compL = optoCompL.processSample (0, sL);
            const float compR = optoCompR.processSample (0, sR);

            const float absIn = std::max (std::abs (compL), std::abs (compR)) * (1.2f + envSens * 3.8f);
            const float coef = absIn > envFollower ? attCoef : relCoef;
            envFollower = coef * envFollower + (1.0f - coef) * std::min (1.0f, absIn);

            const float cutoff = std::clamp (
                envBase * std::pow (4600.0f / std::max (80.0f, envBase), std::pow (envFollower, 0.85f)),
                140.0f,
                7500.0f
            );
            lastCut = cutoff;
            envFilterL.setCutoffFrequency (cutoff);
            envFilterR.setCutoffFrequency (cutoff);

            const float fL = envFilterL.processSample (0, compL);
            const float fR = envFilterR.processSample (0, compR);
            sL = compL * (1.0f - envMix * 0.6f) + fL * envMix;
            sR = compR * (1.0f - envMix * 0.6f) + fR * envMix;
        }

        // === 3. STUTTER CLOUD (Micro-Looper Ring Buffer) ===
        float stutL = sL;
        float stutR = sR;
        if (!doFreeze)
        {
            ringL[ringWriteIdx] = sL;
            ringR[ringWriteIdx] = sR;
            ringWriteIdx = (ringWriteIdx + 1) % ringSize;
            freezeCaptured = false;
        }
        else if (!freezeCaptured)
        {
            sliceLengthSamples = std::max (4096, samplesPerSlice * 2);
            sliceStartIdx = (ringWriteIdx - sliceLengthSamples + ringSize) % ringSize;
            sliceReadOffset = 0;
            sliceActive = true;
            sliceReverse = doReverse;
            sliceShimmer = shimmer > 0.2f;
            freezeCaptured = true;
        }

        if (++stepSampleAccum >= samplesPerSlice)
        {
            stepSampleAccum = 0;
            if (!doFreeze)
            {
                if (stutterOn && rng.nextFloat() < density * 0.85f)
                {
                    sliceActive = true;
                    sliceLengthSamples = samplesPerSlice;
                    sliceStartIdx = (ringWriteIdx - samplesPerSlice + ringSize) % ringSize;
                    sliceReadOffset = 0;
                    sliceReverse = doReverse && rng.nextFloat() < 0.45f;
                    sliceShimmer = shimmer > 0.1f && rng.nextFloat() < shimmer;
                }
                else
                {
                    sliceActive = false;
                }
            }
        }

        if (stutterOn && (sliceActive || doFreeze))
        {
            const int len = std::max (256, sliceLengthSamples);
            const int rawPos = sliceReadOffset % len;
            const int rPos = sliceReverse ? (len - 1 - rawPos) : rawPos;
            const int idx = (sliceStartIdx + rPos + ringSize) % ringSize;

            const float fade = std::min (220.0f, len * 0.12f);
            float win = 1.0f;
            if (rawPos < fade) win = rawPos / fade;
            else if (rawPos > len - fade) win = (len - rawPos) / fade;
            win = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::pi * std::clamp (win, 0.0f, 1.0f));

            float rL = ringL[idx] * win;
            float rR = ringR[idx] * win;

            if (shimmer > 0.01f)
            {
                const int sIdx = (sliceStartIdx + ((sliceReadOffset * 2) % len) + ringSize) % ringSize;
                const float shAmt = shimmer * (sliceShimmer ? 0.65f : 0.25f);
                rL = rL * (1.0f - shAmt * 0.3f) + ringL[sIdx] * win * shAmt;
                rR = rR * (1.0f - shAmt * 0.3f) + ringR[sIdx] * win * shAmt;
            }

            stutL = doFreeze ? rL : (sL * 0.3f + rL * 0.9f);
            stutR = doFreeze ? rR : (sR * 0.3f + rR * 0.9f);
            stutL = lastSliceL * 0.12f + stutL * 0.88f;
            stutR = lastSliceR * 0.12f + stutR * 0.88f;
            lastSliceL = stutL;
            lastSliceR = stutR;
            sliceReadOffset = (sliceReadOffset + 1) % len;
        }

        // Blend stutter into buffer before stereo reverb pass
        left[i]  = sL;
        right[i] = sR;
        if (stutterOn && stutterMix > 0.001f)
        {
            const float dryPart = 1.0f - stutterMix * 0.45f;
            left[i]  = sL * dryPart + stutL * stutterMix;
            right[i] = sR * dryPart + stutR * stutterMix;
        }
        else
        {
            rmsAcc += sL * sL;
        }
    }

    // Apply stereo Plate/Room reverb over the processed block
    if (stutterOn && stutterMix > 0.001f)
    {
        reverbParams.roomSize = std::clamp (0.25f + roomSize * 0.55f + (decaySec / 4.5f) * 0.2f, 0.1f, 0.98f);
        reverbParams.damping  = revType == 1 ? 0.28f : 0.58f;
        reverbParams.wetLevel = doFreeze ? std::max (0.65f, stutterMix * 0.8f) : stutterMix * 0.55f;
        reverbParams.dryLevel = 1.0f - stutterMix * 0.25f;
        reverbParams.width    = 0.92f;
        reverb.setParameters (reverbParams);
        reverb.processStereo (left, right, numSamples);
    }

    // Master Dry/Wet & soft clip safety output
    for (int i = 0; i < numSamples; ++i)
    {
        const float dL = dryBufL[static_cast<size_t> (i)];
        const float dR = dryBufR[static_cast<size_t> (i)];
        const float mixL = dL * (1.0f - masterMix * 0.85f) + left[i] * masterMix;
        const float mixR = dR * (1.0f - masterMix * 0.85f) + right[i] * masterMix;
        const float outL = std::tanh (mixL * outGain);
        const float outR = std::tanh (mixR * outGain);
        left[i]  = outL;
        right[i] = outR;
        rmsAcc += 0.5f * (outL * outL + outR * outR);
    }

    meterOutputRms.store (std::sqrt (rmsAcc / std::max (1, numSamples)));
    meterEnvLevel.store (envFollower);
    meterCutoffHz.store (lastCut);
}

juce::AudioProcessorEditor* VelvetGlitchAudioProcessor::createEditor()
{
    return new VelvetGlitchAudioProcessorEditor (*this);
}

void VelvetGlitchAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void VelvetGlitchAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VelvetGlitchAudioProcessor();
}
