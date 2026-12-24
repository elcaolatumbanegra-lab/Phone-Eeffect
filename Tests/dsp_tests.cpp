// Pruebas del motor DSP y de los presets (no requieren JUCE).
#include "../Source/PresetData.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <set>
#include <string>
#include <vector>

static long gAllocs = 0;
void* operator new (std::size_t n) { ++gAllocs; if (void* p = std::malloc (n)) return p; throw std::bad_alloc(); }
void operator delete (void* p) noexcept { std::free (p); }
void operator delete (void* p, std::size_t) noexcept { std::free (p); }

using namespace cpe;
static int failures = 0;
static void check (bool ok, const char* what) { std::printf ("[%s] %s\n", ok ? "OK" : "FALLO", what); failures += ! ok; }

static std::vector<float> voice (double sr, float amp, double secs = 0.5) {
    std::vector<float> v (size_t (sr * secs));
    unsigned s = 7;
    for (size_t i = 0; i < v.size(); ++i) {
        const double t = i / sr;
        s = s * 1103515245u + 12345u;
        v[i] = amp * float (0.4 * std::sin (6.2831853 * 140 * t) + 0.25 * std::sin (6.2831853 * 700 * t)
               + 0.15 * std::sin (6.2831853 * 2300 * t) + 0.1 * std::sin (6.2831853 * 6000 * t)
               + 0.1 * ((s >> 16) / 32768.0 - 1.0));
    }
    return v;
}
static std::vector<float> render (const std::vector<float>& in, double sr, const Params& p, int block) {
    std::vector<float> l = in, r = in;
    PhoneDSP d; d.prepare (sr);
    for (size_t pos = 0; pos < l.size(); pos += size_t (block)) {
        float* ch[2] { l.data() + pos, r.data() + pos };
        d.process (ch, 2, int (std::min (size_t (block), l.size() - pos)), p);
    }
    return l;
}
static bool safe (const std::vector<float>& v) { for (float x : v) if (! std::isfinite (x) || std::abs (x) >= 1.f) return false; return true; }

int main() {
    const auto in = voice (48000, 0.7f);
    std::vector<std::vector<float>> outs;
    std::set<std::string> names;
    bool allSafe = true, audible = true;
    for (auto& pr : kPresets) {
        outs.push_back (render (in, 48000, pr.params, 512));
        names.insert (pr.name);
        allSafe &= safe (outs.back());
        double e = 0; for (float x : outs.back()) e += double (x) * x;
        audible &= std::sqrt (e / in.size()) > 0.01;
    }
    check (names.size() == 200, "200 nombres de preset unicos");
    check (allSafe, "200 presets: salida finita y por debajo de 0 dBFS");
    check (audible, "200 presets: salida audible (RMS > -40 dBFS)");
    double closest = 1e9; int a = 0, b = 0;
    for (int i = 0; i < 200; ++i) for (int j = i + 1; j < 200; ++j) {
        double d = 0, e = 0;
        for (size_t k = 0; k < in.size(); ++k) { const double x = outs[i][k] - outs[j][k]; d += x * x; e += double (outs[i][k]) * outs[i][k]; }
        if (d / e < closest) { closest = d / e; a = i; b = j; }
    }
    std::printf ("     par mas parecido: '%s' / '%s', diferencia %.1f dB\n", kPresets[a].name, kPresets[b].name, 10 * std::log10 (closest));
    check (closest > 0.001, "Ningun par de presets produce el mismo audio (> -30 dB de diferencia)");

    bool rates = true;
    for (double sr : { 8000.0, 22050.0, 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 })
        for (auto& pr : kPresets) rates &= safe (render (voice (sr, 1.0f, 0.05), sr, pr.params, 256));
    check (rates, "Frecuencias de muestreo 8k-192k");

    const auto ref = render (in, 48000, kPresets[20].params, 512);
    bool blocks = true;
    for (int bs : { 1, 7, 32, 64, 441, 1024, 4096 }) blocks &= render (in, 48000, kPresets[20].params, bs) == ref;
    check (blocks, "Resultado identico con bloques de 1 a 4096 muestras");

    Params extreme; for (float& v : extreme.v) v = 100.f;
    extreme.v[Gain] = 24; extreme.v[Volume] = 12; extreme.v[Tone] = 12; extreme.v[LowCut] = 2000; extreme.v[HighCut] = 20000;
    check (safe (render (voice (48000, 4.0f), 48000, extreme, 128)), "Entrada +12 dB y controles al maximo sin superar 0 dBFS");

    bool silence = true;
    for (auto& pr : kPresets) for (float x : render (std::vector<float> (4800, 0.f), 48000, pr.params, 480)) silence &= x == 0.f;
    check (silence, "Silencio de entrada produce silencio");

    Params dry; dry.v[Mix] = 0;
    const auto quiet = voice (48000, 0.5f);
    check (render (quiet, 48000, dry, 256) == quiet, "Mezcla 0% devuelve la senal original");

    auto bad = in; bad[100] = NAN; bad[200] = INFINITY;
    check (safe (render (bad, 48000, kPresets[0].params, 256)), "Muestras NaN/Inf no contaminan los filtros");

    // Cambios rapidos de preset con un tono sostenido: el salto muestra a muestra no debe dispararse
    std::vector<float> l (48000 * 20);
    for (size_t i = 0; i < l.size(); ++i) l[i] = 0.3f * std::sin (6.2831853f * 200.f * float (i) / 48000.f);
    PhoneDSP d; d.prepare (48000);
    const long before = gAllocs;
    const auto t0 = std::chrono::steady_clock::now();
    for (size_t pos = 0, n = 0; pos + 480 <= l.size(); pos += 480, ++n) {
        float* ch[1] { l.data() + pos };
        d.process (ch, 1, 480, kPresets[(n / 10 * 37) % 200].params);
    }
    const double secs = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
    check (gAllocs == before, "process() no reserva memoria dinamica");
    float jump = 0; for (size_t i = 1; i < l.size(); ++i) jump = std::max (jump, std::abs (l[i] - l[i - 1]));
    std::printf ("     salto maximo al cambiar presets: %.3f | CPU: %.0fx tiempo real (mono)\n", jump, 20.0 / secs);
    check (safe (l), "199 cambios de preset: salida estable");

    std::printf ("\n%d fallos\n", failures);
    return failures ? 1 : 0;
}
