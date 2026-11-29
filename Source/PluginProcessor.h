// Unique Vintage Processor — Sound Aquarium
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/VintageEngine.h"
#include "PresetManager.h"

namespace ParamIDs
{
inline constexpr const char* input = "input";
inline constexpr const char* output = "output";
inline constexpr const char* autoGain = "autoGain";
inline constexpr const char* amount = "amount";
inline constexpr const char* mode = "mode";
inline constexpr const char* q = "q";
inline constexpr const char* hpfFreq = "hpfFreq";
inline constexpr const char* hpfOn = "hpfOn";          // the FILTER switch (both edges)
inline constexpr const char* lpfFreq = "lpfFreq";      // at the very top = off
inline constexpr const char* oversampling = "oversampling";
inline constexpr const char* mix = "mix";
inline constexpr const char* delta = "delta";
inline constexpr const char* bypass = "bypass";
inline constexpr const char* moreColour = "moreColour";
inline constexpr const char* tapeModel = "tapeModel";
inline constexpr const char* tapeDrive = "tapeDrive";
// ADV: SUPPRESSION and HARMONICS follow AMOUNT in proportion (stored as that proportion),
// EQ is a fixed boost/cut of the processed band, and MORE COLOUR can run linear phase
inline constexpr const char* suppShare = "suppShare";
inline constexpr const char* harmShare = "harmShare";
inline constexpr const char* eqOn = "eqOn";
inline constexpr const char* eqDb = "eqDb";
inline constexpr const char* tapeLinear = "tapeLinear";
} // namespace ParamIDs

class UniqueVintageProcessor final : public juce::AudioProcessor,
                                      private juce::AsyncUpdater
{
public:
    UniqueVintageProcessor();
    ~UniqueVintageProcessor() override { cancelPendingUpdate(); }

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Unique Vintage Processor"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.2; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParam; }

    juce::AudioProcessorValueTreeState apvts;
    PresetManager presets;
    uvp::VintageEngine& getEngine() noexcept { return engine; }
    std::atomic<float> uiScale { 1.0f };

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    uvp::EngineParams currentEngineParams() const;

    /** The FILTER low-pass sits at the top of its range when it is off. */
    static constexpr float kLpfTopHz = 20000.0f;
    static bool lpfEngaged (float hz) noexcept { return hz < kLpfTopHz - 10.0f; }

    /** What SUPPRESSION / HARMONICS actually run at: AMOUNT times its ADV proportion, never past 11. */
    static float effectiveAmount (float amount, float share) noexcept { return std::min (11.0f, std::max (0.0f, amount * share)); }

private:
    void handleAsyncUpdate() override { setLatencySamples (reportedLatency.load()); }

    uvp::VintageEngine engine;
    juce::AudioProcessorParameter* bypassParam = nullptr;
    std::atomic<int> reportedLatency { 0 };   // TAPE PHASE changes the latency while playing

    std::atomic<float>* pInput = nullptr;  std::atomic<float>* pOutput = nullptr;
    std::atomic<float>* pAutoGain = nullptr; std::atomic<float>* pAmount = nullptr;
    std::atomic<float>* pMode = nullptr;   std::atomic<float>* pQ = nullptr;
    std::atomic<float>* pHpfFreq = nullptr; std::atomic<float>* pHpfOn = nullptr;
    std::atomic<float>* pLpfFreq = nullptr;
    std::atomic<float>* pOs = nullptr;     std::atomic<float>* pMix = nullptr;
    std::atomic<float>* pDelta = nullptr;  std::atomic<float>* pBypass = nullptr;
    std::atomic<float>* pMoreColour = nullptr; std::atomic<float>* pTapeModel = nullptr;
    std::atomic<float>* pTapeDrive = nullptr;
    std::atomic<float>* pSuppShare = nullptr; std::atomic<float>* pHarmShare = nullptr;
    std::atomic<float>* pEqOn = nullptr; std::atomic<float>* pEqDb = nullptr; std::atomic<float>* pTapeLinear = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (UniqueVintageProcessor)
};
