// Unique Vintage Processor — linear-phase EQ from a magnitude response
//
// Used by MORE COLOUR's LINEAR tape phase: each tape's playback response (head bump, roll-offs,
// head wear) as one linear-phase FIR with the same magnitude, so it no longer shifts phase.
// 8192 taps at 44.1/48 kHz (scaled with the rate) keep it within 0.35 dB of the tape curves down to
// 20 Hz. Uniformly partitioned FFT convolution; latency = one block + half the filter.
#pragma once

#include <juce_dsp/juce_dsp.h>
#include "DspCommon.h"

namespace uvp
{

class LinearPhaseEq
{
public:
    /** Room for numResponses responses (one per tape model), designed up front. */
    void prepare (double sampleRate, int numChannels, int numResponses);
    void reset();
    int getLatencySamples() const noexcept { return B + L / 2; }
    /** After this many samples of silence in, nothing is left inside: a response can be swapped cleanly. */
    int getFlushSamples() const noexcept { return L + 2 * B; }

    /** Builds response `index` from |H(f)| (f in Hz). Call after prepare, off the audio thread. */
    template <typename MagnitudeAtHz>
    void design (int index, MagnitudeAtHz magnitudeAt)
    {
        std::fill (designBuf.begin(), designBuf.end(), 0.0f);
        for (int k = 0; k <= L / 2; ++k)
            designBuf[(size_t) (2 * k)] = (float) magnitudeAt (std::max (1.0e-3, (double) k * fs / (double) L));
        finishDesign (std::max (0, std::min (numResponses - 1, index)));
    }
    void select (int index) noexcept { current = std::max (0, std::min (numResponses - 1, index)); }

    /** In place. */
    void process (float* const* ch, int numChannels, int numSamples) noexcept;

    /** The designed impulse response (tests). */
    std::vector<float> impulseResponse (int index) const;

private:
    void finishDesign (int index);
    void processBlock() noexcept;

    double fs = 48000.0;
    int L = 8192, B = 256, F = 512, P = 32, numCh = 2, numResponses = 1, current = 0;
    std::unique_ptr<juce::dsp::FFT> fftBlock, fftDesign;
    std::vector<float> designBuf, window, scratch, acc;
    std::vector<std::vector<float>> responses, taps;   // partition spectra / time-domain taps per response
    std::vector<std::vector<float>> fdl, inBuf, prevBlock, outBuf;
    int fdlPos = 0, pos = 0;
};

} // namespace uvp
