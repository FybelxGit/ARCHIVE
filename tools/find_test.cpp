// Digs up finds without a host: no NaN, never silent, never over, in tune, and the decay does something.
//   find_test [count]          find_test --wav DIR seed source decay
#include <chrono>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include "../Source/dsp/Engine.h"
using namespace archive;
static void wav (const std::string& path, const std::vector<float>& L, const std::vector<float>& R, int sr)
{
    FILE* f = std::fopen (path.c_str(), "wb"); if (! f) return; auto u32 = [f] (uint32_t v) { std::fwrite (&v, 4, 1, f); }; auto u16 = [f] (uint16_t v) { std::fwrite (&v, 2, 1, f); }; const uint32_t n = (uint32_t) L.size() * 4;
    std::fwrite ("RIFF", 1, 4, f); u32 (36 + n); std::fwrite ("WAVEfmt ", 1, 8, f); u32 (16); u16 (1); u16 (2); u32 ((uint32_t) sr); u32 ((uint32_t) sr * 4); u16 (4); u16 (16); std::fwrite ("data", 1, 4, f); u32 (n);
    for (size_t i = 0; i < L.size(); ++i) { u16 ((uint16_t) (int16_t) (std::clamp (L[i], -1.0f, 1.0f) * 32767)); u16 ((uint16_t) (int16_t) (std::clamp (R[i], -1.0f, 1.0f) * 32767)); } std::fclose (f);
}
int main (int argc, char** argv)
{
    const int sr = 48000; int bad = 0; const Ages all { 1, .42f, .55f, .30f, .22f, .48f, .35f, .60f, 1 };
    auto play = [&] (FindPtr f, Ages a, double sec, double* cpu, std::vector<float>& L, std::vector<float>& R) { Engine e; e.prepare (sr); e.setFind (f); e.ages = a; const int N = (int) (sec * sr); L.assign ((size_t) N, 0); R = L; const auto t0 = std::chrono::steady_clock::now(); e.noteOn (60, 1); for (int i = 0; i < N; i += 256) e.render (L.data() + i, R.data() + i, std::min (256, N - i)); if (cpu) *cpu = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / sec * 100; };
    auto rms = [] (const std::vector<float>& x, size_t a, size_t b) { double s = 0; for (size_t i = a; i < b; ++i) s += x[i] * x[i]; return 10 * std::log10 (s / (double) (b - a) + 1e-12); };
    if (argc > 5 && ! std::strcmp (argv[1], "--wav")) { Spec s; s.seed = std::atoi (argv[3]); s.source = std::atoi (argv[4]); auto f = makeFind (s, sr); Ages a = all; a.decay = (float) std::atof (argv[5]); std::vector<float> L, R; play (f, a, (double) f->len / sr, nullptr, L, R); wav (std::string (argv[2]) + "/" + argv[3] + "_" + argv[4] + "_" + argv[5] + ".wav", L, R, sr); return 0; }
    const int count = argc > 1 ? std::atoi (argv[1]) : 60; double slow = 0, cpuMax = 0;
    for (int k = 0; k < count; ++k)
    {
        Spec s; s.seed = k == 0 ? 417 : (k * 1931 + 11) % 10000; s.source = k % kSources; s.bars = k % 7 == 3 ? 4 : 8; const auto t0 = std::chrono::steady_clock::now(); auto f = makeFind (s, sr); const double ms = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() * 1000; slow = std::max (slow, ms);
        auto again = compose (s); bool same = again.notes.size() == f->score.notes.size(); static const int sc[3] { 0b010110101101, 0b011010101101, 0b010110101011 }; int out = 0; for (auto& n : f->score.notes) if (! (sc[f->score.mode] >> (((int) std::lround (n.pitch) - f->score.key) % 12 + 12) % 12 & 1)) ++out;
        std::vector<float> L, R, C, D; double cpu; Ages a = all; a.decay = 0; play (f, a, 6, nullptr, C, D); a.decay = 0.9f; play (f, a, 6, &cpu, L, R); cpuMax = std::max (cpuMax, cpu); float pk = 0; bool nan = false; for (size_t i = 0; i < L.size(); ++i) for (float v : { L[i], R[i], C[i], D[i] }) { if (! std::isfinite (v)) nan = true; pk = std::max (pk, std::abs (v)); }
        double diff = 0, ref = 0; for (size_t i = 0; i < L.size(); ++i) { diff += (L[i] - C[i]) * (L[i] - C[i]); ref += C[i] * C[i]; } const double r0 = rms (C, 0, C.size()), r1 = rms (L, 0, L.size()), rel = 10 * std::log10 (diff / (ref + 1e-12) + 1e-12);
        const float seam = std::abs (f->L[0] - f->L[(size_t) f->len - 1]); const bool b = nan || pk > 0.95f || r0 < -34 || r1 < -40 || rel < -12 || ! same || out > (int) f->score.notes.size() / 5 || seam > 0.12f; bad += b;
        const auto t = titleOf (s.seed, s.source); std::printf ("%04d %-9s %-20s %-13s %3.0f bpm %d bars  %5.1f dB -> %5.1f dB  peak %.2f  dig %4.0f ms  cpu %.1f %%  out %d/%zu%s\n", s.seed, sourceName (s.source), t.first.c_str(), f->keyName().c_str(), f->score.bpm, s.bars, r0, r1, pk, ms, cpu, out, f->score.notes.size(), b ? "   BAD" : "");
    }
    std::printf ("%d finds, slowest %.0f ms, most CPU %.1f %%, %d problems\n", count, slow, cpuMax, bad); return bad ? 1 : 0;
}
