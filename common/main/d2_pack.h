#pragma once
#include <string>
#include <array>
#include <algorithm>
#include <cstdint>

namespace d2pack {
inline std::string folder="C:\\Descent2", status="Off";
inline bool enabled=false,ready=false;
void start();
unsigned replacement(unsigned original);
bool configure(std::string path,bool on);
std::string pick_folder();
inline constexpr unsigned roster[]={24,25,26,27,28,29,30,36,37,38,39,40,41,42,43,44,47,48,49,50,51,53,54,55,56,63};
inline constexpr bool imported(unsigned id){
    for(auto r:roster)if(id==r)return true;
    return false;
}
inline constexpr unsigned fallback(unsigned id){
    switch(id){
        case 40:case 42:case 44:case 49:case 56:return 1;
        case 54:return 18;
        case 55:return 5;
        case 48:return 2;
        case 50:case 63:return 14;
        case 30:case 51:case 53:return 16;
        case 43:case 47:return 0;
        case 27:case 36:case 37:return 19;
        default:return 3;
    }
}
inline constexpr const char *names[]={"Super Laser V","Super Laser VI","Gauss Cannon","Helix Cannon","Phoenix Cannon","Omega Cannon","Flash Missile","Guided Missile","Smart Mine","Mercury Missile","Earthshaker"};
inline constexpr const char *name(unsigned w){return w>=30 && w<=40 ? names[w-30]:"";}
struct inventory {
    unsigned primary=0,secondary=0,owned=0,phase=0;
    std::array<unsigned,5> ammo{};
    int64_t omega_time=0;
    int charge=65536;
    void grant(){
        owned=63;ammo={20,0,10,10,5};charge=65536;
    }
    void reset(){*this={};}
};
inline inventory gear;
inline bool alternate_launch=false;
inline constexpr unsigned powerups[]={32,32,28,29,30,31,38,40,42,43,45};
inline constexpr unsigned capacity[]={20,10,10,10,5};
inline constexpr int drop_tag=0x443200;
inline constexpr bool is_drop(int n){return n>=drop_tag+30 && n<=drop_tag+40;}
inline unsigned pickup_clip[11]{};
inline unsigned secondary_shot[64]{};
inline unsigned super_level(){return gear.owned&2?31:30;}
inline bool primary_available(unsigned id){return id>=30 && id<=35 && (gear.owned&(1u<<(id-30)));}
inline int64_t last_damage{};
inline int64_t preview_primary=0,preview_secondary=0;
inline bool is_primary(unsigned w){return w>=30 && w<=35;}
inline unsigned slot(unsigned w){return w<=31?0:w<=35?w-31:w-36;}
inline constexpr bool projectile(unsigned w){return (w>=30&&w<=48)||w==50||w==52||w==54||w==55||w==57;}
}
