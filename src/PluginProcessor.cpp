#include "PluginProcessor.h"
#include "PluginEditor.h"

StereoShaperAudioProcessor::StereoShaperAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                     .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                       ),
       apvts(*this, nullptr, "Parameters", createParameterLayout())
#endif
{
}

StereoShaperAudioProcessor::~StereoShaperAudioProcessor()
{
}

juce::AudioProcessorValueTreeState::ParameterLayout StereoShaperAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // Helper for snapping
    auto createSnappingRange = [](float min, float max, float defaultVal)
    {
        auto convertFrom0To1 = [](float start, float end, float v) { return start + (end - start) * v; };
        auto convertTo0To1 = [](float start, float end, float v) { return (v - start) / (end - start); };
        auto snapToLegalValue = [](float start, float end, float value)
        {
            // Snap to -12, -6, 0, 6, 12
            // 0 is Silence (Infinity)
            // 6 is 0dB (Unity)
            // 12 is +12dB
            // -6 is 0dB Inverted
            // -12 is +12dB Inverted
            float points[] = { -12.0f, -6.0f, 0.0f, 6.0f, 12.0f };
            for (float p : points)
            {
                if (std::abs(value - p) < 0.5f) return p;
            }
            
            // Also snap to interval 0.1f
            float interval = 0.1f;
            if (interval > 0)
                value = start + interval * std::floor ((value - start) / interval + 0.5f);
                
            return (value <= start || end <= start) ? start : (value >= end ? end : value);
        };

        return juce::NormalisableRange<float>(min, max, convertFrom0To1, convertTo0To1, snapToLegalValue);
    };

    // Matrix Sliders: -12.0 to 12.0
    // LL and RR default to 6.0 (+0dB)
    // LR and RL default to 0.0 (Silence)
    auto stringFromValue = [](float value, int)
    {
        float absP = std::abs(value);
        if (absP < 0.05f) return juce::String("-Inf dB");

        float gain = 0.0f;
        if (absP <= 6.0f) gain = absP / 6.0f;
        else gain = 1.0f + (absP - 6.0f) * 0.5f;

        float db = juce::Decibels::gainToDecibels(gain);
        juce::String dbStr(db, 2);
        
        if (value < 0) return "-" + dbStr + " dB";
        return "+" + dbStr + " dB";
    };
    
    auto valueFromString = [](const juce::String& text) { return text.getFloatValue(); };

    layout.add(std::make_unique<juce::AudioParameterFloat>("LL", "Left to Left", createSnappingRange(-12.0f, 12.0f, 6.0f), 6.0f, juce::String(),  juce::AudioProcessorParameter::genericParameter, stringFromValue, valueFromString));
    layout.add(std::make_unique<juce::AudioParameterFloat>("LR", "Left to Right", createSnappingRange(-12.0f, 12.0f, 0.0f), 0.0f, juce::String(), juce::AudioProcessorParameter::genericParameter, stringFromValue, valueFromString));
    layout.add(std::make_unique<juce::AudioParameterFloat>("RL", "Right to Left", createSnappingRange(-12.0f, 12.0f, 0.0f), 0.0f, juce::String(), juce::AudioProcessorParameter::genericParameter, stringFromValue, valueFromString));
    layout.add(std::make_unique<juce::AudioParameterFloat>("RR", "Right to Right", createSnappingRange(-12.0f, 12.0f, 6.0f), 6.0f, juce::String(), juce::AudioProcessorParameter::genericParameter, stringFromValue, valueFromString));

    // Delay: -50ms to 50ms
    layout.add(std::make_unique<juce::AudioParameterFloat>("Delay", "Delay", -50.0f, 50.0f, 0.0f));

    // Phase: -1.0 to 1.0
    layout.add(std::make_unique<juce::AudioParameterFloat>("Phase", "Phase Shift", -1.0f, 1.0f, 0.0f));

    // Pre/Post Switch
    layout.add(std::make_unique<juce::AudioParameterBool>("PrePost", "Pre/Post", false)); // false = Pre, true = Post (arbitrary, will define logic)

    return layout;
}

