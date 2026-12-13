#include "brush_motion.h"
#include "canvas.h"
#include <array>
#include <initializer_list>
#include <utility>
namespace drift {
namespace {
using P = std::pair<int, int>;
template <size_t N> void poly(Canvas c, const P (&pts)[N], Color col) {
    int ya = H, yb = 0;
    for (auto a : pts) {
        ya = std::min(ya, a.second);
        yb = std::max(yb, a.second);
    }
    for (int y = std::max(0, ya); y <= std::min(H - 1, yb); ++y) {
        std::array<int, N> xs{};
        size_t n = 0;
        for (size_t i = 0, j = N - 1; i < N; j = i++) {
            auto a = pts[j], b = pts[i];
            if ((a.second <= y && b.second > y) || (b.second <= y && a.second > y))
                xs[n++] = a.first + (y - a.second) * (b.first - a.first) / (b.second - a.second);
        }
        std::sort(xs.begin(), xs.begin() + n);
        for (size_t i = 0; i + 1 < n; i += 2)
            c.rect(xs[i], y, xs[i + 1] - xs[i] + 1, 1, col);
    }
}
void oval(Canvas c, int x, int y, int rx, int ry, Color col) {
    for (int j = -ry; j <= ry; ++j) {
        int w = int(double(rx) * std::sqrt(std::max(0., 1. - double(j * j) / double(ry * ry))));
        c.rect(x - w, y + j, w * 2 + 1, 1, col);
    }
}
void roof(Canvas c, int x, int y, int w, int h) {
    poly(c,
         {{x - w / 2 - 7, y + 3},
          {x - w / 2 - 9, y - 3},
          {x - w / 2 + 4, y + 1},
          {x - 4, y - h},
          {x, y - h - 3},
          {x + 5, y - h},
          {x + w / 2 - 4, y + 1},
          {x + w / 2 + 9, y - 3},
          {x + w / 2 + 7, y + 3},
          {x, y + 7}},
         0x112a37);
    c.line(x - w / 2 - 7, y + 3, x, y + 7, 0xa5a779);
    c.line(x, y + 7, x + w / 2 + 7, y + 3, 0xb4b78b);
    c.line(x - w / 2 + 4, y, x, y - h + 1, 0x527e77);
    c.line(x, y - h + 1, x + w / 2 - 4, y, 0x608b7d);
    for (int k = -w / 2 + 5; k < w / 2 - 3; k += 4) {
        int yy = y - h + std::abs(k) * h / (w / 2);
        c.line(x + k, yy + 1, x + k + 3, y + 2, 0x315b60);
    }
    c.rect(x - 1, y - h - 6, 2, 4, 0xc5bb80);
}
void tower(Canvas c, int x, int y, int w, int levels) {
    c.rect(x - w / 2 - 2, y - 1, w + 4, 4, 0x7c9280);
    c.rect(x - w / 2, y - 10, w, 10, 0x294c4c);
    for (int l = 0; l < levels; ++l) {
        int yy = y - 9 - l * 21;
        int ww = w - l * 4;
        c.rect(x - ww / 2, yy - 15, ww, 16, 0x856e52);
        c.rect(x - ww / 2 + 3, yy - 13, ww - 6, 13, 0x203e43);
        for (int k = -ww / 2 + 5; k < ww / 2 - 2; k += 7) {
            c.rect(x + k, yy - 11, 4, 8, 0xd59950);
            c.rect(x + k + 1, yy - 10, 2, 6, 0xf7ce7b);
            c.line(x + k, yy - 7, x + k + 3, yy - 7, 0x937a4b);
        }
        c.rect(x - ww / 2, yy - 15, 2, 16, 0xc49c62);
        c.rect(x + ww / 2 - 2, yy - 15, 2, 16, 0xb48e57);
        c.rect(x - ww / 2 - 2, yy - 1, ww + 4, 2, 0x9b9974);
        roof(c, x, yy - 17, ww + 13, 9);
    }
}
void pine(Canvas c, int x, int y, int h, int side) {
    c.line(x, y, x + side * 3, y - h, 0x0e303b);
    c.line(x + 1, y, x + side * 3 + 1, y - h + 3, 0x2b5556);
    for (int k = 0; k < 5; ++k) {
        int yy = y - h + k * h / 6;
        int ww = 4 + k * 3;
        int xx = x + side * (h - (y - yy)) / 8;
        poly(c,
             {{xx - ww, yy + 5},
              {xx - ww + 4, yy + 1},
              {xx, yy - 4},
              {xx + ww, yy + 3},
              {xx + ww + 2, yy + 6}},
             0x123e45);
        c.line(xx - ww + 3, yy + 2, xx, yy - 2, 0x3e6861);
    }
}
void scenery(Canvas c) {
    for (int y = 0; y < H; ++y) {
        Color col = y < 155 ? mix(0x0b1731, 0x427780, float(y) / 185.f)
                            : mix(0x2b616b, 0x122c41, float(y - 155) / 145.f);
        c.rect(0, y, W, 1, col);
    }
    // Quiet moon and slender rim; a sparse, deliberately placed constellation.
    for (int y = 9; y < 87; ++y)
        for (int x = 84; x < 162; ++x) {
            double d = std::sqrt(double((x - 123) * (x - 123) + (y - 48) * (y - 48)));
            if (d < 38.)
                c.blend(x, y, 0x91aaa0, float((1. - d / 38.) * .17));
        }
    for (int y = 26; y <= 70; ++y)
        for (int x = 101; x <= 145; ++x)
            if ((x - 123) * (x - 123) + (y - 48) * (y - 48) <= 484 &&
                (x - 129) * (x - 129) + (y - 43) * (y - 43) > 441)
                c.dot(x, y, 0xe0dfac);
    c.dot(113, 68, 0xf4e6ba);
    c.rect(103, 56, 2, 4, 0xe8dfaf);
    const P stars[] = {{44, 26},  {76, 51},  {176, 23}, {207, 49}, {248, 20}, {275, 65},
                       {317, 32}, {360, 17}, {416, 35}, {453, 59}, {192, 77}, {28, 80}};
    for (auto p : stars)
        c.dot(p.first, p.second, 0x829caa);
    Rng starsRng{538176};
    for (int i = 0; i < 72; ++i) {
        int x = starsRng.range(0, W - 1), y = starsRng.range(1, 105);
        if ((x - 123) * (x - 123) + (y - 48) * (y - 48) > 530)
            c.blend(x, y, 0xb6c8d2, .09f + starsRng.unit() * .31f);
    }
    // Mountain ranges, each with its own lit face.
    poly(c, {{0, 138},   {13, 124},  {21, 118},  {31, 123},  {46, 126},  {64, 109},  {73, 105},  {83, 91},
             {92, 98},   {99, 112},  {115, 118}, {138, 114}, {149, 106}, {164, 120}, {173, 126}, {185, 137},
             {201, 112}, {210, 108}, {214, 91},  {223, 98},  {228, 105}, {234, 103}, {246, 87},  {252, 85},
             {261, 71},  {269, 82},  {274, 99},  {284, 112}, {298, 107}, {306, 99},  {315, 95},  {325, 112},
             {337, 117}, {352, 128}, {372, 110}, {382, 104}, {397, 88},  {410, 95},  {419, 107}, {430, 106},
             {450, 93},  {463, 90},  {480, 77},  {480, 200}, {0, 200}},
         0x335769);
    poly(c,
         {{169, 144},
          {214, 91},
          {204, 125},
          {219, 115},
          {233, 143},
          {261, 71},
          {253, 110},
          {268, 99},
          {284, 139},
          {315, 95},
          {308, 136},
          {345, 159}},
         0x426d76);
    // Split, eroded faces break the distant peaks into narrow rock shoulders.
    poly(c,
         {{261, 73},
          {257, 94},
          {261, 103},
          {253, 121},
          {256, 136},
          {248, 150},
          {260, 146},
          {267, 130},
          {264, 112},
          {270, 102}},
         0x355d6c);
    poly(c, {{214, 94}, {208, 118}, {212, 127}, {202, 143}, {208, 140}, {217, 125}, {220, 113}}, 0x2f5364);
    poly(c, {{315, 98}, {308, 113}, {311, 124}, {301, 143}, {309, 139}, {319, 120}}, 0x365e6d);
    c.line(255, 109, 247, 125, 0x507d82);
    c.line(247, 126, 243, 141, 0x507d82);
    c.line(271, 108, 277, 119, 0x527b7e);
    c.line(277, 119, 276, 127, 0x527b7e);
    poly(c,
         {{0, 172},
          {28, 139},
          {51, 151},
          {90, 125},
          {112, 152},
          {145, 142},
          {181, 172},
          {224, 147},
          {260, 173},
          {298, 133},
          {328, 157},
          {352, 116},
          {384, 143},
          {416, 118},
          {453, 140},
          {480, 123},
          {480, 211},
          {0, 211}},
         0x284d5b);
    poly(c,
         {{0, 186},
          {33, 171},
          {71, 186},
          {108, 165},
          {144, 183},
          {188, 173},
          {224, 190},
          {272, 170},
          {309, 185},
          {350, 157},
          {390, 178},
          {423, 162},
          {480, 177},
          {480, 222},
          {0, 222}},
         0x326b70);
    // Another court on a distant ridge gives the compound a sense of scale.
    poly(
        c,
        {{25, 154}, {50, 149}, {63, 140}, {83, 139}, {105, 152}, {119, 159}, {79, 156}, {68, 155}, {51, 160}},
        0x234957);
    for (int k = 0; k < 3; ++k) {
        int y = 138 - 8 * k, b = 9 - 2 * k;
        c.rect(71 - b, y - 5, 2 * b + 1, 7, 0x214451);
        c.rect(69 - b, y, 2 * b + 5, 1, 0x56817e);
        for (int x = 72 - b; x <= 70 + b; x += 4)
            c.rect(x, y - 4, 2, 3, 0xaf9f73);
        poly(c,
             {{58 + k * 2, y - 7},
              {63 + k * 2, y - 6},
              {71, y - 11},
              {79 - k * 2, y - 6},
              {84 - k * 2, y - 7},
              {81 - k * 2, y - 4},
              {61 + k * 2, y - 4}},
             0x193945);
        c.line(61 + k * 2, y - 6, 71, y - 11, 0x587e78);
    }
    c.line(71, 111, 71, 106, 0x254c54);
    c.dot(71, 105, 0xa9a67d);
    for (int k = 0; k < 23; ++k) {
        int x = starsRng.range(29, 121), y = 151 + std::abs(x - 71) / 6;
        int h = starsRng.range(3, 10);
        poly(c, {{x - 3, y}, {x, y - h}, {x + 3, y}}, 0x224954);
    }
    // Broken mist banks follow separate valleys. Their soft tones stop at
    // the nearer rock; the river still has a clear dark center for the pet.
    poly(c,{{0,176},{41,169},{75,171},{112,166},{145,169},{183,166},
            {150,176},{120,177},{89,181},{56,176},{20,181},{0,179}},0x3d7379);
    poly(c,{{128,184},{166,179},{198,181},{229,176},{260,180},{288,175},
            {322,178},{307,185},{275,186},{242,190},{201,188},{167,189}},0x477c80);
    poly(c,{{6,201},{52,194},{95,196},{131,190},{202,194},{223,191},
            {206,198},{165,199},{129,202},{88,200},{52,205},{16,204}},0x40767a);
    poly(c,{{250,199},{291,191},{313,193},{331,189},{362,192},{357,198},
            {328,202},{309,199},{275,203}},0x447b7e);
    c.rect(106,172,32,1,0x538489);
    c.rect(185,184,27,1,0x538789);
    c.rect(260,187,34,1,0x54868a);
    c.rect(59,201,29,1,0x538084);
    // Short, stepped flecks of moonlight run down the open rock facets.
    for (int i = 0; i < 170; ++i) {
        int x = starsRng.range(168, 319), y = starsRng.range(74, 148);
        if (c.get(x, y) != 0x426d76)
            continue;
        for (int j = 0; j < 4; ++j)
            if (c.get(x - j / 2, y + j) == 0x426d76)
                c.blend(x - j / 2, y + j, 0x6f9992, .32f - j * .065f);
    }
    // Right-hand hanging cliff and mineral strata.
    poly(c,
         {{330, 132},
          {352, 126},
          {377, 133},
          {402, 119},
          {429, 128},
          {455, 117},
          {480, 124},
          {480, 252},
          {449, 247},
          {433, 224},
          {415, 239},
          {398, 211},
          {382, 209},
          {367, 179},
          {344, 168}},
         0x173b46);
    poly(c,
         {{335, 135},
          {358, 132},
          {371, 145},
          {356, 170},
          {366, 190},
          {381, 193},
          {388, 213},
          {374, 200},
          {358, 182},
          {346, 163}},
         0x396268);
    poly(c,
         {{410, 134},
          {427, 131},
          {418, 153},
          {435, 167},
          {428, 193},
          {439, 211},
          {433, 224},
          {417, 211},
          {407, 177}},
         0x244f58);
    poly(c, {{366, 148}, {376, 142}, {396, 148}, {391, 159}, {381, 157}, {377, 174}, {367, 170}}, 0x21454e);
    poly(c, {{440, 142}, {465, 134}, {479, 139}, {479, 144}, {459, 145}, {453, 161}, {443, 168}, {449, 151}},
         0x2c555d);
    poly(c, {{383, 179}, {395, 174}, {405, 182}, {399, 189}, {390, 186}, {388, 201}}, 0x315a60);
    c.line(366, 147, 380, 143, 0x52766e);
    c.line(380, 143, 395, 147, 0x52766e);
    c.line(441, 141, 465, 135, 0x577b70);
    c.line(444, 169, 453, 163, 0x456b65);
    for (int y = 147; y < 220; y += 9) {
        int x = 398 + (y * 13) % 37;
        c.line(x, y, x + 14, y - 2, 0x38636a);
    }
    c.line(337, 133, 368, 135, 0x719083);
    c.line(369, 135, 400, 123, 0x638779);
    c.line(401, 123, 432, 131, 0x78947f);
    // The wet ledges descend from the seep, not uniformly around the cliff.
    poly(c,{{344,151},{353,155},{357,168},{361,173},{357,180},{364,191},{372,194},
            {378,207},{373,204},{362,199},{353,189},{350,176},{346,167}},0x2c535e);
    poly(c,{{348,154},{354,157},{355,161},{360,166},{357,167},{353,163},{349,162}},0x527c7c);
    poly(c,{{356,171},{362,174},{362,181},{369,187},{374,191},{369,192},{361,188},{357,183}},0x436b70);
    c.line(350,157,355,158,0x76998d);
    c.line(353,165,357,167,0x628b84);
    c.line(361,186,367,189,0x658e87);
    poly(c,{{393,137},{408,135},{413,138},{403,143},{398,151},{391,151},
            {390,148},{397,144},{388,145}},0x2f5358);
    poly(c,{{400,135},{412,131},{420,133},{410,137},{405,137},{401,141},{394,141}},0x647565);
    // Waterfall tucked beside the temple cliff.
    poly(c,
         {{337, 145},
          {344, 146},
          {343, 166},
          {351, 184},
          {349, 209},
          {361, 226},
          {354, 228},
          {345, 210},
          {346, 184},
          {338, 168}},
         0x83b3af);
    c.line(340, 150, 341, 168, 0xc2d1be);
    c.line(341, 169, 348, 186, 0xadd2c5);
    c.line(348, 188, 347, 209, 0xadcfc1);
    oval(c, 356, 229, 18, 3, 0x4a8485);
    c.rect(347, 228, 20, 1, 0x88b7ab);
    poly(c,{{337,150},{339,165},{342,168},{343,182},{346,191},{345,205},
            {352,220},{349,220},{343,207},{343,189},{340,182},{339,174},{335,163}},0x517e83);
    c.line(341,153,340,165,0xe0e0c6);
    c.line(345,183,347,189,0xd3dcca);
    c.line(349,213,355,224,0xbad9cc);
    for(const auto& p : {P{340,229},P{348,232},P{365,230},P{371,233}}) {
        c.rect(p.first,p.second,6,1,0x75a5a3);
        c.rect(p.first+2,p.second+1,9,1,0x4c8188);
    }
    // Main gate, two flanking towers, raised terrace.
    c.rect(347, 124, 89, 5, 0x7b8971);
    c.rect(351, 129, 80, 3, 0x3a5a54);
    c.rect(359, 119, 65, 4, 0xa3a17b);
    tower(c, 365, 119, 20, 2);
    tower(c, 424, 116, 17, 3);
    c.rect(379, 98, 32, 23, 0x385653);
    c.rect(380, 96, 3, 26, 0xc3a575);
    c.rect(407, 96, 3, 26, 0xb7a06e);
    c.rect(387, 101, 15, 20, 0x183c42);
    c.rect(389, 103, 11, 16, 0x264b4c);
    c.rect(391, 102, 7, 2, 0xe7b75f);
    c.rect(377, 94, 36, 4, 0x8e936d);
    roof(c, 395, 91, 48, 13);
    roof(c, 395, 75, 31, 10);
    c.rect(386, 79, 19, 9, 0x43615a);
    c.rect(389, 80, 4, 6, 0xe9c279);
    c.rect(398, 80, 4, 6, 0xe9c279);
    roof(c, 395, 75, 31, 10);
    // Timber brackets, ridge ornaments and a framed temple plaque.
    c.rect(388, 91, 15, 5, 0x1d3c42);
    c.rect(389, 91, 13, 1, 0xc5ad76);
    for (int x = 391; x <= 400; x += 3)
        c.rect(x, 93, 1, 2, 0xd6bd7e);
    for (int x : {382, 388, 402, 408}) {
        c.rect(x, 98, 2, 2, 0xc5a678);
        c.dot(x + 1, 100, 0x9a8e65);
    }
    c.rect(383, 118, 3, 4, 0x9f9473);
    c.rect(404, 118, 3, 4, 0x9f9473);
    // Vermilion doors and fitted lattice set the moonlit jade roofs apart.
    c.rect(382,101,2,16,0xa65e50);
    c.rect(406,101,2,16,0xaa6753);
    c.rect(387,105,2,14,0x865449);
    c.rect(401,105,2,14,0x865449);
    c.rect(390,105,10,12,0x9d674d);
    for(int x : {391,395,398}) c.rect(x,106,2,10,0x5c463e);
    c.rect(390,108,10,1,0xc18d61);
    c.rect(390,113,10,1,0xc18d61);
    c.dot(394,115,0xf4c380); c.dot(396,115,0xf4c380);
    c.rect(389,119,13,1,0xd2ac70);
    // Tiny carved balustrade and hanging lamps.
    for (int x = 350; x < 435; x += 6) {
        c.rect(x, 120, 1, 5, 0xb6b392);
        c.dot(x, 119, 0xd4c7a0);
    }
    c.rect(348, 122, 89, 1, 0x9aab8a);
    for (int x : {381, 408}) {
        c.line(x, 99, x, 107, 0xb2a37c);
        oval(c, x, 109, 2, 3, 0xd5a25b);
        c.dot(x, 108, 0xf6d889);
    }
    for (int j = 0; j < 4; ++j) {
        c.rect(380 - j * 2, 125 + j * 3, 25 + j * 4, 1, 0x92957a);
        c.rect(380 - j * 2, 126 + j * 3, 25 + j * 4, 1, 0x45645c);
    }
    for (int x : {352, 434}) {
        c.line(x, 125, x, 132, 0x8b9473);
        oval(c, x, 134, 2, 3, 0xe0b86e);
        c.dot(x, 133, 0xf4d58a);
    }
    pine(c, 450, 133, 39, -1);
    pine(c, 475, 138, 55, -1);
    pine(c, 331, 148, 29, -1);
    // Distant bridge with a reflected arch.
    for (int x = 38; x < 126; ++x) {
        double u = double(x - 82) / 44.;
        int y = 202 - int(8. * (1. - u * u));
        c.rect(x, y, 1, 4, 0x7f9382);
        if (x % 7 == 0)
            c.rect(x, y - 5, 1, 5, 0xa6ac8b);
    }
    c.line(38, 197, 68, 188, 0x7b9d90);
    c.line(68, 188, 97, 188, 0x7b9d90);
    c.line(97, 188, 125, 197, 0x7b9d90);
    c.rect(49, 203, 3, 10, 0x31585d);
    c.rect(112, 201, 3, 11, 0x31585d);
    // Bridge reflection and darker water directly under the arches.
    poly(c,{{39,208},{57,205},{71,200},{91,200},{110,205},{126,209},
            {120,213},{95,212},{78,209},{57,213},{40,212}},0x244c59);
    c.line(49,204,72,200,0x88a698);
    c.line(75,199,91,199,0x9cb6a0);
    c.line(94,200,114,204,0x799b92);
    c.rect(42,215,15,1,0x638986);
    c.rect(62,211,18,1,0x67928d);
    c.rect(91,211,14,1,0x588687);
    c.rect(109,216,16,1,0x507b7c);
    // Calm open water; broken brushlike reflections, no noise field.
    for (int i = 0; i < 64; ++i) {
        int y = 211 + (i * 17) % 83;
        int x = (i * 73) % 470;
        int len = 3 + (i * 11) % 24;
        Color col = (i % 3 == 0) ? 0x397279 : 0x28545f;
        c.rect(x, y, len, 1, col);
    }
    for (int i = 0; i < 15; ++i) {
        int y = 219 + i * 4;
        int x = 112 + ((i * 17) % 19) - 9;
        int len = 18 + (i * 7) % 26;
        c.rect(x, y, len, 1, mix(0x688b87, 0x2d5964, float(i) / 18.f));
    }
    // Shattered amber reflections beneath the hanging lanterns.
    for (int i = 0; i < 12; ++i) {
        int y = 236 + i * 4;
        int xx = 405 + ((i * 7) % 17) - 8;
        int ww = 3 + (i * 5) % 12;
        Color a = mix(0x877a55, 0x2b5b63, float(i) / 15.f);
        c.rect(xx, y, ww, 1, a);
        if (i % 3 == 0)
            c.rect(xx + 19, y + 1, ww / 2, 1, mix(a, 0x2b5b63, .25f));
    }
    // Foreground shore frames the open character stage.
    poly(c,
         {{0, 239},
          {27, 233},
          {51, 241},
          {70, 238},
          {83, 249},
          {115, 253},
          {137, 266},
          {157, 276},
          {178, 300},
          {0, 300}},
         0x12313c);
    poly(c,
         {{0, 245},
          {28, 240},
          {54, 247},
          {74, 244},
          {91, 255},
          {117, 258},
          {140, 274},
          {119, 271},
          {89, 261},
          {61, 260},
          {39, 251}},
         0x285452);
    poly(c, {{363, 274}, {389, 264}, {417, 265}, {435, 253}, {457, 258}, {480, 250}, {480, 300}, {340, 300}},
         0x12353f);
    pine(c, 22, 267, 67, 1);
    pine(c, 53, 262, 43, -1);
    pine(c, 459, 282, 53, -1);
    // Reed groups along the bank alternate between clustered seed heads and
    // patches of quiet dark shoreline.
    for (int x : {5, 13, 26, 42, 66, 71, 83, 100, 123, 131, 143}) {
        int y = 270 + x / 6;
        c.line(x, y, x + 2, y - 6 - (x % 7), 0x456963);
        c.line(x, y, x - 3, y - 3, 0x315651);
        if(x%3==0) c.rect(x+2,y-8-(x%7),1,3,0x7d8c70);
    }
    for (int x = 384; x < 480; x += 8) {
        int y = 283 - (x - 384) / 5;
        c.line(x, y, x + 2, y - 6, 0x4a7165);
    }
}
} // namespace
namespace {
void halo(Canvas c,int x,int y,int radius,Color col,float strength) {
    for(int j=-radius;j<=radius;++j) for(int i=-radius;i<=radius;++i) {
        const float d=float(i*i+j*j)/float(radius*radius);
        if(d<1.f) c.blend(x+i,y+j,col,strength*(1.f-d)*(1.f-d));
    }
}
// One widening ellipse of single pixels, as a fish or a lantern stirs the lake.
void ripple(Canvas c,int x,int y,double age,Color col) {
    if(age<0. || age>=1.5) return;
    const float u=float(age/1.5), a=(1.f-u)*(1.f-u)*.62f;
    const int rx=3+int(u*17.f), ry=1+int(u*5.f);
    for(int k=0;k<32;++k) {
        const double ang=k*.196349540849362;
        c.blend(x+int(std::cos(ang)*rx),y+int(std::sin(ang)*ry),col,a);
    }
}
// Paper lotus lamps drift down the open water with a wavering reflection.
void riverLanterns(Canvas c,double t,int count) {
    constexpr int lanes[]{218,223,228,233,238};
    for(int i=0;i<count/14;++i) {
        const int lane=i%5, span=lane==4?268:362;
        const int x=352-int(std::fmod(t*(1.1+i*.17)+i*97.,double(span)));
        const int y=lanes[lane]+(i/5)%2;
        halo(c,x,y,4,0xffb060,.15f);
        c.blend(x,y-1,0xfff0c0,.95f);
        c.blend(x-1,y,0xe7a3a0,.92f); c.blend(x,y,0xffd98a,.95f); c.blend(x+1,y,0xe7a3a0,.92f);
        c.blend(x,y+1,0xa86a72,.9f);
        for(int j=1;j<=4;++j) {
            const int sway=int(std::sin(t*2.7+i*1.9+j*2.2)*1.3);
            c.blend(x+sway,y+1+j,0xffcf84,(.36f-.07f*j)*(.7f+.3f*float(std::sin(t*5.1+j+i))));
        }
    }
}
// Each koi leaves a ring where it breaks the surface and another where it lands.
void koi(Canvas c,double t) {
    constexpr int home[][3]{{214,245,-1},{312,236,-1},{150,258,1}};
    for(int i=0;i<3;++i) {
        const double cycle=std::fmod(t+i*3.1,9.3);
        const int x=home[i][0], y=home[i][1], dir=home[i][2];
        ripple(c,x,y,cycle,0xa9cfc6);
        ripple(c,x+dir*26,y,cycle-1.15,0xa9cfc6);
        if(cycle>=1.15) continue;
        const float u=float(cycle/1.15), fade=float(std::clamp(std::min(u*7.,(1.-u)*7.),0.,1.));
        const int bx=x+int(dir*26.*cycle/1.15), by=y-int(92.*u*(1-u));
        // The body follows the tangent: nose first, tail last.
        const float tx=dir*26.f, ty=-92.f*(1.f-2.f*u);
        const float len=std::sqrt(tx*tx+ty*ty);
        for(int k=0;k<6;++k) {
            const float q=k/len*1.35f;
            c.blend(bx-int(tx*q),by-int(ty*q),k<2?0xfff4e6:k<4?0xffb070:0xd8603a,fade);
        }
        c.blend(bx-dir,by-1,0xfff4e6,fade*.85f);
        // Droplets fall back around the landing ring.
        const double landing=cycle-1.15;
        if(landing>=0. && landing<.4) for(int k=0;k<4;++k) {
            const float v=float(landing/.4);
            c.blend(x+dir*26+(k-1)*3,y-int(9.f*v*(1-v)*2.f)-int(v*2.f),0xc9ded0,(1.f-v)*.8f);
        }
    }
}
}
void moonvaleBase(Canvas c) {
    scenery(c);
}
void moonvaleFrame(Canvas c, double time, int density) {
    const double t = std::isfinite(time) ? std::fmod(time, 86400.) : 0.;
    const int count = std::clamp(density, 25, 200);
    // Long-period motion uses double phase before integer conversion.
    for (int i = 0; i < count / 7; ++i) {
        double q = t * .19 + double(i) * 2.399;
        int x = 43 + (i * 71) % 405 + int(std::sin(q) * 7.);
        int y = 161 + (i * 37) % 104 + int(std::cos(q * .71) * 4.);
        float a = float(.35 + .4 * (.5 + .5 * std::sin(q * 1.3)));
        c.blend(x, y, 0xe7d68d, a);
        if (i % 3 == 0) {
            c.blend(x - 1, y, 0xa5c697, a * .25f);
            c.blend(x + 1, y, 0xa5c697, a * .25f);
        }
    }
    for (int i = 0; i < count / 3; ++i) {
        const int y=218+(i*13)%63;
        const double phase=t*.34+y*.15+i*.72;
        const float swell=float(std::sin(phase));
        const int x=91+(i*43)%235+int(swell*4);
        const int len=3+(i*3)%11;
        const float opacity=.13f+.10f*swell;
        lightStroke(c,x,y,len,i%6==0 ? 1 : 0,0x86b6a9,0x4d8f94,opacity);
    }
    // Thin cloud ribbons drift slowly in the upper valley.
    for (int i = 0; i < 3; ++i) {
        int x = int(std::fmod(t * 1.4 + i * 177., 620.)) - 110;
        int y = 110 + i * 23;
        for (int k=0;k<7;++k) {
            const int a=std::max(0,x+k*9);
            const int b=std::min(318,x+k*9+13+(k%3)*2);
            const int rise=(k-3)*(k-3)/5;
            if (b>a)
                lightStroke(c,a,y+rise,b-a,k<3 ? -1 : 1,0x6f9a9f,0x588288,.16f+.04f*(k%2));
        }
    }
    // A pair of cranes crosses the moon in staggered wing beats.
    double travel = std::fmod(t + 2., 63.);
    if (travel < 36.)
        for (int i = 0; i < 2; ++i) {
            int x = int(travel * 11) - 18 - i * 17;
            int y = 55 - i * 9 + int(3 * std::sin(travel * .39 + i * .5));
            if (x >= 330)
                continue;
            int wing = int(4 * std::sin(4 * t - i * 1.3));
            Color feather = ((x - 123) * (x - 123) + (y - 48) * (y - 48) < 450) ? 0x304e57 : 0xb7c9bb;
            c.line(x - 4, y + 1, x, y, feather);
            c.line(x, y, x + 3, y - 1, feather);
            c.line(x, y, x - 2, y - wing, feather);
            c.line(x - 2, y - wing, x - 4, y - wing, feather);
            c.line(x, y, x + 1, y - wing / 2, feather);
            c.dot(x + 4, y - 1, 0xc3ac74);
        }
    for (int i = 0; i < 14; ++i) {
        int x = 122 + int(7 * std::sin(t * .48 + i * 3.14)) + i % 4;
        int y = 216 + i * 4;
        int len = 2 + int((5 + i * .35) * (1 + std::sin(t * 1.2 + i)));
        for (int n = -len; n <= len; ++n)
            c.blend(x + n, y, 0xd5d099, .38f - .019f * i);
    }
    // Three braided ribbons follow the painted bends. A common travel
    // curve accelerates each water parcel, then carries the same pulse into
    // grounded foam at the bottom instead of firing unrelated particles.
    constexpr double cascadePeriod=4.2, fallTime=2.55;
    const double cycle=std::fmod(t,cascadePeriod);
    auto streamX=[](int y) {
        if(y<168) return 340;
        if(y<185) return 340+(y-168)*7/17;
        if(y<209) return 347;
        return 347+(y-209)*9/17;
    };
    for(int strand=0;strand<3;++strand) {
        double age=cycle+strand*cascadePeriod/3.;
        if(age>=cascadePeriod) age-=cascadePeriod;
        if(age<fallTime) {
            const double u=age/fallTime;
            const int head=148+int(77.*u*(.34+.66*u));
            const int tail=5+int(8.*u);
            const float entry=float(std::min(1.,u*10.));
            for(int k=0;k<tail && head-k>=148;++k) {
                const int y=head-k, x=streamX(y)+strand-1;
                const float alpha=entry*(1.f-float(k)/float(tail));
                c.blend(x,y,strand==1?0xe0ead8:0xc5e0d5,.66f*alpha);
                if(k<4) c.blend(x+1,y,0x84bbb6,.28f*alpha);
            }
        } else {
            const double p=(age-fallTime)/(cascadePeriod-fallTime);
            const float fade=float((1.-p)*(1.-p));
            const int rx=4+int(18.*p);
            const float rise=float(5.*p*(1.-p)*4.);
            for(int k=-rx;k<=rx;++k) {
                const float u=float(k)/float(rx);
                const int y=229+int(2.*p*(1.-u*u));
                if((k+rx)%5<3) c.blend(356+k,y,0xb6d3bf,.59f*fade);
                if(std::abs(k)<rx/2 && (k+rx)%3==0)
                    c.blend(356+k,y-1-int(rise),0xc9ded0,.34f*fade);
            }
        }
    }
    const P stars[] = {{44, 26},  {76, 51},  {176, 23}, {207, 49}, {248, 20}, {275, 65},
                       {317, 32}, {360, 17}, {416, 35}, {453, 59}, {192, 77}, {28, 80}};
    int n = 0;
    for (auto p : stars) {
        float a = float(.3 + .7 * (.5 + .5 * std::sin(t * .7 + n * 2.1)));
        c.dot(p.first, p.second, mix(0x334a60, 0xbac7be, a));
        if (n % 4 == 0) {
            c.blend(p.first - 1, p.second, 0xaabcb2, a * .18f);
            c.blend(p.first + 1, p.second, 0xaabcb2, a * .18f);
        }
        ++n;
    }
    // The gate lamps breathe together, with a slight delay along the terrace.
    const P lamps[] = {{381, 109}, {408, 109}, {352, 134}, {434, 134},
                       {391, 82},  {400, 82},  {364, 87},  {424, 63}};
    n = 0;
    for (auto p : lamps) {
        float a = float(.44 + .2 * std::sin(t * .85 + n * .49));
        for (int y = -3; y <= 3; ++y)
            for (int x = -4; x <= 4; ++x) {
                float fall = 1.f - float(x * x + y * y) / 26.f;
                if (fall > 0)
                    c.blend(p.first + x, p.second + y, 0xe8b868, a * fall * .14f);
            }
        c.blend(p.first, p.second, 0xffe1a0, a);
        ++n;
    }
    // A tiny lantern bearer crosses the far bridge, out of the companion stage.
    double walk = std::fmod(t, 104.) / 104.;
    int px = 40 + int((walk < .5 ? walk * 2. : (1. - walk) * 2.) * 82.);
    double u = double(px - 82) / 44.;
    int py = 202 - int(8. * (1. - u * u));
    c.rect(px, py - 8, 2, 2, 0xb2b49a);
    c.rect(px - 1, py - 6, 3, 4, 0x1b3841);
    int step = int(t * 1.5) % 2;
    c.dot(px - 1 + step, py - 1, 0x263f45);
    c.dot(px + 1 - step, py - 1, 0x263f45);
    int lx = px + (walk < .5 ? 4 : -4);
    c.line(px + 1, py - 5, lx, py - 4, 0x84917b);
    c.line(lx, py - 4, lx, py - 2, 0x9c9670);
    c.rect(lx - 1, py - 2, 2, 3, 0xe4b565);
    c.dot(lx, py - 1, 0xffdfa0);
    for (int j = 0; j < 4; ++j)
        c.rect(lx - 2 + (j % 2), 211 + j * 3, 3 + j % 3, 1, mix(0x8c865c, 0x2e5d63, float(j) / 5.f));
    double meteor = std::fmod(t + 19., 43.);
    if (meteor < 1.3) {
        int x = 233 + int(meteor * 58.), y = 22 + int(meteor * 23.);
        for (int k = 0; k < 15; ++k)
            c.blend(x - k, y - k / 3, 0xe1e2bd, float(15 - k) / 18.f);
        c.dot(x, y, 0xf2e8c9);
    }
    // The moon's halo breathes on an eleven second cycle.
    const float breath = float(.5 + .5 * std::sin(t * 6.283185307179586 / 11.));
    for (int r = 39; r < 39 + int(breath * 8.); ++r) {
        const float a = .085f * breath * float(39 + int(breath * 8.) - r) / 8.f;
        for (int k = 0; k < 96; ++k) {
            const double ang = k * 6.283185307179586 / 96.;
            c.blend(123 + int(std::cos(ang) * r), 48 + int(std::sin(ang) * r), 0xb6c8d2, a);
        }
    }
    // Broken arcs of warm and cool pigment ride the halo's existing breath.
    // The gaps move slowly; the crescent itself stays completely still.
    for (int i=0;i<18;++i) {
        const double a=i*.61+t*.065;
        const double radius=23.+(i%3)*5.+breath*1.4;
        const float coat=.13f+.12f*float(.5+.5*std::sin(a*1.7));
        for(int k=0;k<7;++k) {
            const double q=a+k*.034;
            const int x=123+int(std::cos(q)*radius);
            const int y=48+int(std::sin(q)*radius*.83);
            c.blend(x,y,i%3==0 ? 0xdfc77c : 0x719db6,coat*(k==0 || k==6 ? .45f : 1.f));
        }
    }
    // Lotus petals ride the valley wind from the gate toward the far shore.
    for (int i = 0; i < count / 22; ++i) {
        const double speed = 3.5 + (i * 7 % 5) * .9;
        const int x = int(std::fmod(i * 83 + t * speed, 520.)) - 20;
        const int y = 150 + (i * 37) % 82 + int(9 * std::sin(t * .6 + i * 1.7));
        const bool turn = int(t * 1.3 + i * .9) % 2;
        c.blend(x, y, i % 2 ? 0xf2bcaf : 0xda9e9c, .78f);
        c.blend(x + (turn ? 1 : 0), y + (turn ? 0 : 1), i % 2 ? 0xda9e9c : 0xf2bcaf, .66f);
    }
    riverLanterns(c, t, count);
    koi(c, t);
}
} // namespace drift
