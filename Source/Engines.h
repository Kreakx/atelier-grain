// Oktoplus Synth - audio engines without any GUI dependency (testable offline). No allocation after prepare().
#pragma once
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>
namespace ok {
constexpr float kPi = 3.14159265358979f;
inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
inline float ftanh(float x) { x = clampf(x, -3.f, 3.f); float x2 = x * x; return x * (27.f + x2) / (27.f + 9.f * x2); }

// ---------------- biquad + RBJ coefficients (fixed arrays, no allocation) ----------------
struct Biquad {
  float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
  inline float process(float x) { float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
  void reset() { z1 = z2 = 0; }
  void set(double B0, double B1, double B2, double A0, double A1, double A2) { double i = 1.0 / A0; b0 = (float) (B0 * i); b1 = (float) (B1 * i); b2 = (float) (B2 * i); a1 = (float) (A1 * i); a2 = (float) (A2 * i); }
  double mag(double f, double fs) const {
    double w = 2.0 * 3.14159265358979 * f / fs, c1 = std::cos(w), s1 = std::sin(w), c2 = std::cos(2 * w), s2 = std::sin(2 * w);
    double nr = b0 + b1 * c1 + b2 * c2, ni = -(b1 * s1 + b2 * s2), dr = 1 + a1 * c1 + a2 * c2, di = -(a1 * s1 + a2 * s2);
    return std::sqrt((nr * nr + ni * ni) / (dr * dr + di * di)); } };

inline void coefPeak(Biquad& b, double fs, double f, double g, double q) { double A = std::pow(10.0, g / 40), w = 2 * 3.14159265358979 * f / fs, al = std::sin(w) / (2 * q), c = std::cos(w);
  b.set(1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A); }
inline void coefLowShelf(Biquad& b, double fs, double f, double g, double q) { double A = std::pow(10.0, g / 40), w = 2 * 3.14159265358979 * f / fs, al = std::sin(w) / (2 * q), c = std::cos(w), sA = std::sqrt(A);
  b.set(A * ((A + 1) - (A - 1) * c + 2 * sA * al), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - 2 * sA * al), (A + 1) + (A - 1) * c + 2 * sA * al, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - 2 * sA * al); }
inline void coefHighShelf(Biquad& b, double fs, double f, double g, double q) { double A = std::pow(10.0, g / 40), w = 2 * 3.14159265358979 * f / fs, al = std::sin(w) / (2 * q), c = std::cos(w), sA = std::sqrt(A);
  b.set(A * ((A + 1) + (A - 1) * c + 2 * sA * al), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - 2 * sA * al), (A + 1) - (A - 1) * c + 2 * sA * al, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - 2 * sA * al); }
