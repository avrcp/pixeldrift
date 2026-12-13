#pragma once
#include "smooth.h"
#include "art.h"
#include <cstring>
#include <memory>
#include <new>

namespace drift {
// Existing numeric IDs are part of the INI and controller protocol.
enum class Scene { Harbor, Station, Tide, Aurora, Silk, Eclipse, Koi, Sect, Moonvale, WheatNight, MatrixRain, MatrixAlley, MatrixGrid, NightLaunch, Signals, SignalsSilk, Count };
constexpr int sceneCount=int(Scene::Count);
inline bool validScene(int id) { return unsigned(id)<unsigned(sceneCount); }
struct SceneDef {
    const wchar_t* id;
    const wchar_t* name;
    bool smooth;
    int width,height;
    bool (*base)(Color*);
    void (*animate)(Color*, double, int);
};
const SceneDef& sceneDef(Scene id);
void moonvaleBase(Canvas c);
void moonvaleFrame(Canvas c,double seconds,int density);
void wheatBase(Canvas); void wheatFrame(Canvas,double,int);
void matrixRainBase(Canvas); void matrixRainFrame(Canvas,double,int);
void matrixAlleyBase(Canvas); void matrixAlleyFrame(Canvas,double,int);
void matrixGridBase(Canvas); void matrixGridFrame(Canvas,double,int);
void nightLaunchBase(Canvas); void nightLaunchFrame(Canvas,double,int);
bool signalSilkBase(Color*); void signalSilkFrame(Color*,double,int);
void signalsBase(Smooth); void signalsFrame(Smooth,double,int);
void sectFrame(Color* frame,double seconds,int density);

// Where a named traveller stands at a given scene time. Painters and tests
// share these so a check can look at the same pixels the viewer sees.
struct Spot { int x,y; };
Spot harborBoat(double seconds);          // lantern boat on the dusk water
Spot tideRaft(double seconds,int lane);    // star rafts on the two galaxy arms
int stationTrain(double seconds);         // nose x of the night train, or -1000

struct World {
    // Reuse one allocation for the active style. There is no cache of all scenes.
    std::unique_ptr<Color[]> storage;
    Color* background=nullptr;
    Color* frame=nullptr;
    Scene scene = Scene::Harbor;
    bool smooth() const { return sceneDef(scene).smooth; }
    int width() const { return sceneDef(scene).width; }
    int height() const { return sceneDef(scene).height; }
    size_t count() const { return size_t(width())*height(); }
    bool reset(Scene id) {
        if(!validScene(int(id))) return false;
        auto& def=sceneDef(id);
        // A failed resource load must leave the previous scene usable.
        if(!storage || def.width!=width() || def.height!=height()) {
            const size_t n=size_t(def.width)*def.height;
            std::unique_ptr<Color[]> next(new(std::nothrow) Color[2*n]);
            if(!next || !def.base(next.get())) return false;
            storage.swap(next);
            background=storage.get();
            frame=background+n;
        } else if(id!=scene && !def.base(background)) return false;
        scene=id;
        return true;
    }
    void render(double seconds, int density) {
        std::memcpy(frame, background, count()*sizeof(Color));
        sceneDef(scene).animate(frame, seconds, density);
    }
};
} // namespace drift
