#pragma once
#include <cstdint>
#include <algorithm>

namespace robot_variant {
struct profile {
    const char *name;
    unsigned hull, panel;
    int weight, shields, speed, rate, score, bonus; // per thousand, then percentages
};
inline constexpr profile tiers[]={
    {"Stock",   0,        0,        600,100,100,100,100,  0},
    {"Crimson", 0xff2638, 0xffb019, 145,110,105,110,120, 25},
    {"Cobalt",  0x2873ff, 0x33edff,  95,130,106,112,150, 40},
    {"Jade",    0x17e193, 0xffb008,  65,140,110,116,175, 55},
    {"Amber",   0xffad0c, 0xff2810,  42,155,112,120,200, 75},
    {"Violet",  0xad47ff, 0x38ffed,  27,175,115,125,250,100},
    {"Ice",     0x25d9ff, 0xff3951,  15,195,118,130,300,140},
    {"Arctic",  0xecf5ff, 0x009dff,   8,220,122,135,375,200},
    {"Onyx",    0x393e50, 0xff1622,   3,260,125,145,500,300}
};
inline constexpr unsigned count=sizeof(tiers)/sizeof(tiers[0]);
inline constexpr unsigned choose(int n){
    for(unsigned i=0;i<count;++i)if((n-=tiers[i].weight)<0)return i;
    return 0;
}
static_assert([]{int total=0;for(auto &p:tiers)total+=p.weight;return total==1000;}());
inline constexpr auto &get(unsigned i){return tiers[i<count?i:0];}
inline constexpr int scale(int base,int percent){
    return int(std::clamp<int64_t>(int64_t(base)*percent/100,INT32_MIN,INT32_MAX));
}
inline constexpr int hp(int base,unsigned i){return scale(base,get(i).shields);}
inline constexpr int points(int base,unsigned i){return scale(base,get(i).score);}
inline constexpr int speed(int base,unsigned i){return scale(base,get(i).speed);}
inline constexpr int wait(int base,unsigned i){return int(int64_t(base)*100/get(i).rate);}
unsigned roll(bool boss);
// Active only while drawing a particular 3D model on the render thread.
inline unsigned paint=0;
inline bool outline=false;
template<typename Draw>
inline void render(unsigned tier,Draw draw){
    const auto previous=paint;
    paint=tier;
    if(tier>=5){
        outline=true;
        draw();
        outline=false;
    }
    draw();
    paint=previous;
}
}
