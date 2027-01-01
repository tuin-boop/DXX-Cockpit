#pragma once
#include "objnum.h"
#include <algorithm>
namespace cockpit_feed {
enum class Display { radar, enemy, primary, secondary, rear, media, missile };
inline Display left=Display::radar,right=Display::secondary;
inline bool photo_available=false,auto_missile=false;
inline void cycle(Display &mode,bool multiplayer){
    do {
        mode=mode==Display::missile?Display::radar:static_cast<Display>(static_cast<unsigned>(mode)+1);
    } while((mode==Display::media && !photo_available) ||
            (multiplayer && (mode==Display::enemy || mode==Display::radar)));
}
inline bool u_down=false, y_down=false;
struct enemy_contact {
    objnum_t number{};
    object_signature_t signature{};
    unsigned type{};
    bool acquired=false, destroyed=false;
    int64_t clear_at=0;
    unsigned variant=0;
};
inline enemy_contact enemy{};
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
