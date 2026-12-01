// Delay Catcher - slip-buffer DSP engine (no JUCE dependency, so it can be unit tested alone).
//
// Behaviour follows the structure of the Slippy gen~ patch (hand-written reimplementation):
//  * input is sample-and-held at the "clock" rate and written into a looping window ("time")
//  * a read head moves through the same window at (clock rate x 2^(semitones/12)), negative = reverse
//  * output is faded by sin^2 of the read/write head distance so the heads never click when they cross
//  * 1000-sample (max) fades on the written audio at the window edges
//  * peak follower + threshold can trigger a "randomise" request
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

namespace dc
{
struct Params
{
    bool   sync      = true;
    float  time      = 1700.0f;  // 1..2600. ms in free mode, division selector in sync mode
    bool   reverse   = false;
    float  modSemis  = 12.0f;    // -24..+24
    int    clock     = 9;        // 0..10, see clockMultiplier()
    float  mix       = 0.5f;     // 0 dry .. 1 wet
    bool   stereo    = true;
    float  threshold = 1.0f;     // >= 0.999 disables level-triggered randomise
    double bpm       = 120.0;
};

inline int syncDivisionIndex (float time)
{
    return std::clamp ((int) std::floor (time / 2600.0f * 6.0f), 0, 5);
}
inline double syncDivisionBeats (int i)   // in quarter notes
{
    static const double b[6] = { 0.125, 0.25, 0.5, 1.0, 2.0, 4.0 };
    return b[std::clamp (i, 0, 5)];
}
inline const char* syncDivisionName (int i)
{
    static const char* n[6] = { "1/32", "1/16", "1/8", "1/4", "1/2", "1/1" };
    return n[std::clamp (i, 0, 5)];
}
inline double clockMultiplier (int i)
{
    static const double m[11] = { 1.0 / 24, 1.0 / 16, 1.0 / 12, 1.0 / 8, 1.0 / 6, 1.0 / 4,
                                  1.0 / 3,  1.0 / 2,  1.0 / 1.5, 1.0,    4.0 / 3 };
    return m[std::clamp (i, 0, 10)];
}
inline const char* clockName (int i)
{
    static const char* n[11] = { "1/24", "1/16", "1/12", "1/8", "1/6", "1/4",
                                 "1/3",  "1/2",  "2/3",  "1x",  "4/3x" };
    return n[std::clamp (i, 0, 10)];
}

class SlipEngine
{
public:
    void prepare (double sr)
    {
        sampleRate = sr;
        maxSlots   = (int) (16.0 * sr);          // 16 s of buffer, like the original
        bufL.assign ((size_t) maxSlots + 4, 0.0f);
        bufR.assign ((size_t) maxSlots + 4, 0.0f);
        timeSm  = 0.5 * sr;
        clockSm = sr;
        holdPhase = 1.0e9;
        restartPositions();
        env = 0.0f; armed = true; lockout = 0; trig = false;
        heldL = heldR = 0.0f;
    }

    void restartPositions()
    {
        writePos = 0.0;
        // Start the read head half a window behind the write head. At exactly 0 semitones the heads never
        // slip, so this makes that setting a plain half-window delay instead of silence.
        readPos  = 0.5 * std::max (64.0, timeSm);
        lastWi   = -1;
    }

    bool consumeTrigger() { const bool t = trig; trig = false; return t; }

