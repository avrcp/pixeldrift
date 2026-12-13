// Offline scene-frame microbenchmark. No HWND, desktop access, or input APIs.
// Only the per-frame painter is timed. The cached base is copied outside the
// measured block, exactly where World::render copies it before painting.
#include <windows.h>
#include "scenes.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <vector>

namespace {
constexpr int trials = 15;
constexpr double span = 60.;   // every timeline holds one pass of the night train
constexpr double fps = 12.;    // production cadence, non-saver, while a scene is active
constexpr int density = 100;
std::uint64_t hash(const drift::Color* pixels, size_t count) {
    std::uint64_t result = 14695981039346656037ull;
    for (size_t i = 0; i < count; ++i) {
        result ^= pixels[i];
        result *= 1099511628211ull;
    }
    return result;
}
bool run(drift::Scene scene, LONGLONG frequency) {
    drift::World world;
    if (!world.reset(scene)) return false;
    const drift::SceneDef& def = drift::sceneDef(scene);
    const size_t count = world.count(), bytes = count * sizeof(drift::Color);
    std::vector<double> times;
    for (double t = 0.; t < span - 1.e-8; t += 1. / fps) times.push_back(t);
    std::vector<double> samples;
    samples.reserve(times.size() * trials);
    std::vector<std::uint64_t> first(times.size());
    // Warm the painter and its caches over the whole deterministic timeline.
    for (double t : times) {
        std::memcpy(world.frame, world.background, bytes);
        def.animate(world.frame, t, density);
    }
    for (int trial = 0; trial < trials; ++trial) {
        for (size_t i = 0; i < times.size(); ++i) {
            std::memcpy(world.frame, world.background, bytes);
            LARGE_INTEGER begin{}, end{};
            QueryPerformanceCounter(&begin);
            def.animate(world.frame, times[i], density);
            QueryPerformanceCounter(&end);
            samples.push_back(static_cast<double>(end.QuadPart - begin.QuadPart) * 1.e6 /
                              static_cast<double>(frequency));
            // Hashing stays outside the measured block, on the first and last pass.
            if (trial == 0) first[i] = hash(world.frame, count);
            else if (trial == trials - 1 && hash(world.frame, count) != first[i]) return false;
        }
    }
    std::sort(samples.begin(), samples.end());
    double sum = 0;
    for (double sample : samples) sum += sample;
    std::uint64_t whole = 14695981039346656037ull;
    for (std::uint64_t value : first) { whole ^= value; whole *= 1099511628211ull; }
    std::printf("%ls,%d,%d,%zu,%d,%.6f,%.6f,%.6f,%.6f,%016llx\n", def.id, def.width, def.height,
                times.size(), trials, samples[samples.size() / 2], sum / double(samples.size()),
                samples.front(), samples.back(), static_cast<unsigned long long>(whole));
    return true;
}
}
int main() {
    LARGE_INTEGER frequency{};
    if (!QueryPerformanceFrequency(&frequency)) {
        std::fprintf(stderr, "FAIL: QPC unavailable\n");
        return 1;
    }
    std::puts("# QPC painter-only elapsed time per frame; 15 passes over a 60s timeline at 12 FPS, density 100.");
    std::puts("# The base copy, hashing and warmup are excluded. Every frame is painted onto a fresh copy of the base.");
    std::puts("scene,width_px,height_px,frames_per_trial,trials,median_us_per_frame,mean_us_per_frame,min_us_per_frame,max_us_per_frame,timeline_hash");
    for (drift::Scene scene : {drift::Scene::Harbor, drift::Scene::Station, drift::Scene::Tide, drift::Scene::Moonvale
#ifdef DRIFT_MORE_BENCH_SCENES
        , drift::Scene::WheatNight, drift::Scene::MatrixRain, drift::Scene::MatrixAlley,
        drift::Scene::MatrixGrid, drift::Scene::NightLaunch
#endif
        }) {
        if (!run(scene, frequency.QuadPart)) {
            std::fprintf(stderr, "FAIL: scene reset or nondeterministic frames (%d)\n", int(scene));
            return 1;
        }
    }
    return 0;
}
