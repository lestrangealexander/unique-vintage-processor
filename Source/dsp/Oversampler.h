// Unique Vintage Processor — oversampler for the saturation stages
#pragma once

#include <juce_dsp/juce_dsp.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <vector>

namespace uvp
{

/** Delays by kTaps / 2 - 1 + frac samples with a Kaiser-windowed sinc. Linear phase and flat to
    0.44 fs (within 0.002 dB / 0.005 degrees), so it can round a fractional latency up to a whole
    number of samples without the top-octave phase shift of the allpass JUCE uses for that. */
class FracDelay
{
public:
    static constexpr int kTaps = 48;
    static constexpr int kWhole = kTaps / 2 - 1;

    void prepare (int numChannels, double frac)
    {
        frac = std::max (0.0, std::min (0.999999, frac));
        const double d = kWhole + frac, half = kTaps * 0.5, beta = 8.0;
        auto i0 = [] (double x) { double s = 1.0, t = 1.0; for (int k = 1; k < 30; ++k) { t *= (x / (2.0 * k)) * (x / (2.0 * k)); s += t; } return s; };
        double sum = 0.0;
        for (int n = 0; n < kTaps; ++n)
        {
            const double t = n - d;
            const double sinc = std::abs (t) < 1.0e-12 ? 1.0 : std::sin (juce::MathConstants<double>::pi * t) / (juce::MathConstants<double>::pi * t);
            const double u = t / half;
            const double w = i0 (beta * std::sqrt (std::max (0.0, 1.0 - u * u))) / i0 (beta);
            taps[(size_t) n] = sinc * w;
            sum += taps[(size_t) n];
        }
        for (auto& v : taps) v /= sum;
        // taps[k] weights the sample k steps back (the history below is read newest first)
        history.assign ((size_t) std::max (1, numChannels), std::vector<float> ((size_t) (2 * kTaps), 0.0f));
        pos = 0;
    }

    void reset()
    {
        for (auto& h : history) std::fill (h.begin(), h.end(), 0.0f);
        pos = 0;
    }

    void process (juce::dsp::AudioBlock<float>& block) noexcept
    {
        const int nCh = std::min ((int) block.getNumChannels(), (int) history.size());
        const int n = (int) block.getNumSamples();
        int p = pos;
        for (int c = 0; c < nCh; ++c)
        {
            float* x = block.getChannelPointer ((size_t) c);
            auto& h = history[(size_t) c];
            p = pos;
            for (int i = 0; i < n; ++i)
            {
                // the history is stored twice so a window of kTaps samples is always contiguous
                p = (p == 0 ? kTaps : p) - 1;
                h[(size_t) p] = h[(size_t) (p + kTaps)] = x[i];
                const float* hp = h.data() + p;
                double acc = 0.0;
                for (int k = 0; k < kTaps; ++k) acc += (double) taps[(size_t) k] * hp[k];
                x[i] = (float) acc;
            }
        }
        pos = p;
    }

private:
    std::array<double, kTaps> taps {};
    std::vector<std::vector<float>> history;
    int pos = 0;
};

/** JUCE's "maximum quality" preset gives the first 2x stage a -75 dB stopband and each further
    stage 10 dB less (-45 dB for the last stage at 16x). That is fine for gentle saturation, but
    the slowly decaying harmonics of hysteresis and clipping then fold back into the audio band.
    Here every stage gets a -110 dB stopband. Stages above the first only have to keep the audio
    band clean (images and folds that would land below ~22 kHz), so their transition bands can
    be very wide and their filters stay short: it costs less CPU than the preset at 8x and 16x.

    The halfband filters are linear phase; their total delay is rounded up to whole samples by
    FracDelay (not JUCE's allpass), so the whole path is linear phase. */
class Oversampler
{
public:
    Oversampler (size_t numChannels, int numStages, double baseRate)
    {
        using OS = juce::dsp::Oversampling<float>;
        os = std::make_unique<OS> (numChannels);
        if (numStages <= 0)
            os->addDummyOversamplingStage();
        const double band = std::min (0.4535 * baseRate, 24000.0);
        for (int n = 0; n < numStages; ++n)
        {
            double tw = 0.06;
            if (n > 0)
            {
                const double rate = baseRate * std::pow (2.0, (double) (n + 1)); // rate the stage's filter runs at
                tw = std::clamp (2.0 * (0.25 - band / rate) - 0.01, 0.06, 0.42);
            }
            os->addOversamplingStage (OS::filterHalfBandFIREquiripple, (float) tw, -110.0f, (float) tw, -110.0f);
        }
        os->setUsingIntegerLatency (false);
        const double l = (double) os->getLatencyInSamples();
        const double whole = std::ceil (l - 1.0e-9);
        frac.prepare ((int) numChannels, whole - l);
        latency = (int) whole + FracDelay::kWhole;
    }

    void initProcessing (size_t maxBlock) { os->initProcessing (maxBlock); }
    void reset() { os->reset(); frac.reset(); }
    int getLatencyInSamples() const noexcept { return latency; }

    juce::dsp::AudioBlock<float> processSamplesUp (const juce::dsp::AudioBlock<const float>& in) noexcept { return os->processSamplesUp (in); }

    void processSamplesDown (juce::dsp::AudioBlock<float>& out) noexcept
    {
        os->processSamplesDown (out);
        frac.process (out);
    }

private:
    std::unique_ptr<juce::dsp::Oversampling<float>> os;
    FracDelay frac;
    int latency = 0;
};

inline std::unique_ptr<Oversampler> makeOversampler (size_t numChannels, int numStages, double baseRate)
{
    return std::make_unique<Oversampler> (numChannels, numStages, baseRate);
}

} // namespace uvp
