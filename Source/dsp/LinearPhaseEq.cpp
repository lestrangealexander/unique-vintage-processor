// Unique Vintage Processor — linear-phase EQ from a magnitude response
#include "LinearPhaseEq.h"

namespace uvp
{

void LinearPhaseEq::prepare (double sampleRate, int numChannels, int numResp)
{
    fs = sampleRate;
    numCh = std::max (1, std::min (2, numChannels));
    numResponses = std::max (1, numResp);
    int rateFactor = 1;
    while (fs / rateFactor > 64000.0) rateFactor <<= 1;
    L = 8192 * rateFactor;   // ~170 ms of filter at any rate
    B = 256 * rateFactor;
    F = 2 * B;
    P = L / B;

    int orderB = 0; while ((1 << orderB) < F) ++orderB;
    int orderL = 0; while ((1 << orderL) < L) ++orderL;
    fftBlock = std::make_unique<juce::dsp::FFT> (orderB);
    fftDesign = std::make_unique<juce::dsp::FFT> (orderL);

    designBuf.assign ((size_t) (2 * L), 0.0f);
    scratch.assign ((size_t) (2 * F), 0.0f);
    acc.assign ((size_t) (2 * F), 0.0f);
    responses.assign ((size_t) numResponses, std::vector<float> ((size_t) (P * 2 * F), 0.0f));
    taps.assign ((size_t) numResponses, std::vector<float> ((size_t) L, 0.0f));
    window.resize ((size_t) L);
    const double beta = 6.0;
    auto i0 = [] (double x) { double s = 1.0, t = 1.0; for (int k = 1; k < 60; ++k) { t *= (x / (2.0 * k)) * (x / (2.0 * k)); s += t; } return s; };
    for (int n = 0; n < L; ++n) // Kaiser, symmetric about L/2
    {
        const double u = ((double) n - 0.5 * L) / (0.5 * L);
        window[(size_t) n] = (float) (i0 (beta * std::sqrt (std::max (0.0, 1.0 - u * u))) / i0 (beta));
    }
    window[0] = 0.0f; // no partner for tap 0: leaving it out keeps the filter exactly symmetric
    fdl.assign ((size_t) numCh, std::vector<float> ((size_t) (P * 2 * F), 0.0f));
    inBuf.assign ((size_t) numCh, std::vector<float> ((size_t) B, 0.0f));
    prevBlock.assign ((size_t) numCh, std::vector<float> ((size_t) B, 0.0f));
    outBuf.assign ((size_t) numCh, std::vector<float> ((size_t) B, 0.0f));
    for (int r = 0; r < numResponses; ++r)
        design (r, [] (double) { return 1.0; }); // a plain delay until a real response is designed
    current = 0;
    reset();
}

void LinearPhaseEq::reset()
{
    for (auto* set : { &fdl, &inBuf, &prevBlock, &outBuf })
        for (auto& v : *set) std::fill (v.begin(), v.end(), 0.0f);
    fdlPos = 0;
    pos = 0;
}

void LinearPhaseEq::finishDesign (int index)
{
    fftDesign->performRealOnlyInverseTransform (designBuf.data()); // zero-phase (circular), scaled 1/L
    auto& h = taps[(size_t) index];
    for (int n = 0; n < L; ++n)                                     // centre at L/2 and window
        h[(size_t) n] = designBuf[(size_t) ((n - L / 2 + L) % L)] * window[(size_t) n];
    auto& spectra = responses[(size_t) index];
    for (int p = 0; p < P; ++p)
    {
        std::fill (scratch.begin(), scratch.end(), 0.0f);
        std::copy (h.begin() + p * B, h.begin() + (p + 1) * B, scratch.begin());
        fftBlock->performRealOnlyForwardTransform (scratch.data(), true);
        std::copy (scratch.begin(), scratch.begin() + 2 * F, spectra.begin() + (long) (p * 2 * F));
    }
}

std::vector<float> LinearPhaseEq::impulseResponse (int index) const
{
    return taps[(size_t) std::max (0, std::min (numResponses - 1, index))];
}

void LinearPhaseEq::processBlock() noexcept
{
    fdlPos = (fdlPos + 1) % P;
    const int nb = B + 1;
    const float* H = responses[(size_t) current].data();
    for (int c = 0; c < numCh; ++c)
    {
        float* X = fdl[(size_t) c].data() + (size_t) (fdlPos * 2 * F);
        std::fill (X, X + 2 * F, 0.0f);
        std::copy (prevBlock[(size_t) c].begin(), prevBlock[(size_t) c].end(), X);
        std::copy (inBuf[(size_t) c].begin(), inBuf[(size_t) c].end(), X + B);
        fftBlock->performRealOnlyForwardTransform (X, true);
        std::copy (inBuf[(size_t) c].begin(), inBuf[(size_t) c].end(), prevBlock[(size_t) c].begin());

        std::fill (acc.begin(), acc.end(), 0.0f);
        float* a = acc.data();
        for (int p = 0; p < P; ++p)
        {
            const float* Xp = fdl[(size_t) c].data() + (size_t) (((fdlPos - p + P) % P) * 2 * F);
            const float* Hp = H + (size_t) (p * 2 * F);
            for (int k = 0; k < nb; ++k)
            {
                const float xr = Xp[2 * k], xi = Xp[2 * k + 1], hr = Hp[2 * k], hi = Hp[2 * k + 1];
                a[2 * k] += xr * hr - xi * hi;
                a[2 * k + 1] += xr * hi + xi * hr;
            }
        }
        fftBlock->performRealOnlyInverseTransform (a);
        std::copy (acc.begin() + B, acc.begin() + 2 * B, outBuf[(size_t) c].begin());
    }
}

void LinearPhaseEq::process (float* const* ch, int nCh, int numSamples) noexcept
{
    nCh = std::min (nCh, numCh);
    for (int i = 0; i < numSamples; ++i)
    {
        for (int c = 0; c < nCh; ++c)
        {
            inBuf[(size_t) c][(size_t) pos] = ch[c][i];
            ch[c][i] = outBuf[(size_t) c][(size_t) pos];
        }
        if (++pos == B)
        {
            pos = 0;
            processBlock();
        }
    }
}

} // namespace uvp
