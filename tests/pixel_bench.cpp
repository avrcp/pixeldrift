// Offline draw-only microbenchmark. No HWND, desktop access, or input APIs.
#include <windows.h>
#include "pet_motion.h"
#include "art.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <vector>

namespace {
constexpr int trials = 21;
constexpr double duration = 12.;
std::uint64_t hash(const std::vector<unsigned>& pixels) {
    std::uint64_t result = 14695981039346656037ull;
    for (unsigned value : pixels) {
        result ^= value;
        result *= 1099511628211ull;
    }
    return result;
}
std::vector<drift::PetPose> sequence(int scenario) {
    drift::PetMotion motion;
    motion.begin(0.);
    const double start = scenario == 2 ? 25. : 2.;
    std::vector<drift::PetPose> poses;
    int frame = 0;
    for (double t = start; t < start + duration - 1.e-8; t += motion.interval(t, false)) {
        // Synthetic activity only; the production motion state machine is reused.
        if (scenario == 1) {
            if (frame % 48 < 24) {
                if (frame % 4 == 0) motion.type(t);
            } else {
                motion.pointer(t, frame % 12 == 0);
            }
        }
        poses.push_back(motion.pose(t, scenario == 1 ? .65f : 0.f,
                                   scenario == 1 ? -.35f : 0.f, false, 0));
        ++frame;
    }
    return poses;
}
bool run(int width, int scenario, LONGLONG frequency) {
    const char* names[]{"idle", "typing_mouse", "sleep"};
    const auto poses = sequence(scenario);
    std::vector<unsigned> pixels(static_cast<size_t>(width) * (width * 3 / 4));
    const auto draw = [&](const drift::PetPose& pose) {
        drift::drawPixelPet(pixels.data(), width, width * 3 / 4, pose);
    };
    // Warm resources, painter caches, and the full deterministic timeline.
    for (const auto& pose : poses) draw(pose);
    std::array<double, trials> samples{};
    std::uint64_t checksum = 0;
    for (int trial = 0; trial < trials; ++trial) {
        LARGE_INTEGER begin{}, end{};
        QueryPerformanceCounter(&begin);
        for (const auto& pose : poses) draw(pose);
        QueryPerformanceCounter(&end);
        samples[trial] = static_cast<double>(end.QuadPart - begin.QuadPart) * 1.e6 /
                         static_cast<double>(frequency) / static_cast<double>(poses.size());
        const auto current = hash(pixels); // Outside the measured block.
        if (trial && current != checksum) return false;
        checksum = current;
    }
    size_t opaque = 0;
    for (unsigned value : pixels) if (value >> 24) ++opaque;
    draw(poses.front());
    const auto first = hash(pixels);
    draw(poses[poses.size() / 2]);
    const auto middle = hash(pixels);
    if (opaque < pixels.size() / 20 || (first == middle && middle == checksum)) return false;
    std::sort(samples.begin(), samples.end());
    std::printf("%s,%d,%d,%zu,%d,%.6f,%.6f,%.6f,%zu,%016llx,%016llx,%016llx\n",
        names[scenario], width, width * 3 / 4, poses.size(), trials,
        samples[trials / 2], samples.front(), samples.back(), opaque,
        static_cast<unsigned long long>(first), static_cast<unsigned long long>(middle),
        static_cast<unsigned long long>(checksum));
    return true;
}
}
int main() {
    LARGE_INTEGER frequency{};
    if (!QueryPerformanceFrequency(&frequency) || !drift::chibi()) {
        std::fprintf(stderr, "FAIL: QPC or embedded chibi resource unavailable\n");
        return 1;
    }
    std::puts("# QPC draw-only elapsed time; median of 21 full 12s simulated timelines.");
    std::puts("# Production PetMotion creates poses before timing; resource load, hash, and warmup excluded.");
    std::puts("# Non-saver production cadence; theme=0, quiet=false; no windows or hardware input.");
    std::puts("scenario,width_px,height_px,frames_per_trial,trials,median_us_per_frame,min_us_per_frame,max_us_per_frame,nontransparent_pixels,first_hash,middle_hash,last_hash");
    for (int width : {224, 448}) for (int scenario = 0; scenario < 3; ++scenario) {
        if (!run(width, scenario, frequency.QuadPart)) {
            std::fprintf(stderr, "FAIL: empty, static, or nondeterministic output (%d/%d)\n", width, scenario);
            return 1;
        }
    }
    return 0;
}