    // r may be nullptr for a mono signal.
    void process (float* l, float* r, int numSamples, const Params& p)
    {
        const double sr = sampleRate;
        if (sr <= 0.0 || bufL.empty()) return;

        const double timeMs = p.sync ? 60000.0 / std::max (p.bpm, 20.0) * syncDivisionBeats (syncDivisionIndex (p.time))
                                     : (double) p.time;
        const double timeTarget  = std::clamp (timeMs * 0.001 * sr, 64.0, (double) maxSlots - 2.0);
        const double clockTarget = std::max (1000.0, std::round (sr * clockMultiplier (p.clock) * 0.001) * 1000.0);
        const double modRatio    = std::pow (2.0, (double) p.modSemis / 12.0) * (p.reverse ? -1.0 : 1.0);

        if (p.reverse != prevReverse) { restartPositions(); prevReverse = p.reverse; }

        for (int i = 0; i < numSamples; ++i)
        {
            const float inL = l[i];
            const float inR = r ? r[i] : inL;

            // --- smoothing ("slide" in gen~)
            timeSm  += (timeTarget  - timeSm)  / 50.0;
            clockSm += (clockTarget - clockSm) / 1000.0;
            const double T    = std::max (64.0, timeSm);
            const int    Ti   = std::max (1, (int) T);
            const double step = clockSm / sr;

            // --- level trigger
            const float lvl = std::max (std::fabs (inL), std::fabs (inR));
            env += (lvl - env) * (lvl > env ? 0.1f : 0.0025f);
            if (p.threshold < 0.999f)
            {
                if (armed && lockout <= 0 && env > p.threshold) { trig = true; armed = false; lockout = 2000; }
                else if (! armed && env < p.threshold * 0.7f)    armed = true;
            }
            if (lockout > 0) --lockout;

            // --- sample & hold at the clock rate
            const double period = sr / clockSm;
            holdPhase += 1.0;
            if (holdPhase >= period)
            {
                holdPhase -= period;
                if (holdPhase >= period) holdPhase = 0.0;
                if (p.stereo) { heldL = inL; heldR = inR; }
                else          { heldL = heldR = 0.5f * (inL + inR); }
            }

            // --- write
            while (writePos >= T) writePos -= T;
            const double fade = std::min (1000.0, T * 0.25);
            float wm = 1.0f;
            if (writePos <= fade)     wm = (float) (writePos / fade);
            if (writePos >= T - fade) wm = (float) ((T - writePos) / fade);
            const int wi = std::min ((int) writePos, Ti - 1);
            auto writeSlot = [&] (int idx)
            {
                idx = ((idx % Ti) + Ti) % Ti;
                bufL[(size_t) idx] = heldL * wm;
                bufR[(size_t) idx] = heldR * wm;
            };
            if (lastWi >= 0 && wi != lastWi)
            {
                const int gap = (((wi - lastWi) % Ti) + Ti) % Ti;   // fill slots skipped when clock > 1x
                if (gap > 1 && gap <= 4)
                    for (int k = 1; k < gap; ++k) writeSlot (lastWi + k);
            }
            writeSlot (wi);
            lastWi = wi;

            // --- read (linear interpolation)
            while (readPos >= T) readPos -= T;
            while (readPos <  0.0) readPos += T;
            const int    i0 = std::min ((int) readPos, Ti - 1);
            const int    i1 = (i0 + 1 >= Ti) ? 0 : i0 + 1;
            const float  fr = (float) (readPos - (double) i0);
            const float  wetL = bufL[(size_t) i0] + fr * (bufL[(size_t) i1] - bufL[(size_t) i0]);
            const float  wetR = bufR[(size_t) i0] + fr * (bufR[(size_t) i1] - bufR[(size_t) i0]);

            // --- fade by distance between write and read heads
            double d = writePos - readPos;
            d -= std::floor (d / T) * T;
            const double s    = d / T;
            const double sn   = std::sin (3.14159265358979323846 * s);
            const float  amp  = (float) std::clamp (sn * sn * 500.0, 0.0, 1.0);

            l[i] = inL + p.mix * (wetL * amp - inL);
            if (r) r[i] = inR + p.mix * (wetR * amp - inR);

            writePos += step;
            readPos  += step * modRatio;
        }
    }

private:
    double sampleRate = 0.0;
    int    maxSlots   = 0;
    std::vector<float> bufL, bufR;
    double writePos = 0.0, readPos = 0.0, timeSm = 0.0, clockSm = 0.0, holdPhase = 0.0;
    int    lastWi = -1;
    float  heldL = 0.0f, heldR = 0.0f, env = 0.0f;
    bool   armed = true, trig = false, prevReverse = false;
    int    lockout = 0;
};
} // namespace dc
