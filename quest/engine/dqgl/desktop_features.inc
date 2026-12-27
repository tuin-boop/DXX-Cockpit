#include "remaster.h"
#include "dqaudio.h"
namespace {
float head_rows[9]={1,0,0,0,1,0,0,0,1};
float shield,opacity=1,field_time,field_age,field_end;
float ship_matrix[9]={1,0,0,0,1,0,0,0,1};
float amb[18];
}
void desktop_listener(const float *axes){std::copy_n(axes,9,head_rows);}
extern "C" {
int dqvr_head_world(float *rows,float *offset){
    std::copy_n(head_rows,9,rows);std::fill_n(offset,3,0.f);return 1;
}
void dqvr_set_edge_colours(const float *c){dqgl_set_edge_colours(c);}
void dqvr_set_clip_plane(int on,const float *p){dqgl_set_clip_plane(on,p);}
void dqvr_set_depth_always(int on){glDepthFunc(on?GL_ALWAYS:GL_LEQUAL);}
void dqvr_set_disc(float a,float b,float c,float d,float e){dqgl_set_disc(a,b,c,d,e);}
void dqvr_set_disc_glow(float a,float b,float c){dqgl_set_disc_glow(a,b,c);}
void dqvr_set_picture(int on){dqgl_set_picture(on);}
void dqvr_set_outside(int on){
    const float color[]={.05f,.055f,.07f};
    const auto xy=state().haze_scale;
    dqgl_set_haze(on,color,90,504,settings.haze_strength/.756f*.8f,xy[0],xy[1]);
}
}
namespace remaster {
static constexpr const char *names[]={"relief","shine","edges","corners","haze","bloom","particles","door_lights","screen_glare","canopy","cloak_transparency","shield","turn_lean","seat_motion","glare","reflections","wear","arcs","flashes","recoil","engine","shadows","shafts","dust","torch","spatial_audio","pixel_lighting","upscale","ship_tips"};
static int values[count]={5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,1,1,2,1};
static std::string path(){
    auto *p=SDL_GetBasePath();
    std::string file=p?p:"";SDL_free(p);return file+"remaster.ini";
}
void set(option key,int n){
    values[key]=std::clamp(n,0,key==upscale?2:key>=spatial?1:10);
    settings.bump=values[relief]*.2f; settings.shine=values[shine]*.2f;
    settings.edges=values[edges]*.2f;settings.corners=values[corners]*.2f;
    settings.haze_strength=values[haze]*.1512f;settings.glow=values[bloom]*.144f;
    settings.particles=values[particles]*.2f;settings.door_lights=values[doors]*.2f;
    settings.screen_glare=values[screen]*.2f;settings.glass_tint=values[glass]*.00798f;
    settings.cloak_cockpit=values[cloak]*.1f;settings.invulnerable_glow=values[field]*.2f;
    settings.spatial_sound=values[spatial];settings.pixel_lighting=values[pixel];
    settings.texture_upscale=1<<values[upscale];
}
int get(option key){
    static const bool init=[]{
        set(relief,5);
        if(auto *file=std::fopen(path().c_str(),"r")){
            char line[128],name[64];int val;
            while(std::fgets(line,sizeof(line),file))
                if(std::sscanf(line,"%63[^=]=%d",name,&val)==2)
                    for(int i=0;i<count;++i)if(std::strcmp(names[i],name)==0)set(static_cast<option>(i),val);
            std::fclose(file);
        }
        return true;
    }();
    (void)init;return values[key];
}
void save(){
    if(auto *file=std::fopen(path().c_str(),"w")){
        for(int i=0;i<count;++i)std::fprintf(file,"%s=%d\n",names[i],values[i]);
        std::fclose(file);
    }
}
void powers(bool cloaked,bool invulnerable,float left,double now){
    static double previous=-1,started=-1;
    static bool active=false;
    const float dt=previous<0||now<previous?.2f:std::min(.2f,float(now-previous));
    if(invulnerable && (!active || now<previous)) started=now;
    previous=now;active=invulnerable;
    opacity+=((cloaked?1-settings.cloak_cockpit:1)-opacity)*std::min(1.f,dt*6);
    field_time=std::fmod(now,3600.);
    field_age=std::max(0.f,float(now-started));
    field_end=std::clamp(std::max(1-field_age*3,1-left*2),0.f,1.f);
    shield=invulnerable?settings.invulnerable_glow*(left<4 && std::fmod(left,.4f)<.2f?.28f:1.f):0.f;
}
void cabin_basis(const float *rotation,const float *ambient){
    std::copy_n(rotation,9,ship_matrix);std::copy_n(ambient,18,amb);
}
}
