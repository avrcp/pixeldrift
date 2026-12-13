#include "policy.h"
#include "scenes.h"
#include "activity.h"
#include "reaction.h"
#include <limits>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <vector>

namespace {
using namespace drift;
constexpr std::size_t pixelCount = static_cast<std::size_t>(W) * H;
int checks = 0;

// Keep every check active under /DNDEBUG and optimized release builds.
void require(bool condition, const char* message) {
    ++checks;
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

std::vector<Color> copyPixels(const Color* p, size_t count = pixelCount) { return {p, p + count}; }
bool samePixels(const Color* p, const std::vector<Color>& v) {
    return std::equal(v.begin(), v.end(), p);
}

void testCanvas() {
    constexpr std::size_t guard = 64;
    constexpr Color marker = 0xdeadbeefu;
    std::vector<Color> storage(pixelCount + guard * 2, marker);
    Canvas c{storage.data() + guard};
    c.rect(0, 0, W, H, 0);
    c.dot(-1, 0, marker); c.dot(W, H - 1, marker);
    c.dot(0, -1, marker); c.dot(W - 1, H, marker);
    c.blend(-1, H, marker, 1.f);
    require(c.get(-1, 0) == 0 && c.get(W, H - 1) == 0, "get clips x");
    require(c.get(0, -1) == 0 && c.get(W - 1, H) == 0, "get clips y");
    c.rect(-2, -3, 5, 5, 0x123456);
    require(c.get(0, 0) == 0x123456 && c.get(2, 1) == 0x123456, "top-left rectangle clip");
    require(c.get(3, 1) == 0 && c.get(2, 2) == 0, "rectangle exclusive edges");
    c.rect(W - 2, H - 1, 8, 5, 0xabcdef);
    require(c.get(W - 1, H - 1) == 0xabcdef, "bottom-right rectangle clip");
    c.rect(-10, 5, 3, 8, marker); c.rect(2, 2, 0, 6, marker);
    c.rect(2, 2, -2, 4, marker); c.rect(2, 2, 6, 0, marker);
    require(c.get(2, 2) == 0, "empty and outside rectangles do nothing");
    c.line(-10, 8, W + 10, 8, 0x456789);
    require(c.get(0, 8) == 0x456789 && c.get(W - 1, 8) == 0x456789, "line clips both endpoints");
    c.line(W - 1, H + 5, W - 1, H - 3, 0x987654);
    require(c.get(W - 1, H - 1) == 0x987654, "reversed vertical line clips");
    c.line(-5, -5, 5, 5, 0x102030);
    require(c.get(0, 0) == 0x102030 && c.get(5, 5) == 0x102030, "diagonal clips and includes endpoint");
    c.dot(10, 10, 0x102030);
    c.blend(10, 10, 0xfefdfc, -2.f);
    require(c.get(10, 10) == 0x102030, "blend clamps negative alpha");
    c.blend(10, 10, 0xfefdfc, 2.f);
    require(c.get(10, 10) == 0xfefdfc, "blend clamps high alpha");
    require(std::all_of(storage.begin(), storage.begin() + guard, [marker](Color v) { return v == marker; }), "canvas prefix guard");
    require(std::all_of(storage.end() - guard, storage.end(), [marker](Color v) { return v == marker; }), "canvas suffix guard");
    require(mix(0, 0xffffff, .5f) == 0x7f7f7f || mix(0, 0xffffff, .5f) == 0x808080, "mix channel midpoint");
}

void testCoverage() {
    Coverage half{{0, 0, 2400, 1600}};
    require(!half.add({0, 0, 1200, 1600}) && half.hits == 192, "half screen stays active");
    require(!half.add({0, 0, 1200, 1600}) && half.hits == 192, "duplicate windows do not double count");
    require(!half.add({600, 0, 1800, 1600}) && half.hits == 288, "overlap counts union");
    require(half.add({1800, 0, 2400, 1600}) && half.hits == 384, "adjacent windows complete coverage");
    Coverage negative{{-2400, -1600, 0, 0}};
    require(!negative.add({0, -1600, 2400, 0}) && negative.hits == 0, "touching foreign monitor excluded");
    require(!negative.add({-3000, -2000, -1200, 100}) && negative.hits == 192, "negative coordinates clipped");
    require(negative.add({-1200, -1600, 0, 0}) && negative.hits == 384, "negative monitor fully covered");
    Coverage outside{{0, 0, 2400, 1600}};
    outside.add({-500, -500, 0, 0}); outside.add({2400, 0, 2500, 1600});
    outside.add({10, 10, 10, 400}); outside.add({300, 300, 200, 200});
    require(outside.hits == 0 && !outside.full(), "outside and empty windows excluded");
    require(outside.add({-10, -10, 2500, 1700}), "oversized window covers monitor");
    Coverage threshold{{0, 0, 2400, 1600}};
    for (int i = 0; i < 364; ++i) {
        const int x = i % Coverage::nx * 100;
        const int y = i / Coverage::nx * 100;
        require(!threshold.add({x, y, x + 100, y + 100}), "below 95 percent must not pause");
    }
    require(threshold.hits == 364 && !threshold.full(), "364 of 384 is below 95 percent");
    require(threshold.add({400, 1500, 500, 1600}) && threshold.hits == 365, "365 of 384 crosses 95 percent");
    require(threshold.add({400, 1500, 500, 1600}) && threshold.hits == 365, "covered state remains idempotent");
    Coverage boundary{{0, 0, 2400, 1600}};
    boundary.add({0, 0, 50, 1600});
    require(boundary.hits == 0, "sample centre at right edge is excluded");
    boundary.add({50, 0, 51, 1600});
    require(boundary.hits == 16, "sample centre at left edge is included");
}

void testPolicy() {
    // All combinations verify both independent reasons and precedence while paused.
    for (unsigned mask = 0; mask < 512; ++mask) {
        Policy p;
        p.manual = (mask & 1) != 0; p.locked = (mask & 2) != 0;
        p.off = (mask & 4) != 0; p.battery = (mask & 8) != 0;
        p.freezeBattery = (mask & 16) != 0; p.minimized = (mask & 32) != 0;
        p.ready = (mask & 64) != 0; p.covered = (mask & 128) != 0;
        p.saver = (mask & 256) != 0;
        const State expected = p.manual ? State::Manual : p.locked ? State::Locked
            : p.off ? State::ScreenOff : p.battery && p.freezeBattery ? State::Battery
            : p.minimized ? State::Minimized : !p.ready ? State::Retry
            : p.covered ? State::Covered : State::Active;
        require(p.state() == expected, "pause precedence across all flag combinations");
        require(p.fps(24) == (expected != State::Active ? 0 : (p.battery || p.saver) ? 6 : 24), "fps respects every pause and battery/saver combination");
        require(p.fps(4) == (expected != State::Active ? 0 : 4), "battery cap never increases a lower requested rate");
    }
    Policy p;
    require(p.state() == State::Retry && p.fps(24) == 0, "unattached default retries without rendering");
    p.ready = true; p.battery = true;
    require(p.state() == State::Active && p.fps(24) == 6, "battery alone reduces frame rate");
    p.freezeBattery = true;
    require(p.state() == State::Battery && p.fps(24) == 0, "battery freeze pauses");
    p.battery = false;
    require(p.state() == State::Active && p.fps(24) == 24, "AC resumes with freeze preference enabled");
}

void testScenes() {
    auto world = std::make_unique<World>();
    std::vector<Scene> scenes;
    for (int id = 0; id < sceneCount; ++id) scenes.push_back(static_cast<Scene>(id));
    constexpr double times[]{0., 13.25, 86400., 315360000.25};
    for (Scene scene : scenes) {
        require(world->reset(scene), "valid scene reset succeeds");
        require(world->width() == (scene==Scene::Sect ? 1280 : sceneDef(scene).smooth ? SW : W) &&
            world->height() == (scene==Scene::Sect ? 800 : sceneDef(scene).smooth ? SH : H), "scene selects its logical canvas dimensions");
        require(world->frame == world->background + world->count(), "active canvas owns two contiguous buffers");
        const auto base = copyPixels(world->background, world->count());
        if(scene==Scene::Sect) {
            require(!loadSect(nullptr), "reject null destination");
            const auto dark=std::count_if(base.begin(),base.end(),[](Color v) {
                return ((v>>16)+((v>>8)&255u)+(v&255u))<270;
            });
            require(size_t(dark)>base.size()*3/4, "night landscape keeps the desktop dark");
            world->render(1.,100);
            const auto view=copyPixels(world->frame,world->count());
            world->render(2.5,100);
            auto changes=[&](int left,int top,int right,int bottom) {
                int total=0;
                for(int y=top;y<bottom;++y) for(int x=left;x<right;++x) {
                    int i=y*world->width()+x;
                    if(view[i]!=world->frame[i]) ++total;
                }
                return total;
            };
            require(changes(30,10,500,210)>50,"night sky moves");
            require(changes(645,450,706,536)>50,"waterfall streams move");
            require(changes(197,490,459,544)>500,"valley mist drifts");
            require(changes(836,307,962,352)>60,"temple windows flicker");
        }
        require(std::all_of(base.begin(), base.end(), [](Color v) { return v <= 0xffffff; }), "base pixels use valid BGRX colors");
        require(std::any_of(base.begin() + 1, base.end(), [&base](Color v) { return v != base[0]; }), "base is a nonempty landscape");
        for (double time : times) {
            world->render(time, 100);
            const auto first = copyPixels(world->frame, world->count());
            require(std::all_of(first.begin(), first.end(), [](Color v) { return v <= 0xffffffu; }), "animated pixels use valid BGRX colors");
            require(!samePixels(world->frame, base), "scene animates at ordinary and long running times");
            world->render(time, 100);
            require(samePixels(world->frame, first), "same time is deterministic without accumulated frame state");
            world->render(time + 3.125, 100);
            require(!samePixels(world->frame, first), "scene advances at ordinary and long running times");
            world->render(time, 50);
            const auto low = copyPixels(world->frame, world->count());
            world->render(time, 150);
            require(!samePixels(world->frame, low), "particle density visibly changes every scene");
            require(samePixels(world->background, base), "animation preserves cached background");
        }
        world->render(13.25, 100);
        const auto originalFrame = copyPixels(world->frame, world->count());
        for (Scene alternate : scenes) {
            require(world->reset(alternate), "alternate scene reset succeeds");
            world->render(123., 150);
            require(world->reset(scene), "valid scene reset succeeds");
            require(samePixels(world->background, base), "scene switching rebuilds identical background");
            world->render(13.25, 100);
            require(samePixels(world->frame, originalFrame), "scene switching is reentrant");
        }
        // A base must overwrite all input pixels; canaries also catch scene writes
        // past either actual logical buffer rather than only canvas primitives.
        constexpr std::size_t guard = 64;
        constexpr Color marker = 0xdeadbeefu;
        std::vector<Color> pixels(world->count() + guard * 2, marker);
        Color* canvas = pixels.data() + guard;
        require(sceneDef(scene).base(canvas), "base resource loaded");
        require(samePixels(canvas, base), "base fully overwrites a poisoned buffer");
        for (double time : times) sceneDef(scene).animate(canvas, time, 150);
        require(std::all_of(pixels.begin(), pixels.begin() + guard, [marker](Color v) { return v == marker; }), "scene prefix guard");
        require(std::all_of(pixels.end() - guard, pixels.end(), [marker](Color v) { return v == marker; }), "scene suffix guard");
    }
    for (int id : {-1, sceneCount, (std::numeric_limits<int>::max)()}) {
        const Scene oldScene = world->scene;
        Color* const oldBackground = world->background;
        Color* const oldFrame = world->frame;
        const auto before = copyPixels(world->background, world->count());
        const auto beforeFrame = copyPixels(world->frame, world->count());
        require(!validScene(id) && !world->reset(static_cast<Scene>(id)), "invalid scene is rejected");
        require(world->scene == oldScene && world->background == oldBackground &&
            world->frame == oldFrame && samePixels(world->background, before), "invalid scene preserves current allocation and background");
        require(samePixels(world->frame, beforeFrame), "invalid scene preserves displayed frame");
    }
}

// 1.8 scenes add named travellers and living light. Each check looks at the
// same pixels the viewer sees, through the positions the painters use.
void testTravellers() {
    World world;
    // Pixels inside a rectangle that differ from the cached background.
    auto changed = [&](int left, int top, int right, int bottom) {
        int total = 0;
        for (int y = top; y < bottom; ++y) for (int x = left; x < right; ++x) {
            const std::size_t i = static_cast<std::size_t>(y) * world.width() + x;
            total += world.frame[i] != world.background[i];
        }
        return total;
    };
    auto at = [&](int x, int y) { return world.frame[static_cast<std::size_t>(y) * world.width() + x]; };
    auto base = [&](int x, int y) { return world.background[static_cast<std::size_t>(y) * world.width() + x]; };

    // Harbor: the lantern boat keeps to the open water and is always drawn.
    require(world.reset(Scene::Harbor), "harbor resets for its travellers");
    for (double time : {0., .4, 2.25, 13.25, 41.7, 86400.5}) {
        world.render(time, 100);
        const Spot boat = harborBoat(time);
        require(boat.x >= 187 && boat.x <= 205 && boat.y >= 237 && boat.y <= 238, "lantern boat stays in its channel");
        require(at(boat.x - 6, boat.y + 1) == 0x3a2547, "lantern boat hull is drawn over the water");
        require(at(boat.x - 5, boat.y) != base(boat.x - 5, boat.y) && at(boat.x - 4, boat.y + 2) != base(boat.x - 4, boat.y + 2),
                "lantern boat leaves a lit rim and a dark keel on the water");
        require(at(boat.x + 3, boat.y - 4) != base(boat.x + 3, boat.y - 4), "lantern boat lamp is lit");
    }
    require(harborBoat(0.).x != harborBoat(11.).x, "lantern boat rides the swell");
    // The beacon swings from the sea up across the sky. Falling stars never
    // reach the lower band, so its count belongs to the beam alone.
    world.render(7., 100);
    const int seaBand = changed(280, 128, 360, 176), skyBand = changed(180, 50, 250, 115);
    world.render(21., 100);
    require(seaBand > changed(280, 128, 360, 176) + 80, "beacon dips to the sea");
    require(changed(180, 50, 250, 115) > skyBand + 80, "beacon rises across the sky");
    // A loose flock crosses the upper sky and is gone once it has passed.
    world.render(3.5, 100);
    int gulls = 0;
    for (int y = 20; y < 80; ++y) for (int x = 230; x < 320; ++x) gulls += at(x, y) == 0x3a1f45;
    require(gulls >= 10, "gulls return across the upper sky");
    world.render(22., 100);
    int strays = 0;
    for (int y = 0; y < 110; ++y) for (int x = 0; x < W; ++x) strays += at(x, y) == 0x3a1f45;
    require(strays == 0, "sky is clear once the flock has passed");

    // Station: one express every 52 seconds, nose first at eight seconds.
    require(world.reset(Scene::Station), "station resets for the night train");
    require(stationTrain(1.) == -1000 && stationTrain(7.99) == -1000, "no train before the first service");
    const int entering = stationTrain(8.05);
    require(entering < 0 && entering >= -24, "night train enters just off the left edge");
    require(stationTrain(11.5) == 298, "night train keeps a fixed speed");
    require(stationTrain(15.5) == 666 && stationTrain(15.9) == -1000, "night train stays until its tail lamp leaves");
    require(stationTrain(52.) == -1000 && stationTrain(60.05) == entering, "the service repeats every 52 seconds");
    world.render(1., 100);
    const int quiet = changed(40, 228, 470, 262);
    world.render(11.5, 100);
    require(changed(40, 228, 470, 262) > quiet + 500, "night train fills the running line as it passes");
    const auto passing = copyPixels(world.frame, world.count());
    world.render(11.5, 100);
    require(samePixels(world.frame, passing), "night train is deterministic");
    // The near pine stands in front of the line while the train is behind it.
    world.render(13.9, 100);
    int pine = 0;
    for (int y = 222; y < 270; y += 6) pine += at(462, y) == base(462, y);
    require(pine >= 6, "near pine hides the passing train");

    // Tide: two star rafts sail the arms. At these times both are clear of
    // the core, so their hulls are drawn at full strength.
    require(world.reset(Scene::Tide), "tide resets for the star rafts");
    const double laneTimes[][4]{{0., 17.5, 63.25, 90.}, {0., 17.5, 100., 150.5}};
    for (int lane = 0; lane < 2; ++lane) {
        Spot before = tideRaft(-1., lane);
        for (double time : laneTimes[lane]) {
            world.render(time, 100);
            const Spot raft = tideRaft(time, lane);
            require(raft.x >= 20 && raft.x < 460 && raft.y >= 20 && raft.y < 280, "star raft stays over the galaxy");
            require(at(raft.x, raft.y + 1) == 0x6a578f && at(raft.x, raft.y + 2) == 0x4a3b6b && at(raft.x, raft.y - 6) == 0xd8cdee,
                    "star raft hull, keel and mast are drawn");
            require(raft.x != before.x || raft.y != before.y, "star raft sails on");
            before = raft;
        }
    }

    // Moonvale: river lanterns drift, a koi breaks the surface, the moon breathes.
    require(world.reset(Scene::Moonvale), "moonvale resets for its lake life");
    world.render(0., 100);
    require(at(352, 217) != base(352, 217) && at(255, 222) != base(255, 222) && at(158, 227) != base(158, 227),
            "river lanterns float on the lake");
    world.render(10., 100);
    require(at(341, 217) != base(341, 217) && at(352, 217) == base(352, 217), "river lanterns drift downstream");
    world.render(.575, 100);
    require(at(201, 222) == 0xfff4e6 && at(203, 222) == 0xffb070 && at(206, 222) == 0xd8603a, "koi leaps out of the lake");
    world.render(3., 100);
    require(at(201, 222) == base(201, 222), "lake closes over the koi");
    world.render(2.75, 100);
    int ring = 0;
    for (int k = 0; k < 96; ++k) {
        const double angle = k * 6.283185307179586 / 96.;
        const int x = 123 + int(std::cos(angle) * 46), y = 48 + int(std::sin(angle) * 46);
        ring += at(x, y) != base(x, y);
    }
    require(ring >= 60, "moon halo breathes outward");
}

void testActivity() {
    auto near = [](float a, float b) { return std::abs(a - b) < .001f; };
    const auto center = Activity::map(959.5f, 539.5f, 1920, 1080, SW, SH, false);
    require(near(center.x, 399.5f) && near(center.y, 249.5f), "smooth desktop center maps to logical center");
    const auto corner = Activity::map(0.f, 0.f, 1920, 1080, SW, SH, false);
    require(near(corner.x, 0.f) && near(corner.y, 60.5f / 2.4f - .5f), "smooth cover crops vertically without shifting pointer coordinates");
    const auto wide = Activity::map(0.f, 0.f, 1000, 1000, SW, SH, false);
    require(near(wide.x, 149.75f) && near(wide.y, 0.f), "tall desktop cover crops horizontally");
    const auto pixel = Activity::map(682.f, 383.f, 1365, 767, W, H, true);
    require(near(pixel.x, 690.5f / 2.875f - .5f) &&
        near(pixel.y, 431.5f / 2.875f - .5f), "pixel input matches eighth-step scale and floored centering");
    const auto clamped = Activity::map(-10000.f, 10000.f, 1920, 1080, SW, SH, false);
    require(clamped.x == 0.f && clamped.y == float(SH - 1), "mapped pointer clamps both canvas edges");
    // Global pointer coordinates are translated to monitor-local coordinates
    // before mapping, including monitors left and above the primary display.
    constexpr int monitorLeft = -1920, monitorTop = -1080;
    const auto translated = Activity::map(float(-960 - monitorLeft), float(-540 - monitorTop),
        1920, 1080, SW, SH, false);
    const auto local = Activity::map(960.f, 540.f, 1920, 1080, SW, SH, false);
    require(near(translated.x, local.x) && near(translated.y, local.y), "negative monitor origin translation preserves mapping");

    Activity activity;
    auto result = activity.sample(10, 20, 100u, false, 0.);
    require(!result.move && !result.pulse, "first anonymous sample only arms activity");
    result = activity.sample(10, 20, 100u, false, .5);
    require(!result.move && !result.pulse, "unchanged sample stays quiet");
    result = activity.sample(11, 20, 101u, false, 1.);
    require(result.move && !result.pulse, "pointer translation produces motion without anonymous pulse");
    result = activity.sample(11, 20, 102u, false, 1.1);
    require(!result.move && result.pulse, "stationary timestamp change emits anonymous pulse");
    result = activity.sample(11, 20, 103u, false, 1.2);
    require(!result.move && !result.pulse, "rapid anonymous activity is debounced");
    result = activity.sample(11, 20, 103u, false, 1.5);
    require(!result.pulse, "debounced timestamp is consumed rather than replayed later");
    result = activity.sample(11, 21, 104u, true, 1.6);
    require(result.move && result.pulse, "explicit key can pulse while pointer moves");
    result = activity.sample(11, 21, 104u, true, 1.7);
    require(!result.pulse, "explicit key also respects debounce");
    result = activity.sample(11, 21, 104u, true, 1.9);
    require(result.pulse, "explicit key does not require input timestamp change");
    Activity wrap;
    wrap.sample(0, 0, 0xfffffffeu, false, 5.);
    result = wrap.sample(0, 0, 1u, false, 5.3);
    require(!result.move && result.pulse, "anonymous timestamp wraparound remains an input event");
    result = wrap.sample(0, 0, 1u, false, 5.6);
    require(!result.pulse, "wrapped timestamp does not emit a duplicate event");
    Activity explicitFirst;
    require(explicitFirst.sample(0, 0, 0u, true, 0.).pulse, "first explicit key is accepted without anonymous warmup");
}

void testReaction() {
    World world;
    for (int id = 0; id < sceneCount; ++id) {
        require(world.reset(static_cast<Scene>(id)), "reaction scene reset succeeds");
        world.render(13.25, 100);
        const auto clean = copyPixels(world.frame, world.count());
        const auto background = copyPixels(world.background, world.count());
        Reaction reaction;
        reaction.draw(world, 20.);
        require(samePixels(world.frame, clean), "no input leaves every scene unchanged");
        const float x = float(world.width()) * (world.scene==Scene::Sect ? .92f : .5f);
        const float y = float(world.height()) * (world.scene==Scene::Sect ? .86f : .5f);
        reaction.move(x - 8.f, y, 20.);
        reaction.move(x + 8.f, y + 4.f, 20.08);
        reaction.draw(world, 20.1);
        require(!samePixels(world.frame, clean), "motion trail visibly affects every scene");
        const auto trail = copyPixels(world.frame, world.count());
        world.render(13.25, 100);
        reaction.draw(world, 20.4);
        require(!samePixels(world.frame, trail) && !samePixels(world.frame, clean), "motion trail evolves after pointer stops");
        world.render(13.25, 100);
        reaction.draw(world, 22.);
        require(samePixels(world.frame, clean), "stopped motion trail fades completely");
        reaction.clear();
        world.render(13.25, 100);
        reaction.pulse(x, y, 20.);
        reaction.draw(world, 20.1);
        require(!samePixels(world.frame, clean), "key pulse visibly affects every scene");
        const auto first = copyPixels(world.frame, world.count());
        world.render(13.25, 100);
        reaction.draw(world, 20.4);
        require(!samePixels(world.frame, first) && !samePixels(world.frame, clean), "pulse evolves while scene time is held constant");
        require(samePixels(world.background, background), "reaction preserves cached scene background");
        world.render(13.25, 100);
        reaction.draw(world, 22.);
        require(samePixels(world.frame, clean), "stopped input fades completely to clean scene");
        world.render(13.25, 100);
        reaction.draw(world, 25.);
        require(samePixels(world.frame, clean), "expired reaction stays absent");
        reaction.move(x, y, 30.);
        reaction.pulse(x, y, 30.);
        reaction.clear();
        world.render(13.25, 100);
        reaction.draw(world, 30.1);
        require(samePixels(world.frame, clean), "clear removes live trails and pulses without residual pixels");

        constexpr size_t guard = 64;
        constexpr Color marker = 0xdeadbeefu;
        std::vector<Color> guarded(world.count() + guard * 2, marker);
        Color* const original = world.frame;
        world.frame = guarded.data() + guard;
        std::copy(clean.begin(), clean.end(), world.frame);
        const float right = float(world.width() - 1), bottom = float(world.height() - 1);
        const LocalPoint corners[]{{0.f,0.f}, {right,0.f}, {0.f,bottom}, {right,bottom}};
        for (const auto point : corners) {
            reaction.move(point.x, point.y, 40.);
            reaction.pulse(point.x, point.y, 40.);
        }
        reaction.draw(world, 40.1);
        require(!samePixels(world.frame, clean), "edge input remains visible after clipping");
        require(std::all_of(guarded.begin(), guarded.begin() + guard,
            [marker](Color value) { return value == marker; }), "reaction prefix guard");
        require(std::all_of(guarded.end() - guard, guarded.end(),
            [marker](Color value) { return value == marker; }), "reaction suffix guard");
        require(std::all_of(world.frame, world.frame + world.count(),
            [](Color value) { return value <= 0xffffffu; }), "reaction preserves valid BGRX colors at all edges");
        world.frame = original;
        reaction.clear();
        const float nan = (std::numeric_limits<float>::quiet_NaN)();
        reaction.move(nan, y, 50.);
        reaction.pulse(x, nan, 50.);
        reaction.pulse(x, y, (std::numeric_limits<double>::infinity)());
        reaction.move(-9999.f, y, 50.);
        reaction.pulse(9999.f, y, 50.);
        world.render(13.25, 100);
        reaction.draw(world, 50.1);
        require(samePixels(world.frame, clean), "nonfinite input produces no residual reaction");
    }
}
}

int main() {
    testCanvas();
    testCoverage();
    testPolicy();
    testScenes();
    testTravellers();
    testActivity();
    testReaction();
    std::cout << "PASS: " << checks << " core checks\n";
    return EXIT_SUCCESS;
}
