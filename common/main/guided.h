#pragma once
#include "object.h"
#include <algorithm>
#include <vector>
namespace dsx::wire {
inline constexpr int capacity=10, guided_pack=0x474d, homing_pack=0x484d;
inline constexpr fix speed=i2f(42);
inline fix64 preview_until{};
inline int ammo{},dx{},dy{};
inline bool selected{},linked{},wait_release{};
inline object *rocket{};
inline object_signature_t signature{};
inline bool matches(const object &o){return &o==rocket && o.signature==signature && o.type==object_type::OBJ_WEAPON;}
inline void release(){linked=false;dx=dy=0;}
inline void clear_camera(){release();rocket=nullptr;wait_release=false;}
inline void reset(){clear_camera();ammo=0;selected=false;preview_until=0;}
inline void launch(object &o){rocket=&o;signature=o.signature;linked=wait_release=true;dx=dy=0;}
inline bool active(){
    if(!linked)return false;
    if(!rocket || !matches(*rocket) || rocket->lifeleft<=0 || (rocket->flags&(OF_SHOULD_BE_DEAD|OF_EXPLODING))){
        release();
        return false;
    }
    return true;
}
inline std::vector<const object *> visible;
}
