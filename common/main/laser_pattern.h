#pragma once
namespace dsx::laser_pattern {
enum class style { volley, pairs, single };
inline style mode=style::volley;
inline unsigned phase{};
inline void reset(){mode=style::volley;phase=0;}
inline const char *cycle(bool quad)
{
    phase=0;
    if(mode==style::volley && quad){
        mode=style::pairs;
        return "Laser: top / bottom pairs (2x)";
    }
    if(mode!=style::single){
        mode=style::single;
        return quad?"Laser: single barrels (4x)":"Laser: left / right (2x)";
    }
    mode=style::volley;
    return quad?"Laser: quad volley":"Laser: twin volley";
}
inline int steps(bool quad)
{
    return mode==style::single?(quad?4:2):mode==style::pairs && quad?2:1;
}
}
