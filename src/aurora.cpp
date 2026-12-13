#include "smooth.h"
#include <array>

namespace drift {
namespace {
constexpr int shore = 333;
std::array<int, SW> skyline{};

Color weighted(Color a, Color b, unsigned weight) {
    const unsigned other = 256u - weight;
    const unsigned rb = ((a & 0xff00ffu) * other + (b & 0xff00ffu) * weight) & 0xff00ff00u;
    const unsigned g = ((a & 0x00ff00u) * other + (b & 0x00ff00u) * weight) & 0x00ff0000u;
    return (rb | g) >> 8;
}

float hash(int x, int y) {
    std::uint32_t n = static_cast<std::uint32_t>(x) * 374761393u
                    + static_cast<std::uint32_t>(y) * 668265263u + 9317u;
    n = (n ^ (n >> 13)) * 1274126177u;
    return static_cast<float>(n >> 16) * (1.f / 65535.f);
}

float peak(float x, const float* points, int count) {
    const float p = std::clamp(x, 0.f, 1.f) * static_cast<float>(count - 1);
    const int i = std::min(static_cast<int>(p), count - 2);
    return points[i] + (points[i + 1] - points[i]) * (p - static_cast<float>(i));
}

float ridge(int x, int layer) {
    static constexpr float back[] = {264,252,270,225,259,272,264,285,282,292,275,258,268,226,245,224,251,242,268};
    static constexpr float front[] = {234,250,217,186,222,235,256,271,290,306,313,306,289,273,251,224,205,236,247};
    const float xx = static_cast<float>(x);
    return peak(xx / static_cast<float>(SW - 1), layer == 0 ? back : front, 19)
         + 1.4f * std::sin(xx * .113f) + .8f * std::sin(xx * .277f);
}

int lakeLeft(int y) {
    const float d = static_cast<float>(y - shore);
    return static_cast<int>(std::max(0.f, 135.f - .66f * d + 14.f * std::sin(d * .027f)
        + 6.f * std::sin(d * .107f) + 2.3f * std::sin(d * .281f)));
}
}

void auroraBase(Smooth c) {
    for (int y = 0; y < SH; ++y) {
        const float t = static_cast<float>(y) / static_cast<float>(shore);
        const Color sky = mix(0x030a1c, 0x172e40, std::clamp(t, 0.f, 1.f));
        const Color water = mix(0x0e2330, 0x030d1a, static_cast<float>(y - shore) / 167.f);
        for (int x = 0; x < SW; ++x) {
            c.dot(x, y, y < shore ? sky : water);
            if (y < shore) {
                const float dx = (static_cast<float>(x) - 435.f) / 490.f;
                const float dy = (static_cast<float>(y) - 240.f) / 210.f;
                c.blend(x, y, 0x284951, std::max(0.f, 1.f - dx * dx - dy * dy) * .13f);
            }
        }
    }
    Rng rng{0x8ab726u};
    for (int i = 0; i < 113; ++i) {
        const int x = rng.range(9, SW - 10), y = rng.range(8, 250);
        if (static_cast<float>(y) > ridge(x, 0) - 9.f) continue;
        const float a = rng.unit() * .48f + .12f;
        c.blend(x, y, 0xd4e5ed, a);
        if (i % 19 == 0) c.glow(static_cast<float>(x), static_cast<float>(y), 3.1f, 0xa6b8dd, .16f);
    }
    for (int layer = 0; layer < 2; ++layer) {
        for (int x = 0; x < SW; ++x) {
            const float top = ridge(x, layer);
            if (layer == 1) skyline[static_cast<std::size_t>(x)] = static_cast<int>(std::min(top, ridge(x, 0)));
            const float slope = ridge(std::min(x + 2, SW - 1), layer) - ridge(std::max(x - 2, 0), layer);
            for (int y = static_cast<int>(top); y < shore; ++y) {
                const float depth = static_cast<float>(y) - top;
                const float grain = hash(x / 2, y / 2);
                const float snowline = (layer == 0 ? 16.f : 26.f) + 5.f * std::sin(static_cast<float>(x) * .071f);
                const float snow = std::clamp((snowline - depth + 6.f * grain) / 14.f, 0.f, 1.f)
                                 * std::clamp(.65f - slope * .19f, .05f, 1.f);
                Color rock = layer == 0 ? 0x172b3b : 0x091724;
                rock = mix(rock, layer == 0 ? 0x344451 : 0x1d303e, grain * .1f);
                c.dot(x, y, mix(rock, layer == 0 ? 0x52616d : 0x63727d, snow * (layer == 0 ? .42f : .52f)));
            }
        }
    }
    for (int y = shore; y < SH; ++y) {
        const int left = lakeLeft(y);
        const int right = SW - 1 - left / 2;
        for (int x = 0; x < SW; ++x) {
            if (x < left || x > right) {
                const float grain = hash(x, y);
                c.dot(x, y, mix(0x030a11, 0x15232c, grain * .26f));
            }
        }
    }
}

void auroraFrame(Smooth c, double seconds, int density) {
    const auto timePhase = [seconds](double rate) {
        return static_cast<float>(std::remainder(seconds * rate, 6.283185307179586));
    };
    // Every column is a long luminous filament. Its lower edge forms the folds;
    // the broad upper falloff makes the curtain translucent rather than solid.
    static const auto falloff = [] {
        std::array<float, 256> values{};
        for (int i = 0; i < 256; ++i) {
            const float u = static_cast<float>(i) / 255.f;
            const float edge = (u - .105f) / .039f;
            const float body = (u - .46f) / .23f;
            values[static_cast<std::size_t>(i)] = (.77f * (1.f - u) * (1.f - u)
                + .33f * std::exp(-edge * edge) + .2f * std::exp(-body * body)) * std::min(1.f, u * 25.f);
        }
        return values;
    }();
    static const auto palette = [] {
        std::array<Color, 256> values{};
        for (int i = 0; i < 256; ++i) {
            const float v = static_cast<float>(i) / 255.f;
            values[static_cast<std::size_t>(i)] = v < .18f ? mix(0x6bf3b5, 0x42d5b8, v / .18f)
                : mix(0x42d5b8, 0xc18ceb, std::min(1.f, (v - .18f) / .32f));
        }
        return values;
    }();
    for (int layer = 0; layer < 2; ++layer) {
        const float offset = static_cast<float>(layer) * 2.7f;
        const float phase = timePhase(.037) + offset;
        const float slowPhase = timePhase(.037 * .47) + offset * .47f;
        const float foldPhase = timePhase(.037 * .7) + offset * .7f;
        const float rayPhase = timePhase(.037 * 1.4) + offset * 1.4f;
        const float finePhase = timePhase(.037 * 1.7) + offset * 1.7f;
        const float densityScale = static_cast<float>(std::clamp(density, 50, 150)) * .01f;
        for (int x = 24; x < SW - 12; ++x) {
            const float xx = static_cast<float>(x);
            const float u = (xx - 24.f) / 764.f;
            const float envelope = std::sin(u * 3.14159265f);
            const float fold = std::sin(xx * .018f + phase);
            const float low = (layer == 0 ? 112.f : 186.f)
                            + (layer == 0 ? 17.f : 24.f) * std::sin(xx * .0071f + slowPhase)
                            + 14.f * fold + 5.f * std::sin(xx * .042f - foldPhase);
            const float height = (layer == 0 ? 76.f : 116.f) + 17.f * std::sin(xx * .013f + phase);
            const float filament = .78f + .13f * std::sin(xx * .157f * densityScale + rayPhase)
                                       + .09f * std::sin(xx * .371f * densityScale - finePhase);
            const float strength = envelope * envelope * filament * (layer == 0 ? .57f : .87f);
            const int bottom = std::min(static_cast<int>(low) + 14, skyline[static_cast<std::size_t>(x)] - 1);
            const int top = std::max(0, static_cast<int>(low - height));
            for (int y = top; y <= bottom; ++y) {
                const float v = (low + 14.f - static_cast<float>(y)) / (height + 14.f);
                const int index = std::clamp(static_cast<int>(v * 255.f), 0, 255);
                const float alpha = falloff[static_cast<std::size_t>(index)] * strength;
                Color& pixel = c.pixels[y * SW + x];
                pixel = weighted(pixel, palette[static_cast<std::size_t>(index)], static_cast<unsigned>(alpha * 256.f + .5f));
            }
        }
    }
    // Mirror the actual rendered sky. Ripples grow with distance from the bank.
    const float wavePhase = timePhase(.53), driftPhase = timePhase(.19);
    for (int y = shore + 1; y < SH; ++y) {
        const float d = static_cast<float>(y - shore);
        const int sourceY = std::clamp(static_cast<int>(330.f - d * 1.65f), 0, shore - 1);
        const float wave = std::sin(d * .39f - wavePhase);
        const int shift = static_cast<int>(wave * (1.f + d * .035f) + 1.5f * std::sin(d * .113f + driftPhase));
        const int left = lakeLeft(y), right = SW - 1 - left / 2;
        const float amount = .57f - .0013f * d + wave * .024f;
        const unsigned weight = static_cast<unsigned>(amount * 256.f + .5f);
        Color* const destination = c.pixels + y * SW;
        const Color* const source = c.pixels + sourceY * SW;
        for (int x = left; x <= right; ++x) {
            const Color reflection = source[std::clamp(x + shift, 0, SW - 1)];
            destination[x] = weighted(destination[x], reflection, weight);
        }
    }
}
} // namespace drift
