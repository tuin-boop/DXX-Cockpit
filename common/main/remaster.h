#pragma once
namespace remaster {
enum option {relief,shine,edges,corners,haze,bloom,particles,doors,screen,glass,cloak,field,lean,seat,glare,reflections,wear,arcs,flashes,recoil,engine,shadows,shafts,dust,torch,spatial,pixel,upscale,ship_tips,count};
int get(option);
void set(option,int);
void save();
void powers(bool,bool,float,double);
inline bool flashlight=false;
inline float ship_offset[3]{};
inline float ship_forward[3]={0,0,1};
bool flare_key();
void lamp(const float *,const float *,float,const float *);
void scatter(const float *,const float *,float,float,float);
void casters(const float *,int);
void cabin_basis(const float *,const float *);
}
