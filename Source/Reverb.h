// AetherVerb DSP core: stereo 8-line feedback delay network (FDN) reverb.
// No JUCE dependency, so it can be tested stand-alone.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

namespace av
{
constexpr float kTwoPi = 6.28318530717958f;

struct Params
{
    float mix        = 0.35f;   // 0..1
    float decaySec   = 6.0f;    // RT60 in seconds
    float preDelayMs = 20.0f;
    float size       = 1.0f;    // 0.5..2 (scales delay lengths)
    float diffusion  = 0.75f;   // 0..1
    float dampHz     = 6000.0f; // high-frequency damping inside the tail
    float lowCutHz   = 100.0f;  // high-pass on the wet signal
    float modDepth   = 0.4f;    // 0..1
    float modRate    = 0.5f;    // Hz
    float width      = 1.0f;    // 0..1.5
    bool  freeze     = false;
};

class Smoother
{
public:
    void init (float v, double sr, float seconds = 0.05f)
    {
        cur = v;
        a = 1.0f - std::exp (-1.0f / (seconds * (float) sr));
    }
    float next (float target) { cur += a * (target - cur); return cur; }
private:
    float cur = 0.0f, a = 0.001f;
};

class DelayLine
{
public:
    void prepare (int maxDelay)
    {
        int n = 1;
        while (n < maxDelay + 8) n <<= 1;
        buf.assign ((size_t) n, 0.0f);
        mask = n - 1;
        w = 0;
    }
    void clear() { std::fill (buf.begin(), buf.end(), 0.0f); }
    void push (float x) { buf[(size_t) w] = x; w = (w + 1) & mask; }
    // k = 0 is the most recently pushed sample
    float at (int k) const { return buf[(size_t) ((w - 1 - k) & mask)]; }

    float readLinear (float d) const
    {
        const int di = (int) d;
        const float f = d - (float) di;
        const float a = at (di), b = at (di + 1);
        return a + f * (b - a);
    }

    // 4-point Hermite; needs d >= 1
    float readCubic (float d) const
    {
        const int di = (int) d;
        const float f = d - (float) di;
        const float a = at (di + 2), b = at (di + 1), c = at (di), e = at (di - 1);
        const float t = 1.0f - f;
        const float c1 = 0.5f * (c - a);
        const float c2 = a - 2.5f * b + 2.0f * c - 0.5f * e;
        const float c3 = 0.5f * (e - a) + 1.5f * (b - c);
        return ((c3 * t + c2) * t + c1) * t + b;
    }
private:
    std::vector<float> buf;
    int mask = 0, w = 0;
};

class Allpass
{
public:
    void prepare (int d) { delay = std::max (1, d); buf.assign ((size_t) delay, 0.0f); pos = 0; }
    float process (float x, float g)
    {
        const float dl = buf[(size_t) pos];
        const float w = x + g * dl;
        const float y = dl - g * w;
        buf[(size_t) pos] = w;
        if (++pos >= delay) pos = 0;
        return y;
    }
private:
    std::vector<float> buf;
    int delay = 1, pos = 0;
};

class Reverb
{
public:
    static constexpr int N = 8;

    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        const float msToSamples = 0.001f * sr;
        for (int i = 0; i < N; ++i)
        {
            baseSamples[i] = kBaseMs[i] * msToSamples;
            lines[i].prepare ((int) (baseSamples[i] * 2.0f + 0.003f * sr + 16.0f));
            lp[i] = 0.0f;
            phase[i] = (float) i / (float) N;
        }
        const int pre = (int) (0.5f * sr) + 8;
        preL.prepare (pre);
        preR.prepare (pre);
        const float scale = sr / 44100.0f;
        for (int i = 0; i < 4; ++i)
        {
            apL[i].prepare ((int) ((float) kApL[i] * scale));
            apR[i].prepare ((int) ((float) kApR[i] * scale));
        }
        hpL = hpR = 0.0f;
        snap = true;
    }

    void reset()
    {
        for (auto& l : lines) l.clear();
        for (auto& v : lp) v = 0.0f;
        preL.clear(); preR.clear();
        hpL = hpR = 0.0f;
        prepare ((double) sr);
    }

    void setParams (const Params& p) { target = p; }

