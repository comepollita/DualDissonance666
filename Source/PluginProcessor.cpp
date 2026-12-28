#include "PluginProcessor.h"
#include "PluginEditor.h"

DualDissonanceAudioProcessor::DualDissonanceAudioProcessor()
    : AudioProcessor (BusesProperties()
        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout DualDissonanceAudioProcessor::createParameterLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    auto number = [&p] (const String& id, const String& name, NormalisableRange<float> range, float def, const String& unit) {
        p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, range, def,
                                                            AudioParameterFloatAttributes().withLabel (unit)));
    };
    const StringArray divisions { "1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/4D", "1/8D", "1/16D", "1/4T", "1/8T", "1/16T" };

    number ("MASTER_MIX", "MASTER MIX", { 0.0f, 1.0f }, 0.7f, "");
    for (const String v : { "DOWN", "UP" })
    {
        const bool isDown = v == "DOWN";
        number (v + "_MIX", v + " MIX", { 0.0f, 1.0f }, 1.0f, "");
        number (v + "_PITCH", v + " PITCH", isDown ? NormalisableRange<float> (-400.0f, 0.0f)
                                                   : NormalisableRange<float> (0.0f, 400.0f),
                isDown ? -200.0f : 200.0f, "cents");
        number (v + "_AMOUNT", v + " AMOUNT", { 0.0f, 100.0f }, 0.0f, "%");
        number (v + "_RATE", v + " RATE", { 0.05f, 20000.0f, 0.0f, 0.25f }, 2.0f, "Hz");
        p.push_back (std::make_unique<AudioParameterBool> (ParameterID { v + "_SYNC", 1 }, v + " SYNC", false));
        p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { v + "_DIVISION", 1 }, v + " DIVISION", divisions, 3));
    }
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "HARMONIC_SAT", 1 },
                                                         "HARMONIC SATURATION", false));
    return { p.begin(), p.end() };
}

void DualDissonanceAudioProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    window = (float) (0.045 * sampleRate);
    for (auto& d : delay)
        d.assign ((size_t) window + 8, 0.0f);
    writePos = 0;

    auto reset = [sampleRate] (juce::SmoothedValue<float>& v, float value) {
        v.reset (sampleRate, 0.03);
        v.setCurrentAndTargetValue (value);
    };
    reset (master, param ("MASTER_MIX"));
    reset (saturationEnabled, param ("HARMONIC_SAT"));
    updateSaturationFilters();
    for (auto& voiceFilters : saturationFilters)
        for (auto& filter : voiceFilters)
            filter.reset();
    for (auto* v : { &down, &up })
    {
        const juce::String prefix = v == &down ? "DOWN" : "UP";
        v->phase = v->lfo = 0.0;
        reset (v->pitch, param (prefix + "_PITCH"));
        reset (v->mix, param (prefix + "_MIX"));
        reset (v->amount, param (prefix + "_AMOUNT"));
    }
}

void DualDissonanceAudioProcessor::releaseResources() {}

bool DualDissonanceAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == layouts.getMainInputChannelSet()
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

float DualDissonanceAudioProcessor::readVoice (int channel, double phase) const
{
    const auto& d = delay[(size_t) channel];
    const int size = (int) d.size();
    float out = 0.0f;

    for (int tap = 0; tap < 2; ++tap)
    {
        double p = phase + 0.5 * tap;
        p -= std::floor (p);
        double pos = writePos - (p * window + 2.0);
        if (pos < 0.0) pos += size;
        const int i = (int) pos;
        const float frac = (float) (pos - i);
        const float x = d[(size_t) (i % size)] + frac * (d[(size_t) ((i + 1) % size)] - d[(size_t) (i % size)]);
        const float g = (float) std::sin (juce::MathConstants<double>::pi * p);
        out += x * g * g;   // las dos ganancias suman 1
    }
    return out;
}

