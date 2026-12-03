// Oktoplus Synth - engines developed and tested offline but NOT integrated in V7 (reported to a later version).
// Echo core (6 modes), octave shifter (shimmer reverb) and arpeggiator core. Not compiled by the plugin.
#pragma once
#include "../Engines.h"
namespace ok {
// ---------------- echo core: Stereo, Ping-Pong, Mono, Tape, Dub, Multi-Tap ----------------
struct EchoCore {
  std::vector<float> dl[2]; int size = 1, w = 0; float cur = 12000, ph1 = 0, ph2 = 0, fl[2] {}, hp[2] {};
  void prepare(double fs) { size = (int) (fs * 4.0) + 8; for (auto& d : dl) d.assign((size_t) size, 0.f); w = 0; cur = (float) fs * .25f; fl[0] = fl[1] = hp[0] = hp[1] = 0; }
  inline float rd(int c, float ds) const { float rp = (float) w - ds; while (rp < 0.f) rp += (float) size; int i0 = (int) rp, i1 = (i0 + 1) % size; float fr = rp - (float) i0; return dl[c][(size_t) i0] + (dl[c][(size_t) i1] - dl[c][(size_t) i0]) * fr; }
  // tgt: delay in samples, fb: feedback, tone/aH: filter coefficients, mode: 0 stereo 1 ping-pong 2 mono 3 tape 4 dub 5 multi-tap
  inline void process(float& L, float& R, float tgt, float fb, float mix, float aT, float aH, int mode, float F) {
    float hi = (float) size - 4.f; cur += (tgt - cur) * (mode == 4 ? .0004f : .002f); float tL = cur, tR = cur;
    if (mode == 0) tR = cur * .75f;
    if (mode == 3) { ph1 += .55f / F; ph2 += 6.7f / F; if (ph1 > 1.f) ph1 -= 1.f; if (ph2 > 1.f) ph2 -= 1.f; float m = 40.f * std::sin(2.f * kPi * ph1) + 6.f * std::sin(2.f * kPi * ph2); tL += m; tR += m * .9f; }
    tL = clampf(tL, 32.f, hi); tR = clampf(tR, 32.f, hi);
    float yL = rd(0, tL), yR = rd(1, tR), oL = yL, oR = yR, fL = yL, fR = yR;
    if (mode == 1) { fL = yR; fR = yL; }
    else if (mode == 2) { fL = fR = .5f * (yL + yR); oL = oR = fL; }
    else if (mode == 5) { float t1 = rd(0, clampf(tL * .75f, 32.f, hi)), t2 = rd(1, clampf(tR * .5f, 32.f, hi)); oL = .6f * yL + .4f * t1 + .25f * t2; oR = .6f * yR + .4f * t2 + .25f * t1; }
    fl[0] += aT * (fL - fl[0]); fl[1] += aT * (fR - fl[1]); float gL = fl[0], gR = fl[1];
    if (mode == 4) { hp[0] += aH * (gL - hp[0]); hp[1] += aH * (gR - hp[1]); gL -= hp[0]; gR -= hp[1]; }
    if (mode == 3 || mode == 4) { gL = ftanh(gL * 1.7f) * .6f; gR = ftanh(gR * 1.7f) * .6f; }
    float inL = L, inR = R;
    if (mode == 2) inL = inR = .5f * (L + R);
    if (mode == 1) { inL = .5f * (L + R); inR = 0.f; }                                  // ping-pong: the input enters the LEFT line only; the right line is fed by the feedback
    dl[0][(size_t) w] = ftanh(inL + gL * fb); dl[1][(size_t) w] = ftanh(inR + gR * fb);
    L += oL * mix; R += oR * mix; w = (w + 1) % size; } };

// ---------------- octave shifter used by the SHIMMER reverb mode ----------------
struct PitchShifter {
  static constexpr int N = 4096; float buf[N] {}; int w = 0; float phase = 0;
  void reset() { std::memset(buf, 0, sizeof buf); w = 0; phase = 0; }
  inline float process(float x, float ratio) {
    buf[w] = x; const float D = 2048.f; float out = 0.f;
    for (int t = 0; t < 2; ++t) { float p = phase + .5f * (float) t; if (p >= 1.f) p -= 1.f; float d = D * (1.f - p) + 2.f, rp = (float) w - d; while (rp < 0.f) rp += (float) N;
      int i0 = (int) rp, i1 = (i0 + 1) % N; float fr = rp - (float) i0, v = buf[i0] + (buf[i1] - buf[i0]) * fr, win = std::sin(kPi * p); out += v * win * win; }
    phase += (ratio - 1.f) / D; if (phase >= 1.f) phase -= 1.f; if (phase < 0.f) phase += 1.f; w = (w + 1) % N; return out; } };

// ---------------- arpeggiator core (clock derived from the host position: no drift, odd lengths exact) ----------------
struct ArpStep { uint8_t type = 1; uint8_t vel = 100; bool acc = false, slide = false; };   // type: 0 rest, 1 gate, 2 tie
struct ArpParams { bool on = false; int mode = 0, div = 1, oct = 1, len = 16; float gate = .6f, swing = 0.f; ArpStep step[16]; };
struct ArpEvent { int offset = 0; bool on = false; int note = 60; float vel = 1.f; bool slide = false, acc = false; int stepIdx = 0, from = -1; };
struct ArpCore {
  static constexpr int MAXH = 16, MAXP = 32;
  int active[MAXP] {}; double offBeat[MAXP] {}; int nAct = 0; long long counter = 0; double lastEnd = -1e9; uint32_t rng = 12345u; bool prevSlide = false; int prevNote = -1; double prevOffBeat = 0;
  static double beats(int div) { static const double b[4] = {.5, .25, 1.0 / 6.0, .125}; return b[std::min(3, std::max(0, div))]; }
  void reset() { nAct = 0; counter = 0; lastEnd = -1e9; prevSlide = false; prevNote = -1; }
  uint32_t rnd() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
  int pushOff(ArpEvent* ev, int n, int max, int offset, int note) { if (n < max) { ArpEvent e; e.offset = offset; e.on = false; e.note = note; ev[n++] = e; } return n; }
  // held: sorted ascending note numbers. Returns the number of events written (sorted by offset)
  int process(const ArpParams& P, const int* held, int nHeld, double p0, double dppq, int n, ArpEvent* ev, int maxEv) {
    int ne = 0; double p1 = p0 + dppq * n;
    if (std::abs(p0 - lastEnd) > dppq * 2.0 + 1e-9 && lastEnd > -1e8) { for (int i = 0; i < nAct; ++i) ne = pushOff(ev, ne, maxEv, 0, active[i]); nAct = 0; counter = 0; prevSlide = false; prevNote = -1; }
    lastEnd = p1;
    const double Lb = beats(P.div), sw = std::min(.75f, std::max(0.f, P.swing)) * .5 * Lb;
    if (!P.on || nHeld == 0) { for (int i = 0; i < nAct; ++i) ne = pushOff(ev, ne, maxEv, 0, active[i]); nAct = 0; prevNote = -1; prevSlide = false; return ne; }
    long long n0 = (long long) std::floor(p0 / Lb) - 1, n1 = (long long) std::floor(p1 / Lb) + 1;
    for (long long s = n0; s <= n1; ++s) {
      double onset = (double) s * Lb + ((s & 1) ? sw : 0.0);
      // pending note-offs falling before this onset (and inside the block)
      for (int i = 0; i < nAct;) if (offBeat[i] <= onset && offBeat[i] >= p0 && offBeat[i] < p1) { ne = pushOff(ev, ne, maxEv, (int) std::lround((offBeat[i] - p0) / dppq), active[i]); active[i] = active[nAct - 1]; offBeat[i] = offBeat[nAct - 1]; --nAct; } else ++i;
      if (onset < p0 || onset >= p1) continue;
      int off = std::min(n - 1, std::max(0, (int) std::lround((onset - p0) / dppq)));
      int idx = (int) (((s % P.len) + P.len) % P.len); const ArpStep& st = P.step[idx];
      if (st.type == 0) { if (prevSlide) for (int i = 0; i < nAct; ++i) offBeat[i] = onset; prevSlide = false; continue; }   // a rest ends a held slide note
      if (st.type == 2) { if (nAct > 0) for (int i = 0; i < nAct; ++i) offBeat[i] = onset + P.gate * Lb; continue; }   // TIE: extend the previous note, no retrigger
      // gate step: choose the note(s)
      int seq[MAXH * 4], N = 0; for (int o = 0; o < std::min(4, std::max(1, P.oct)); ++o) for (int i = 0; i < nHeld && N < MAXH * 4; ++i) seq[N++] = held[i] + 12 * o;
      int chosen[MAXH * 4], nc = 0;
      switch (P.mode) {
        case 0: chosen[nc++] = seq[counter % N]; break;
        case 1: chosen[nc++] = seq[N - 1 - (int) (counter % N)]; break;
        case 2: { int per = std::max(1, 2 * N - 2), k = (int) (counter % per); chosen[nc++] = seq[k < N ? k : per - k]; break; }
        case 3: chosen[nc++] = seq[rnd() % (uint32_t) N]; break;
        case 4: { int base = seq[counter % std::max(1, nHeld * std::min(4, std::max(1, P.oct)))]; chosen[nc++] = base + (st.acc ? 12 : 0); break; }
        default: for (int i = 0; i < N && nc < MAXH * 4; ++i) chosen[nc++] = seq[i]; }
      ++counter;
      bool slideIn = prevSlide && nAct > 0 && P.mode != 5;
      if (slideIn) { for (int i = 0; i < nAct; ++i) offBeat[i] = onset + P.gate * Lb; }       // the previous note keeps sounding: this note is a slide target
      for (int k = 0; k < nc && ne < maxEv; ++k) {
        ArpEvent e; e.offset = off; e.on = true; e.note = chosen[k]; e.vel = st.vel / 127.f; e.slide = slideIn; e.acc = st.acc; e.stepIdx = idx; e.from = slideIn ? prevNote : -1; ev[ne++] = e;
        if (slideIn) { if (nAct > 0) active[0] = chosen[k]; }
        else if (nAct < MAXP) { active[nAct] = chosen[k]; offBeat[nAct] = onset + P.gate * Lb; ++nAct; } }
      if (st.slide) for (int i = 0; i < nAct; ++i) offBeat[i] = onset + 1.5 * Lb + sw;   // SLIDE: keep sounding through the next step so the next note glides from it
      prevSlide = st.slide; prevNote = chosen[0]; }
    // note-offs that fall in this block and were not consumed above
    for (int i = 0; i < nAct;) if (offBeat[i] >= p0 && offBeat[i] < p1) { ne = pushOff(ev, ne, maxEv, std::min(n - 1, (int) std::lround((offBeat[i] - p0) / dppq)), active[i]); active[i] = active[nAct - 1]; offBeat[i] = offBeat[nAct - 1]; --nAct; } else ++i;
    std::stable_sort(ev, ev + ne, [](const ArpEvent& a, const ArpEvent& b) { return a.offset < b.offset; });
    return ne; } };
}  // namespace ok