const juce::String StereoShaperAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool StereoShaperAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool StereoShaperAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool StereoShaperAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double StereoShaperAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int StereoShaperAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int StereoShaperAudioProcessor::getCurrentProgram()
{
    return 0;
}

void StereoShaperAudioProcessor::setCurrentProgram (int index)
{
}

const juce::String StereoShaperAudioProcessor::getProgramName (int index)
{
    return {};
}

void StereoShaperAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
}

void StereoShaperAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    // Initialize delay buffer (1 second max)
    delayBuffer.setSize(2, (int)sampleRate + samplesPerBlock);
    delayBuffer.clear();
    delayWritePosition = 0;

    apf_z1_L = 0.0f;
    apf_z1_R = 0.0f;
}

void StereoShaperAudioProcessor::releaseResources()
{
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool StereoShaperAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;

    return true;
}
#endif

float StereoShaperAudioProcessor::getGainFromSlider(float val)
{
    float absVal = std::abs(val);
    float sign = (val >= 0.0f) ? 1.0f : -1.0f;

    if (absVal < 0.02f) return 0.0f; // Deadzone

    float gain = 0.0f;
    if (absVal <= 0.5f)
    {
        // 0.0 to 0.5 -> Gain 0.0 to 1.0
        gain = absVal * 2.0f;
    }
    else
    {
        // 0.5 to 1.0 -> Gain 1.0 to ~3.98 (+12dB)
        // 0dB to 12dB
        float db = (absVal - 0.5f) * 2.0f * 12.0f;
        gain = juce::Decibels::decibelsToGain(db);
    }
    return gain * sign;
}

void StereoShaperAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    // Get Parameters
    float llParam = apvts.getRawParameterValue("LL")->load();
    float lrParam = apvts.getRawParameterValue("LR")->load();
    float rlParam = apvts.getRawParameterValue("RL")->load();
    float rrParam = apvts.getRawParameterValue("RR")->load();

    // Convert Param (-12..12) to Gain
    // Mapping:
    // 0 -> 0 (Silence)
    // 6 -> 1 (0dB)
    // 12 -> 4 (+12dB)
    // Linear interpolation between points?
    // 0..6 -> 0..1 (Gain = P / 6.0)
    // 6..12 -> 1..4 (Gain = 1.0 + (P - 6.0) * 0.5) -> At 12: 1 + 6*0.5 = 4. Correct.
    
    auto paramToGain = [](float p)
    {
        float sign = (p >= 0.0f) ? 1.0f : -1.0f;
        float absP = std::abs(p);
        float gain = 0.0f;
        
        if (absP <= 6.0f)
        {
            gain = absP / 6.0f;
        }
        else
        {
            gain = 1.0f + (absP - 6.0f) * 0.5f;
        }
        return gain * sign;
    };

    float ll = paramToGain(llParam);
    float lr = paramToGain(lrParam);
    float rl = paramToGain(rlParam);
    float rr = paramToGain(rrParam);
    
    float delayMs = apvts.getRawParameterValue("Delay")->load();
    float phaseVal = apvts.getRawParameterValue("Phase")->load();
    bool isPost = *apvts.getRawParameterValue("PrePost") > 0.5f;

    // Calculate Delay Samples
    float sampleRate = (float)getSampleRate();
    float delaySamples = (delayMs / 1000.0f) * sampleRate;
    int delaySamplesL = (delaySamples < 0.0f) ? (int)std::abs(delaySamples) : 0;
    int delaySamplesR = (delaySamples > 0.0f) ? (int)delaySamples : 0;

    // Calculate APF Coefficient
    // Map 0..1 to -0.9..0.9 roughly for phase shift
    // Or use it to control frequency. Let's use a simple mapping for audible effect.
    // If phaseVal is 0, coeff is 0 (no shift).
    // If phaseVal is 1, coeff is 0.9.
    float apf_coeff = phaseVal * 0.9f; 

    // Process
    const float* inL = buffer.getReadPointer(0);
    const float* inR = (totalNumInputChannels > 1) ? buffer.getReadPointer(1) : inL;
    
    float* outL = buffer.getWritePointer(0);
    float* outR = (totalNumOutputChannels > 1) ? buffer.getWritePointer(1) : outL;

    int numSamples = buffer.getNumSamples();
    int dLen = delayBuffer.getNumSamples();

    for (int i = 0; i < numSamples; ++i)
    {
        float l = inL[i];
        float r = inR[i];

        float processedL = l;
        float processedR = r;

        // --- Effect Block (Delay + Phase) ---
        auto applyEffects = [&](float& sl, float& sr)
        {
            // Write to delay buffer
            delayBuffer.setSample(0, delayWritePosition, sl);
            delayBuffer.setSample(1, delayWritePosition, sr);

            // Read from delay buffer
            // Simple integer delay for now
            int rPosL = (delayWritePosition - delaySamplesL + dLen) % dLen;
            int rPosR = (delayWritePosition - delaySamplesR + dLen) % dLen;
            
            sl = delayBuffer.getSample(0, rPosL);
            sr = delayBuffer.getSample(1, rPosR);

            // Apply Phase (APF)
            // y[n] = a*x[n] + x[n-1] - a*y[n-1]
            if (apf_coeff > 0.001f)
            {
                float xL = sl;
                float yL = apf_coeff * xL + apf_z1_L - apf_coeff * apf_z1_L; // Wait, APF structure
                // Correct DF1: y[n] = a * x[n] + x[n-1] - a * y[n-1]
                // Let's use: y[n] = -a * x[n] + x[n-1] + a * y[n-1] ?
                // Standard: H(z) = (a + z^-1) / (1 + a z^-1)
                // y[n] = a * x[n] + x[n-1] - a * y[n-1]
                
                // Need to store x[n-1] and y[n-1]?
                // Transposed Direct Form II is easier:
                // y[n] = a * x[n] + w[n-1]
                // w[n] = x[n] - a * y[n]
                
                // Let's stick to simple difference equation with state
                // y[n] = a * (x[n] - y[n-1]) + x[n-1] ? No.
                
                // Let's use: out = in * a + z1; z1 = in - out * a;
                // This is for (a + z^-1)/(1 + a z^-1)
                
                float out_apf_L = xL * apf_coeff + apf_z1_L;
                apf_z1_L = xL - out_apf_L * apf_coeff;
                sl = out_apf_L;

                float xR = sr;
                float out_apf_R = xR * apf_coeff + apf_z1_R;
                apf_z1_R = xR - out_apf_R * apf_coeff;
                sr = out_apf_R;
            }
        };

        // --- Matrix Block ---
        auto applyMatrix = [&](float& sl, float& sr)
        {
            float newL = sl * ll + sr * rl;
            float newR = sl * lr + sr * rr;
            sl = newL;
            sr = newR;
        };

        if (!isPost) // Pre
        {
            applyEffects(processedL, processedR);
            applyMatrix(processedL, processedR);
        }
        else // Post
        {
            applyMatrix(processedL, processedR);
            applyEffects(processedL, processedR);
        }

        outL[i] = processedL;
        if (totalNumOutputChannels > 1) outR[i] = processedR;

        delayWritePosition = (delayWritePosition + 1) % dLen;
    }
}

juce::AudioProcessorEditor* StereoShaperAudioProcessor::createEditor()
{
    return new StereoShaperAudioProcessorEditor (*this);
}

bool StereoShaperAudioProcessor::hasEditor() const
{
    return true;
}

void StereoShaperAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void StereoShaperAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new StereoShaperAudioProcessor();
}