inline void coefHP(Biquad& b, double fs, double f, double q) { double w = 2 * 3.14159265358979 * f / fs, al = std::sin(w) / (2 * q), c = std::cos(w); b.set((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al); }
inline void coefLP(Biquad& b, double fs, double f, double q) { double w = 2 * 3.14159265358979 * f / fs, al = std::sin(w) / (2 * q), c = std::cos(w); b.set((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al); }
inline void coefNotch(Biquad& b, double fs, double f, double q) { double w = 2 * 3.14159265358979 * f / fs, al = std::sin(w) / (2 * q), c = std::cos(w); b.set(1, -2 * c, 1, 1 + al, -2 * c, 1 - al); }
inline void coefBP(Biquad& b, double fs, double f, double q) { double w = 2 * 3.14159265358979 * f / fs, al = std::sin(w) / (2 * q), c = std::cos(w); b.set(al, 0, -al, 1 + al, -2 * c, 1 - al); }

// EQ band types: 0 Bell, 1 Low Shelf, 2 High Shelf, 3 Low Cut 12, 4 Low Cut 24, 5 High Cut 12, 6 High Cut 24, 7 Notch.  For the 24 dB cuts Q is the resonance of the second stage.
struct EqBand {
  Biquad s[2]; bool two = false;
  void set(int type, double fs, double f, double g, double q) {
    f = std::min(std::max(f, 20.0), fs * 0.45); q = std::min(std::max(q, 0.1), 12.0); two = false;
    switch (type) {
      case 0: coefPeak(s[0], fs, f, g, q); break; case 1: coefLowShelf(s[0], fs, f, g, q); break; case 2: coefHighShelf(s[0], fs, f, g, q); break;
      case 3: coefHP(s[0], fs, f, q); break;
      case 4: coefHP(s[0], fs, f, 0.5412); coefHP(s[1], fs, f, std::min(12.0, 1.3066 * q / 0.7071)); two = true; break;
      case 5: coefLP(s[0], fs, f, q); break;
      case 6: coefLP(s[0], fs, f, 0.5412); coefLP(s[1], fs, f, std::min(12.0, 1.3066 * q / 0.7071)); two = true; break;
      default: coefNotch(s[0], fs, f, q); } }
  inline float process(float x) { x = s[0].process(x); return two ? s[1].process(x) : x; }
  double mag(double f, double fs) const { double m = s[0].mag(f, fs); return two ? m * s[1].mag(f, fs) : m; } };

// ---------------- 4x inter-sample interpolation (windowed sinc, 12 taps), shared by the limiter and the True Peak meter ----------------
struct IspTable { float ph[3][12] {};
  void init() { for (int p = 0; p < 3; ++p) { double frac = (p + 1) / 4.0, s = 0; for (int j = 0; j < 12; ++j) { double t = (j - 5) - frac, h = std::abs(t) < 1e-9 ? 1.0 : std::sin(3.14159265358979 * t) / (3.14159265358979 * t);
        double win = 0.5 + 0.5 * std::cos(3.14159265358979 * t / 6.0); ph[p][j] = (float) (h * win); s += ph[p][j]; } for (int j = 0; j < 12; ++j) ph[p][j] = (float) (ph[p][j] / s); } } };

// ---------------- Anti-Peak lookahead limiter (ceiling fixed at -6 dBFS) ----------------
struct Limiter {
  static constexpr int MAXL = 1024, DET = 5;               // DET: detection lag in samples (the 4x interpolation needs 6 future samples)
  float buf[2][MAXL] {}, req[MAXL] {}, gm[MAXL] {}, h[2][12] {};
  IspTable isp; int L = 144, w = 0; double sum = 0; float relCoef = .999f, gSm = 1.f, ceilLin = .50118723f, lastGr = 1.f;
  void prepare(double fs, float lookMs = 3.f, float relMs = 80.f) { L = std::min(MAXL - DET - 8, std::max(1, (int) std::lround(fs * lookMs * .001))); relCoef = std::exp(-1.f / (relMs * .001f * (float) fs)); isp.init(); reset(); }
  void reset() { std::memset(buf, 0, sizeof buf); std::memset(h, 0, sizeof h); for (int i = 0; i < MAXL; ++i) { req[i] = 1.f; gm[i] = 1.f; } sum = (double) (L + 1); w = 0; gSm = 1.f; lastGr = 1.f; }
  int latency() const { return L + DET; }
  // one stereo sample in, one delayed (and limited when active) stereo sample out
  inline void process(float& l, float& r, bool active) {
    buf[0][w] = l; buf[1][w] = r;
    float pk = 0.f;
    for (int c = 0; c < 2; ++c) { float* hh = h[c]; for (int j = 0; j < 11; ++j) hh[j] = hh[j + 1]; hh[11] = c ? r : l;
      float m = std::abs(hh[6]); for (int p = 0; p < 3; ++p) { float y = 0.f; for (int j = 0; j < 12; ++j) y += hh[j] * isp.ph[p][j]; m = std::max(m, std::abs(y)); } pk = std::max(pk, m); }   // peak of sample w-5 including the inter-sample peak just before it
    req[(w - DET + MAXL) % MAXL] = (active && pk > ceilLin) ? ceilLin / pk : 1.f;
    req[w] = 1.f;
    float mn = 1.f; for (int k = 0; k <= L + DET; ++k) mn = std::min(mn, req[(w - k + MAXL) % MAXL]);           // minimum over the whole lookahead window
    sum += (double) mn - (double) gm[(w - L - 1 + 2 * MAXL) % MAXL]; gm[w] = mn;                                 // moving average of the minimum: smooth attack that never exceeds the requirement
    float g = (float) (sum / (double) (L + 1));
    gSm = g < gSm ? g : relCoef * gSm + (1.f - relCoef) * g;                                                     // immediate attack, smooth release
    if (!active) gSm = 1.f;
    int rd = (w - (L + DET) + 2 * MAXL) % MAXL; l = buf[0][rd] * gSm; r = buf[1][rd] * gSm; lastGr = gSm;
    w = (w + 1) % MAXL; } };

// ---------------- loudness meter: ITU-R BS.1770 (K-weighting, 400 ms blocks, gating), short-term 3 s, true peak 4x ----------------
struct LoudnessMeter {
  static constexpr int NBIN = 801, TAPS = 12;
  Biquad pre[2], rlb[2]; double fs = 48000; int hop = 4800, hopCnt = 0; double acc = 0; double hopE[30] {}; int nh = 0, hw = 0;
  uint32_t cnt[NBIN] {}; double esum[NBIN] {};
  float peak = 0, tp = 0, hist[2][TAPS] {}, ph[3][TAPS] {};
  float lufsM = -120, lufsS = -120, lufsI = -120;
  void prepare(double sampleRate) {
    fs = sampleRate; hop = (int) std::lround(fs * 0.1);
    double G = 3.999843853973347, Q1 = 0.7071752369554196, f1 = 1681.9744509555319, Q2 = 0.5003270373238773, f2 = 38.13547087613982;
    { // exact BS.1770 filter design: stage 1 high shelf, stage 2 RLB high-pass
      double Vh = std::pow(10.0, G / 20.0), Vb = std::pow(Vh, 0.4996667741545416), K = std::tan(3.14159265358979 * f1 / fs), a0 = 1.0 + K / Q1 + K * K;
      double Kh = std::tan(3.14159265358979 * f2 / fs), ah = 1.0 + Kh / Q2 + Kh * Kh;
      for (int c = 0; c < 2; ++c) {
        pre[c].set((Vh + Vb * K / Q1 + K * K), 2.0 * (K * K - Vh), (Vh - Vb * K / Q1 + K * K), a0, 2.0 * (K * K - 1.0), (1.0 - K / Q1 + K * K));
        rlb[c].set(ah, -2.0 * ah, ah, ah, 2.0 * (Kh * Kh - 1.0), (1.0 - Kh / Q2 + Kh * Kh)); } }
    { IspTable t; t.init(); for (int p = 0; p < 3; ++p) for (int j = 0; j < TAPS; ++j) ph[p][j] = t.ph[p][j]; }
    reset(); }
  void reset() { std::memset(cnt, 0, sizeof cnt); std::memset(esum, 0, sizeof esum); std::memset(hopE, 0, sizeof hopE); std::memset(hist, 0, sizeof hist); hopCnt = 0; acc = 0; nh = 0; hw = 0; peak = tp = 0; lufsM = lufsS = lufsI = -120; for (int c = 0; c < 2; ++c) { pre[c].reset(); rlb[c].reset(); } }
  static double toLufs(double e) { return e > 1e-12 ? -0.691 + 10.0 * std::log10(e) : -120.0; }
  void hopDone() {
    hopE[hw] = acc / (double) hop; hw = (hw + 1) % 30; if (nh < 30) ++nh; acc = 0; hopCnt = 0;
    auto meanLast = [&](int k) { double s = 0; for (int i = 1; i <= k; ++i) s += hopE[(hw - i + 60) % 30]; return s / k; };
    if (nh >= 4) { double e = meanLast(4); lufsM = (float) toLufs(e); double lb = toLufs(e);
      if (lb > -70.0) { int b = std::min(NBIN - 1, std::max(0, (int) std::lround((lb + 70.0) * 10.0))); cnt[b]++; esum[b] += e; } }
    lufsS = (float) toLufs(meanLast(std::min(nh, 30)));
    double es = 0; uint64_t cn = 0; for (int b = 0; b < NBIN; ++b) { es += esum[b]; cn += cnt[b]; }
    if (cn > 0) { double gate = toLufs(es / (double) cn) - 10.0; double e2 = 0; uint64_t c2 = 0;
      for (int b = 0; b < NBIN; ++b) if (-70.0 + b * 0.1 >= gate) { e2 += esum[b]; c2 += cnt[b]; }
      lufsI = c2 > 0 ? (float) toLufs(e2 / (double) c2) : -120.f; } }
  inline void process(float l, float r) {
    peak = std::max(peak, std::max(std::abs(l), std::abs(r)));
    for (int c = 0; c < 2; ++c) { float x = c ? r : l; float* h = hist[c]; for (int j = 0; j < TAPS - 1; ++j) h[j] = h[j + 1]; h[TAPS - 1] = x; tp = std::max(tp, std::abs(x));
      for (int p = 0; p < 3; ++p) { float y = 0; for (int j = 0; j < TAPS; ++j) y += h[j] * ph[p][j]; tp = std::max(tp, std::abs(y)); } }
    float kl = rlb[0].process(pre[0].process(l)), kr = rlb[1].process(pre[1].process(r)); acc += (double) kl * kl + (double) kr * kr;
    if (++hopCnt >= hop) hopDone(); }
  float peakDb() const { return peak > 1e-6f ? 20.f * std::log10(peak) : -120.f; }
  float tpDb() const { return tp > 1e-6f ? 20.f * std::log10(tp) : -120.f; } };

}  // namespace ok
