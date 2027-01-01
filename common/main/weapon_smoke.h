#pragma once
#include <cstdint>
namespace remaster {
struct OmegaArc {
    std::int64_t fired = -65536;
    float start[3]{}, end[3]{}, intensity{}, phase{};
};
inline OmegaArc omega;
}
extern "C" void desktop_weapon_smoke(const float *, const float *, int, float, bool);
extern "C" void desktop_rocket_flame(const float *, const float *, float);
extern "C" void desktop_ship_flame(const float *, const float *, float);
extern "C" void desktop_blast(const float *, int, float, bool plasma=false, bool fusion=false);
namespace remaster {
struct FusionBolt {
    float center[3],axis[3],charge;
};
inline FusionBolt bolts[32];
inline unsigned bolt_count=0;
inline float fusion_charge(float multiplier){
    return multiplier<=1.f?0.f:multiplier>=3.f?1.f:(multiplier-1.f)*.5f;
}
struct Detonation {
    float center[3]{};
    float age=10.f, scale=1.f;
    bool plasma=false, fusion=false;
};
inline Detonation blasts[16];
inline constexpr float burn_time=1.85f;
}

namespace remaster {
struct LaserHit {
    const void *object{};
    unsigned signature{};
    float color[4]{}; // RGB and saturation flag
};
// Signatures count reuse within a slot, so simultaneous hits can share one.
inline LaserHit laser_hits[512];
inline const float *laser_tint=nullptr;
}