    void process (float* L, float* R, int n)
    {
        if (snap)
        {
            mixSm.init (target.mix, sr);       decaySm.init (target.decaySec, sr);
            sizeSm.init (target.size, sr);     preSm.init (target.preDelayMs, sr);
            dampSm.init (hzToCoef (target.dampHz), sr);
            frzSm.init (target.freeze ? 1.0f : 0.0f, sr);
            depthSm.init (target.modDepth, sr); diffSm.init (target.diffusion, sr);
            widthSm.init (target.width, sr);
            snap = false;
        }

        const float dampTarget = hzToCoef (target.dampHz);
        const float hpA        = hzToCoef (std::max (10.0f, target.lowCutHz));
        const float frzTarget  = target.freeze ? 1.0f : 0.0f;
        const float modMax     = 0.0025f * sr;
        float phaseInc[N];
        for (int i = 0; i < N; ++i) phaseInc[i] = target.modRate * kRateMul[i] / sr;

        for (int s = 0; s < n; ++s)
        {
            const float mix    = mixSm.next (target.mix);
            const float decay  = std::max (0.05f, decaySm.next (target.decaySec));
            const float size   = sizeSm.next (target.size);
            const float preSmp = std::min (preSm.next (target.preDelayMs) * 0.001f * sr, 0.5f * sr);
            const float damp0  = dampSm.next (dampTarget);
            const float frz    = frzSm.next (frzTarget);
            const float depth  = depthSm.next (target.modDepth) * modMax;
            const float diffG  = 0.75f * diffSm.next (target.diffusion);
            const float width  = widthSm.next (target.width);
            const float damp   = damp0 + (1.0f - damp0) * frz;

            const float dryL = L[s], dryR = R[s];
            const float inScale = 1.0f - frz;

            // pre-delay, then input diffusion
            preL.push (dryL * inScale);
            preR.push (dryR * inScale);
            float xl = preL.readLinear (preSmp);
            float xr = preR.readLinear (preSmp);
            for (int i = 0; i < 4; ++i)
            {
                xl = apL[i].process (xl, diffG);
                xr = apR[i].process (xr, diffG);
            }

            // read the FDN lines, damp, apply RT60 gain
            float d[N];
            const float k = -6.9077553f / (decay * sr); // ln(1/1000) / (RT60 * sr)
            for (int i = 0; i < N; ++i)
            {
                const float D = baseSamples[i] * size;
                const float m = depth * std::sin (kTwoPi * phase[i]);
                phase[i] += phaseInc[i];
                if (phase[i] >= 1.0f) phase[i] -= 1.0f;

                const float v = lines[i].readCubic (D - 1.0f + m);
                lp[i] += damp * (v - lp[i]);
                float g = std::exp (k * D);
                g += (1.0f - g) * frz;
                d[i] = lp[i] * g;
            }

            // stereo taps (orthogonal sign patterns)
            float wl = 0.0f, wr = 0.0f;
            for (int i = 0; i < N; ++i)
            {
                wl += kTapL[i] * d[i];
                wr += kTapR[i] * d[i];
            }
            wl *= kOutGain;
            wr *= kOutGain;

            // Hadamard feedback matrix (orthogonal, lossless)
            float t[N];
            for (int i = 0; i < N; ++i) t[i] = d[i];
            for (int len = 1; len < N; len <<= 1)
                for (int i = 0; i < N; i += len * 2)
                    for (int j = i; j < i + len; ++j)
                    {
                        const float a = t[j], b = t[j + len];
                        t[j] = a + b;
                        t[j + len] = a - b;
                    }
            for (int i = 0; i < N; ++i)
            {
                const float x    = (i & 1) ? xr : xl;
                const float sign = (i & 2) ? -1.0f : 1.0f;
                lines[i].push (0.5f * sign * x + t[i] * 0.35355339f);
            }

            // wet low-cut and width
            hpL += hpA * (wl - hpL); wl -= hpL;
            hpR += hpA * (wr - hpR); wr -= hpR;
            const float M = 0.5f * (wl + wr), S = 0.5f * (wl - wr) * width;
            wl = M + S;
            wr = M - S;

            const float wetG = std::sin (mix * 1.57079633f);
            const float dryG = std::cos (mix * 1.57079633f);
            L[s] = dryL * dryG + wl * wetG;
            R[s] = dryR * dryG + wr * wetG;
        }
    }

private:
    float hzToCoef (float hz) const
    {
        hz = std::min (hz, 0.45f * sr);
        return 1.0f - std::exp (-kTwoPi * hz / sr);
    }

    static constexpr float kBaseMs[N]  = { 31.1f, 38.9f, 47.3f, 53.9f, 61.7f, 71.3f, 83.9f, 97.1f };
    static constexpr float kRateMul[N] = { 1.00f, 1.13f, 0.87f, 1.29f, 0.79f, 1.41f, 0.93f, 1.07f };
    static constexpr int   kApL[4]     = { 142, 107, 379, 277 };
    static constexpr int   kApR[4]     = { 149, 113, 367, 263 };
    static constexpr float kTapL[N]    = { 1, -1, 1, -1, 1, -1, 1, -1 };
    static constexpr float kTapR[N]    = { 1, 1, -1, -1, 1, 1, -1, -1 };
    static constexpr float kOutGain    = 0.6f;

    float sr = 44100.0f;
    bool snap = true;
    Params target;
    DelayLine lines[N], preL, preR;
    Allpass apL[4], apR[4];
    float baseSamples[N] {}, lp[N] {}, phase[N] {};
    float hpL = 0.0f, hpR = 0.0f;
    Smoother mixSm, decaySm, sizeSm, preSm, dampSm, frzSm, depthSm, diffSm, widthSm;
};
} // namespace av
