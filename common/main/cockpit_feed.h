#pragma once
#include "objnum.h"
#include <algorithm>
namespace cockpit_feed {
enum class RightDisplay { weapons, rear, photo };
inline RightDisplay right=RightDisplay::weapons;
inline bool photo_available=false;
inline bool radar=true, u_down=false, y_down=false;
inline objnum_t missile{};
inline object_signature_t signature{};
inline bool tracking=false;
inline float impact=0,shot=0,damage=0,blast=0;
inline float discharge=0,illumination=0,lock_lamp=0;
inline void fire(float force){shot=std::max(shot,force);}
inline void hit(float strength){
    impact=std::min(1.25f,impact+strength);
}
}