void DualDissonanceAudioProcessor::updateVoice (Voice& v, const juce::String& prefix)
{
    v.pitch.setTargetValue (param (prefix + "_PITCH"));
    v.mix.setTargetValue (param (prefix + "_MIX"));
    v.amount.setTargetValue (param (prefix + "_AMOUNT"));
    v.lfoHz = param (prefix + "_RATE");

    if (param (prefix + "_SYNC") < 0.5f)
        return;

    // Duración de cada división, en negras.
    static const double beats[] = { 4.0, 2.0, 1.0, 0.5, 0.25, 0.125, 1.5, 0.75, 0.375,
                                    2.0 / 3.0, 1.0 / 3.0, 1.0 / 6.0 };
    const double length = beats[juce::jlimit (0, 11, (int) param (prefix + "_DIVISION"))];
    double bpm = 120.0;
    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            if (pos->getIsPlaying())
                if (auto ppq = pos->getPpqPosition())
                    v.lfo = *ppq / length - std::floor (*ppq / length);
        }
    v.lfoHz = bpm / 60.0 / length;
}

double DualDissonanceAudioProcessor::nextRatio (Voice& v)
{
    // Oscila entre 0 y 1: la afinación va del pitch base hacia cero, sin pasarse.
    const double wave = 0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * v.lfo);
    const double cents = v.pitch.getNextValue() * (1.0 - 0.01 * v.amount.getNextValue() * wave);
    v.lfo += v.lfoHz / sr;
    v.lfo -= std::floor (v.lfo);
    return std::pow (2.0, cents / 1200.0);
}

void DualDissonanceAudioProcessor::updateSaturationFilters()
{
    // Banda de presencia centrada en 2.5 kHz, cubriendo aproximadamente 1–4 kHz.
    auto coefficients = juce::dsp::IIR::Coefficients<float>::makeBandPass (sr, 2000.0, 0.67);
    for (auto& voiceFilters : saturationFilters)
        for (auto& filter : voiceFilters)
            filter.coefficients = coefficients;
}

void DualDissonanceAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = juce::jmin (2, buffer.getNumChannels());

    master.setTargetValue (param ("MASTER_MIX"));
    saturationEnabled.setTargetValue (param ("HARMONIC_SAT"));
    updateVoice (down, "DOWN");
    updateVoice (up, "UP");

    for (int n = 0; n < buffer.getNumSamples(); ++n)
    {
        const double downRatio = nextRatio (down), upRatio = nextRatio (up);
        const float m = master.getNextValue();
        const float downMixValue = down.mix.getNextValue();
        const float upMixValue = up.mix.getNextValue();
        const float downGain = m * downMixValue;
        const float upGain = m * upMixValue;
        // Fundido dry/wet gradual por voz. Al llevar cualquiera de las mezclas
        // a 100%, la señal original queda completamente fuera de la salida.
        const float dryGain = (1.0f - downMixValue) * (1.0f - upMixValue);
        const float sat = saturationEnabled.getNextValue();
        constexpr float satDrive = 3.0f;
        constexpr float satWetCompensation = 0.95f;

        for (int ch = 0; ch < channels; ++ch)
        {
            const float dry = buffer.getSample (ch, n);
            delay[(size_t) ch][(size_t) writePos] = dry;
            float downVoice = readVoice (ch, down.phase);
            float upVoice = readVoice (ch, up.phase);
            // Saturación solo en la banda de presencia de ambas voces.
            const float downBand = saturationFilters[0][(size_t) ch].processSample (downVoice);
            const float upBand = saturationFilters[1][(size_t) ch].processSample (upVoice);
            const float downShaped = std::tanh (satDrive * downBand) / satDrive;
            const float upShaped = std::tanh (satDrive * upBand) / satDrive;
            downVoice += sat * (satWetCompensation * downShaped - downBand);
            upVoice += sat * (satWetCompensation * upShaped - upBand);
            const float combined = dryGain * dry + downGain * downVoice + upGain * upVoice;
            const float norm = 1.0f / std::sqrt (dryGain * dryGain + downGain * downGain
                                                 + upGain * upGain + 1.0e-6f);
            buffer.setSample (ch, n, norm * combined);
        }

        down.phase += (1.0 - downRatio) / window;  down.phase -= std::floor (down.phase);
        up.phase   += (1.0 - upRatio) / window;    up.phase   -= std::floor (up.phase);
        writePos = (writePos + 1) % (int) delay[0].size();
    }
}

juce::AudioProcessorEditor* DualDissonanceAudioProcessor::createEditor()
{
    return new DualDissonanceAudioProcessorEditor (*this);
}

void DualDissonanceAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void DualDissonanceAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (parameters.state.getType()))
        parameters.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DualDissonanceAudioProcessor();
}
