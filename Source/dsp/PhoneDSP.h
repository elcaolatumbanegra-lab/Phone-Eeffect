// Motor DSP de C Phone Effect. C++17 puro (sin JUCE) para poder probarlo aislado.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace cpe {

enum ParamIndex { Gain, Tone, Character, Intensity, Mix, LowCut, HighCut, Volume,
                  Saturation, Distortion, Compression, Noise, NumParams };

struct Params {
    // dB, -12..12, %, %, %, Hz, Hz, dB, %, %, %, %
    float v[NumParams] { 0.f, 0.f, 25.f, 90.f, 100.f, 300.f, 3400.f, 0.f, 20.f, 0.f, 25.f, 0.f };
};

struct Biquad {
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    float z1[2] {}, z2[2] {};
    void reset() { for (int c = 0; c < 2; ++c) z1[c] = z2[c] = 0.f; }
    float tick (float x, int c) {
        const float y = b0 * x + z1[c];
        z1[c] = b1 * x - a1 * y + z2[c];
        z2[c] = b2 * x - a2 * y;
        return y;
    }
    void set (double B0, double B1, double B2, double A0, double A1, double A2) {
        b0 = float (B0 / A0); b1 = float (B1 / A0); b2 = float (B2 / A0);
        a1 = float (A1 / A0); a2 = float (A2 / A0);
    }
    // Fórmulas del "Audio EQ Cookbook" (R. Bristow-Johnson)
    void highPass (double sr, double f, double q) {
        const double w = 6.283185307179586 * f / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void lowPass (double sr, double f, double q) {
        const double w = 6.283185307179586 * f / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void peak (double sr, double f, double q, double db) {
        const double w = 6.283185307179586 * f / sr, c = std::cos (w), al = std::sin (w) / (2 * q);
        const double A = std::pow (10.0, db / 40.0);
        set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }
    void shelf (double sr, double f, double db, bool high) {
        const double w = 6.283185307179586 * f / sr, c = std::cos (w), s = high ? -1.0 : 1.0;
        const double A = std::pow (10.0, db / 40.0);
        const double k = 2 * std::sqrt (A) * std::sin (w) / std::sqrt (2.0);
        set (A * ((A + 1) - s * (A - 1) * c + k), s * 2 * A * ((A - 1) - s * (A + 1) * c),
             A * ((A + 1) - s * (A - 1) * c - k), (A + 1) + s * (A - 1) * c + k,
             s * -2 * ((A - 1) + s * (A + 1) * c), (A + 1) + s * (A - 1) * c - k);
    }
};

class PhoneDSP {
public:
    void prepare (double sampleRate) {
        sr = sampleRate > 1000.0 ? sampleRate : 44100.0;
        sampleCoef = float (1.0 - std::exp (-1.0 / (0.02 * sr)));
        blockCoef  = float (1.0 - std::exp (-double (kControl) / (0.03 * sr)));
        attack  = float (1.0 - std::exp (-1.0 / (0.004 * sr)));
        release = float (1.0 - std::exp (-1.0 / (0.120 * sr)));
        reset();
    }
    void reset() {
        for (auto* f : { &hp1, &hp2, &lp1, &lp2, &body, &presence, &lowShelf, &highShelf }) f->reset();
        env = 0.f; counter = 0; seed = 0x12345678u; first = true;
    }

    // Procesa en el sitio. Sin memoria dinámica, sin bloqueos.
    void process (float* const* ch, int numChannels, int numSamples, const Params& target) {
        const int nc = std::min (numChannels, 2);
        if (nc <= 0 || numSamples <= 0) return;
        if (first) {
            cur = target; first = false;
            gain = dbToGain (cur.v[Gain]); vol = dbToGain (cur.v[Volume]); mix = cur.v[Mix] * 0.01f;
            update();
        }
        const float tGain = dbToGain (target.v[Gain]), tVol = dbToGain (target.v[Volume]);
        const float tMix = target.v[Mix] * 0.01f;

        for (int n = 0; n < numSamples; ++n) {
            if (++counter >= kControl) {
                counter = 0;
                for (int p = 0; p < NumParams; ++p) cur.v[p] += blockCoef * (target.v[p] - cur.v[p]);
                update();
            }
            gain += sampleCoef * (tGain - gain);
            vol  += sampleCoef * (tVol - vol);
            mix  += sampleCoef * (tMix - mix);

            float dry[2] {}, wet[2] {}, level = 0.f;
            for (int c = 0; c < nc; ++c) {
                float x = ch[c][n];
                if (! std::isfinite (x)) x = 0.f;
                dry[c] = x;
                wet[c] = body.tick (hp2.tick (hp1.tick (x * gain, c), c), c);
                wet[c] = presence.tick (wet[c], c);
                level = std::max (level, std::abs (wet[c]));
            }
            env += (level > env ? attack : release) * (level - env);

            // Compresor enlazado entre canales (umbral -24 dB)
            float cg = 1.f;
            if (comp > 0.f) {
                const float over = std::max (env, 0.063f) / 0.063f;
                cg = std::pow (over, -0.75f * comp) * (1.f + 1.2f * comp);
            }
            // Ruido que sigue a la voz: el silencio permanece en silencio
            float hiss = 0.f;
            if (noise > 0.f) {
                seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
                const float white = float (seed) * (2.f / 4294967295.f) - 1.f;
                const float crackle = (seed % 4001u) == 0u ? white * 4.f : 0.f;
                hiss = (white + crackle) * noise * 0.12f * std::min (1.f, env * 8.f);
            }
            for (int c = 0; c < nc; ++c) {
                float y = wet[c] * cg;
                if (sat > 0.f)  y += sat * (std::tanh (drive * y) * satNorm - y);
                if (dist > 0.f) y += dist * (std::max (-0.5f, std::min (0.5f, y * distDrive)) * distNorm - y);
                y = highShelf.tick (lowShelf.tick (y + hiss, c), c);
                y = lp2.tick (lp1.tick (y, c), c);
                ch[c][n] = limit ((dry[c] * (1.f - mix) + y * mix) * vol);
            }
        }
    }

private:
    static constexpr int kControl = 16;
    static float dbToGain (float db) { return std::pow (10.f, db / 20.f); }
    static float limit (float x) {      // transparente hasta 0.9; nunca supera 1.0
        const float a = std::abs (x);
        if (a <= 0.9f) return x;
        return std::copysign (0.9f + 0.099f * std::tanh ((a - 0.9f) / 0.099f), x);
    }
    void update() {
        const double nyq = 0.45 * sr;
        const float i = cur.v[Intensity] * 0.01f, r = cur.v[Character] * 0.01f;
        // Intensidad interpola (en escala logarítmica) entre banda abierta y los cortes elegidos
        const double lo = 10.0 * std::pow (std::max (20.f, cur.v[LowCut]) / 10.0, double (i));
        const double hiT = std::min (double (cur.v[HighCut]), nyq), open = std::min (20000.0, nyq);
        const double hi = open * std::pow (hiT / open, double (i));
        hp1.highPass (sr, lo, 0.5412); hp2.highPass (sr, lo, 0.5412 + 0.7654 * i);
        lp1.lowPass  (sr, hi, 0.5412); lp2.lowPass  (sr, hi, 0.5412 + 0.7654 * i);
        // Teléfono (r=0): resonancia estrecha de auricular. Radio (r=1): cuerpo y presencia.
        body.peak     (sr, std::min (1800.0 * std::pow (0.25, double (r)), nyq), 1.6 - 0.9 * r, i * (7.0 - 3.0 * r));
        presence.peak (sr, std::min (2600.0 + 900.0 * r, nyq), 2.2 - 1.2 * r, i * (2.0 + 4.0 * r));
        lowShelf.shelf  (sr, std::min (500.0, nyq), -0.6 * cur.v[Tone], false);
        highShelf.shelf (sr, std::min (1800.0, nyq), 0.8 * cur.v[Tone], true);

        sat = std::min (1.f, cur.v[Saturation] * 0.01f * (0.3f + i));
        dist = std::min (1.f, cur.v[Distortion] * 0.01f * (0.3f + i));
        comp = cur.v[Compression] * 0.01f * i;
        noise = cur.v[Noise] * 0.01f * i;
        // Evita que colas de suavizado minúsculas generen números denormales
        if (sat < 1e-5f) sat = 0.f;
        if (dist < 1e-5f) dist = 0.f;
        if (comp < 1e-5f) comp = 0.f;
        if (noise < 1e-5f) noise = 0.f;
        drive = 1.f + 7.f * sat;          satNorm = std::pow (drive, -0.8f);
        distDrive = 1.f + 12.f * dist;    distNorm = std::pow (distDrive, -0.6f) * 1.4f;
    }

    double sr = 44100.0;
    Params cur;
    Biquad hp1, hp2, lp1, lp2, body, presence, lowShelf, highShelf;
    float sampleCoef = 0, blockCoef = 0, attack = 0, release = 0;
    float gain = 1, vol = 1, mix = 1, env = 0;
    float sat = 0, dist = 0, comp = 0, noise = 0, drive = 1, satNorm = 1, distDrive = 1, distNorm = 1;
    int counter = 0;
    std::uint32_t seed = 0x12345678u;
    bool first = true;
};

} // namespace cpe
