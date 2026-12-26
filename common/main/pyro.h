#pragma once
#include <algorithm>
#include <cmath>
namespace pyro {
inline bool tab_down{},orbit{},external_view{};
inline int orbit_yaw{},orbit_pitch{};
inline void orbit_move(int dx,int dy)
{
    orbit_yaw=(orbit_yaw+std::clamp(dx,-2000,2000)*34)&65535;
    orbit_pitch=std::clamp(orbit_pitch+std::clamp(dy,-2000,2000)*34,-15700,15700);
}
inline int yaw{}, pitch{},gun_yaw{},gun_pitch{};
inline bool gun_view{};
inline float rotor{},spin{},flash{};
bool gunner();
inline void aim_gun(int dx,int dy){
    gun_yaw=(gun_yaw+std::clamp(dx,-2000,2000)*25)&65535;
    // The upper stop keeps the barrels clear of the belly.
    gun_pitch=std::clamp(gun_pitch+std::clamp(dy,-2000,2000)*25,-1820,15600);
}
inline bool held{}, drawing{};
inline void reset() { yaw = pitch = gun_yaw = gun_pitch = 0; held = false; }
inline void move(int dx, int dy)
{
    yaw = std::clamp(yaw + std::clamp(dx,-2000,2000)*25, -30000, 30000);
    pitch = std::clamp(pitch + std::clamp(dy,-2000,2000)*25, -15000, 15000);
}
constexpr int default_zoom=80000;
inline int zoom=default_zoom;
inline float zoom_steps{};
inline float smooth_zoom=default_zoom;
inline void reset_zoom(){
    zoom_steps=0;
    smooth_zoom=zoom=default_zoom;
}
inline void update_zoom(float dt,bool cockpit){
    // Projection uses the inverse of magnification. Six clicks double it.
    const float target=default_zoom*std::exp2(-zoom_steps/6.f);
    smooth_zoom+=(target-smooth_zoom)*(1.f-std::exp(-18.f*std::clamp(dt,0.f,.1f)));
    if(std::abs(smooth_zoom-target)<1.f)smooth_zoom=target;
    zoom=cockpit?int(smooth_zoom+.5f):default_zoom;
}
}
