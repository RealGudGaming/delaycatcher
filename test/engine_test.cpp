#include "../Source/DelayCatcherEngine.h"
#include <cstdio>
#include <vector>
// Writes mono float32 output of a 440 Hz sine through the engine for a few settings.
static void run (const char* name, dc::Params p, double sr, double secs)
{
    dc::SlipEngine e; e.prepare (sr);
    const int n = (int) (sr * secs);
    std::vector<float> x ((size_t) n);
    for (int i = 0; i < n; ++i) x[(size_t) i] = 0.5f * (float) std::sin (2.0 * 3.14159265358979 * 440.0 * i / sr);
    for (int off = 0; off < n; off += 512)
    {
        int c = std::min (512, n - off);
        e.process (x.data() + off, nullptr, c, p);
    }
    char fn[128]; std::snprintf (fn, sizeof fn, "/tmp/%s.raw", name);
    FILE* f = std::fopen (fn, "wb"); std::fwrite (x.data(), 4, (size_t) n, f); std::fclose (f);
}
int main()
{
    dc::Params p; p.sync = false; p.time = 500; p.mix = 1.0f; p.stereo = true;
    p.clock = 9; p.modSemis = 12;  run ("up12", p, 48000, 4);
    p.modSemis = -12;              run ("down12", p, 48000, 4);
    p.modSemis = 0;                run ("unison", p, 48000, 4);
    p.modSemis = 7;  p.reverse = true; run ("rev7", p, 48000, 4);
    p.reverse = false; p.modSemis = 12; p.clock = 7; run ("clock_half", p, 48000, 4);
    p.clock = 10; p.modSemis = 5; run ("clock_fast", p, 48000, 4);
    p.sync = true; p.bpm = 100; p.time = 1700; p.modSemis = 12; p.clock = 9; run ("sync", p, 44100, 4);
    return 0;
}
