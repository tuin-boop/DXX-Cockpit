// Desktop compatibility-profile renderer. Use the actual gauge framebuffer
// as one material, leaving the other textures in GPU memory between frames.
#include "physfsx.h"
#include <cmath>
#include <SDL_image.h>
#include "cockpit_photo.h"
void desktop_cabin(int,const float *);
float desktop_opacity();
float desktop_field();
namespace pyro {
struct model {
    GLuint texture[5]{};
    GLuint photo{};
    float photoAspect=1;
    bool photoDirty=false,media=false,firstFrame=false;
    static std::string preference(){return std::string(PHYSFS_getBaseDir())+"cockpit-photo.txt";}
    static SDL_Surface *decode_photo(const std::string &path)
    {
        auto *file=SDL_RWFromFile(path.c_str(),"rb");
        if(!file)return nullptr;
        unsigned char header[24]{};
        if(SDL_RWread(file,header,1,sizeof(header))!=sizeof(header) ||
            std::memcmp(header,"\x89PNG\r\n\x1a\n",8) ||
            std::memcmp(header+12,"IHDR",4)){
            SDL_RWclose(file);
            return nullptr;
        }
        auto dimension=[&](int i){
            return (unsigned(header[i])<<24)|(unsigned(header[i+1])<<16)|(unsigned(header[i+2])<<8)|header[i+3];
        };
        const auto w=dimension(16),h=dimension(20);
        if(!w || !h || w>8192 || h>8192 || w*h>33554432){
            SDL_RWclose(file);
            return nullptr;
        }
        SDL_RWseek(file,0,RW_SEEK_SET);
        auto *source=IMG_LoadTyped_RW(file,1,"PNG");
        if(!source)return nullptr;
        auto *rgba=SDL_ConvertSurfaceFormat(source,SDL_PIXELFORMAT_RGBA32,0);
        SDL_FreeSurface(source);
        return rgba;
    }
    void load_photo()
    {
        photoDirty=false;
        cockpit_feed::photo_available=false;
        if(photo && glIsTexture(photo))glDeleteTextures(1,&photo);
        photo=0;
        std::string path;
        std::ifstream config(preference());
        std::getline(config,path);
        media=open_media(path);
        if(!media)close_media();
        if(path=="off")return;
        if(media){
            cockpit_feed::photo_available=true;
            firstFrame=true;
            photoAspect=61.f/43.f;
            glGenTextures(1,&photo);
            glBindTexture(GL_TEXTURE_2D,photo);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,media_w,media_h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
            return;
        }
        auto *rgba=path.empty()?nullptr:decode_photo(path);
        if(!rgba)rgba=decode_photo(std::string(PHYSFS_getBaseDir())+"cockpit.png");
        if(!rgba)return;
        cockpit_feed::photo_available=true;
        photoAspect=float(rgba->w)/rgba->h;
        glGenTextures(1,&photo);
        glBindTexture(GL_TEXTURE_2D,photo);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,0x812F);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,0x812F);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,rgba->w,rgba->h,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba->pixels);
        SDL_FreeSurface(rgba);
    }
    // Draw into the same gauge texture as the missile and rear cameras.
    void draw_photo()
    {
        if(!photo)return;
        glPushAttrib(GL_ALL_ATTRIB_BITS);
        glDisable(GL_LIGHTING);glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);
        glDisable(GL_ALPHA_TEST);glDisable(GL_BLEND);glDisable(GL_TEXTURE_2D);
        glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();glOrtho(0,320,200,0,-1,1);
        glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
        auto panel=[](float w,float h,float u=0,float v=0){
            constexpr float cx=233.5f,cy=172.5f;
            glBegin(GL_QUADS);
            glTexCoord2f(u,v);glVertex2f(cx-w,cy-h);
            glTexCoord2f(1-u,v);glVertex2f(cx+w,cy-h);
            glTexCoord2f(1-u,1-v);glVertex2f(cx+w,cy+h);
            glTexCoord2f(u,1-v);glVertex2f(cx-w,cy+h);
            glEnd();
        };
        glColor3ub(2,7,9);panel(30.5f,21.5f);
        glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glEnable(GL_TEXTURE_2D);glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);
        glBindTexture(GL_TEXTURE_2D,photo);glColor4f(1,1,1,1);
        if(media){
            if(const auto *data=media_frame(firstFrame)){
                glTexSubImage2D(GL_TEXTURE_2D,0,0,0,media_w,media_h,0x80e1,GL_UNSIGNED_BYTE,data);
                firstFrame=false;
            }
        }
        if(photoAspect>1.f){
            // Landscape pictures cover the entire gauge. Crop symmetrically in UV space.
            constexpr float monitorAspect=61.f/43.f;
            const float u=.5f*std::max(0.f,1.f-monitorAspect/photoAspect);
            const float v=.5f*std::max(0.f,1.f-photoAspect/monitorAspect);
            panel(30.5f,21.5f,u,v);
        }else{
            panel(20.f*photoAspect,20.f);
        }
        glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);
        glPopAttrib();
    }
    std::vector<float> triangles[10];
    int width{}, height{};
    // Visual inertia only. Use simulation time so pausing freezes the seat.
    double last_time=-1;
    float lean=0,shake=0,phase=0;
    std::array<float,3> previous{},offset{},speed{};
    float gun=0,motor=0;
    bool tracking=false;
    void update_motion(float yaw_rate,double now,bool active,
                       const std::array<float,3> &velocity,const float *axes)
    {
        const double elapsed=now-last_time;
        last_time=now;
        const float kick=cockpit_feed::impact;
        cockpit_feed::impact=0;
        const float dt=static_cast<float>(std::clamp(elapsed,0.,.5));
        auto pulse=[dt](float &value,float &pending,float decay){
            value=std::max(pending,value*std::exp(-decay*dt));
            pending=0;
        };
        pulse(gun,cockpit_feed::shot,17);
        pulse(cockpit_feed::discharge,cockpit_feed::damage,6);
        pulse(cockpit_feed::illumination,cockpit_feed::blast,7);
        if(!active || !tracking || elapsed<0 || elapsed>.5){
            tracking=active;
            previous=velocity;
            lean=shake=phase=gun=motor=0;
            cockpit_feed::discharge=cockpit_feed::illumination=0;
            offset={};speed={};
            return;
        }
        shake=std::min(1.25f,shake*std::exp(-9.f*static_cast<float>(elapsed))+kick);
        if(kick>0)phase=0;
        else phase=std::fmod(phase+static_cast<float>(elapsed),10.f);
        if(elapsed==0)return;
        // Project world velocity changes onto the ship axes. A wall removes
        // normal velocity, so bumps follow the impact angle and sliding along
        // the wall doesn't keep shaking the seat. Turning alone adds no kick.
        float dv[3];
        for(int i=0;i<3;++i)dv[i]=velocity[i]-previous[i];
        previous=velocity;
        const float forward=dv[0]*axes[6]+dv[1]*axes[7]+dv[2]*axes[8];
        const float thrust=std::clamp((forward/std::max(.001f,dt)-12.f)/65.f,0.f,1.f);
        motor+=(thrust-motor)*(1.f-std::exp(-dt*(thrust>motor?14.f:7.f)));
        // Exact damped spring step on either side of the impulse.
        const float h=.5f*static_cast<float>(elapsed);
        const float decay=std::exp(-10.f*h),c=std::cos(12.f*h),s=std::sin(12.f*h)/12.f;
        for(int i=0;i<3;++i){
            const auto a=axes+3*i;
            const float impulse=dv[0]*a[0]+dv[1]*a[1]+dv[2]*a[2];
            auto &x=offset[i], &v=speed[i];
            auto advance=[&]{
                const float next=decay*(x*c+(v+10*x)*s);
                v=decay*(v*c-(10*v+244*x)*s);
                x=next;
            };
            advance();
            v=std::clamp(v+impulse*(i==2?.048f:.031f),-3.f,3.f);
            advance();
        }
        const float target=held?0.f:std::clamp(yaw_rate*3.2f,-1.f,1.f);
        const float rate=held?20.f:std::abs(target)>std::abs(lean)?11.f:7.f;
        lean+=(target-lean)*(1.f-std::exp(-rate*static_cast<float>(elapsed)));
        if(std::abs(lean)<.0001f)lean=0;
    }
    bool load()
    {
        if (glIsTexture(texture[1])){
            if(photoDirty)load_photo();
            return true;
        }
        photo=0;
        std::ifstream file(std::string(PHYSFS_getBaseDir())+"pyro.bin",std::ios::binary);
        unsigned magic{};
        auto number = [&](unsigned &n){file.read(reinterpret_cast<char *>(&n),4);};
        number(magic);
        if (!file || magic != 0x33525950) return false;
        glGenTextures(4,texture+1);
        for (int i=1;i<=4;++i)
        {
            glBindTexture(GL_TEXTURE_2D,texture[i]);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            if (i==1)
            {
                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,0x812F);
                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,0x812F);
                continue;
            }
            unsigned w{},h{};
            number(w); number(h);
            if (!file || !w || !h || w>4096 || h>4096) return false;
            std::vector<char> pixels(w*h*4);
            if (!file.read(pixels.data(),pixels.size())) return false;
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        }
        for (auto &v:triangles)
        {
            unsigned n{};
            number(n);
            if (!file || n>500000 || n%3) return false;
            v.resize(n*11);
            if (!file.read(reinterpret_cast<char *>(v.data()),v.size()*sizeof(float))) return false;
        }
        load_photo();
        width=height=0;
        return true;
    }
    void capture(int w,int h)
    {
        glPushAttrib(GL_TEXTURE_BIT);
        glBindTexture(GL_TEXTURE_2D,texture[1]);
        if (w!=width || h!=height)
            glCopyTexImage2D(GL_TEXTURE_2D,0,GL_RGB,0,0,w,h,0);
        else
            glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,0,0,w,h);
        width=w; height=h;
        glPopAttrib();
        glClear(GL_COLOR_BUFFER_BIT);
    }
    void draw(float sx,float sy,const std::array<float,3> &light,const unsigned *hull)
    {
        glPushAttrib(GL_ALL_ATTRIB_BITS);
        glPushClientAttrib(GL_CLIENT_VERTEX_ARRAY_BIT);
        glViewport(0,0,width,height);
        glDisable(GL_SCISSOR_TEST);
        glDisable(GL_CULL_FACE);
        glDisable(GL_BLEND);
        glDisable(GL_ALPHA_TEST);
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        glDepthFunc(GL_LEQUAL);
        glClear(GL_DEPTH_BUFFER_BIT);
        glMatrixMode(GL_PROJECTION);
        glPushMatrix(); glLoadIdentity();
        const double near_z=.012, k=near_z*zoom/65536.;
        glFrustum(-k/sx,k/sx,-k/sy,k/sy,near_z,25);
        glMatrixMode(GL_MODELVIEW);
        glPushMatrix(); glLoadIdentity();
        // Shift the seat relative to nearby panels and bank only the cockpit.
        // Leave the world projection, gunsight and firing direction unchanged.
        const float amount=lean*(remaster::get(remaster::lean)*.2f);
        // Short, bounded vibration, independent of flight physics and aim.
        const float jolt=shake*remaster::get(remaster::seat)*.2f;
        glRotatef(-3.6f*amount+1.65f*jolt*std::cos(82*phase),0,0,1);
        glTranslatef(.014f*jolt*std::sin(109*phase),.018f*jolt*std::cos(97*phase),.009f*jolt*std::cos(48*phase));
        glTranslatef(.035f*amount,0,0);
        const float t=std::fmod(last_time,60.);
        const float rumble=motor*remaster::get(remaster::engine)*.2f;
        const float kick=gun*remaster::get(remaster::recoil)*.2f;
        glTranslatef(.00085f*rumble*std::sin(119.38f*t),
            .00115f*rumble*std::sin(144.51f*t)-.003f*kick,-.012f*kick);
        glRotatef(.55f*kick,1,0,0);
        glRotatef(pitch*(360.f/65536),1,0,0);
        glRotatef(yaw*(360.f/65536),0,1,0);
        // Translate the cabin opposite the pilot's displacement, in ship
        // space even during free look. GL looks down negative Z.
        const float gain=remaster::get(remaster::seat)*.2f;
        const auto shift=[&](int i,float limit){
            // Suppress the ship's automatic idle bob without losing small impacts.
            const float x=offset[i];
            const float response=x*x/(x*x+.000016f);
            return limit*std::tanh(gain*x*response/limit);
        };
        glTranslatef(shift(0,.044f),shift(1,.035f),-shift(2,.060f));
        glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);
        glEnableClientState(GL_VERTEX_ARRAY);
        const bool fading=desktop_opacity()<.999f;
        if(fading){
            glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);
            for(int i:{0,1,2,3,4,7,8,9}){
                const auto &v=triangles[i];
                glVertexPointer(3,GL_FLOAT,44,v.data()+5);
                glDrawArrays(GL_TRIANGLES,0,v.size()/11);
            }
            glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
            glDepthFunc(GL_EQUAL);
        }
        glEnableClientState(GL_COLOR_ARRAY);
        glEnableClientState(GL_TEXTURE_COORD_ARRAY);
        glEnableClientState(GL_NORMAL_ARRAY);
        auto batch=[&](int i,int mat){
            const auto &v=triangles[i];
            desktop_cabin(mat,light.data());
            glTexCoordPointer(2,GL_FLOAT,44,v.data());
            glColorPointer(3,GL_FLOAT,44,v.data()+2);
            glVertexPointer(3,GL_FLOAT,44,v.data()+5);
            glNormalPointer(GL_FLOAT,44,v.data()+8);
            glDrawArrays(GL_TRIANGLES,0,v.size()/11);
        };
        for(int i:{0,1,2,3,4,7,8,9}){
            const GLuint tex=i<5?texture[i]:i==7?hull[0]:i==8?hull[4]:0;
            glBindTexture(GL_TEXTURE_2D,tex);
            batch(i,i<5?i:tex?i+1:10);
        }
        glDepthFunc(GL_LEQUAL);
        glDepthMask(GL_FALSE);
        glEnable(GL_BLEND);
        glBlendFunc(GL_ZERO,GL_SRC_COLOR);
        batch(6,6);
        glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
        // The pane shader samples the live instrument texture on unit zero.
        glBindTexture(GL_TEXTURE_2D,texture[1]);
        batch(6,7);
        batch(5,5);
        if(desktop_field()>0){
            glBlendFunc(GL_ONE_MINUS_DST_COLOR,GL_ONE);
            for(int i:{4,7,8,9,5,6}) batch(i,i==5||i==6?11:12);
        }
        desktop_cabin(-1,nullptr);
        glPopMatrix();
        glMatrixMode(GL_PROJECTION); glPopMatrix();
        glPopClientAttrib();
        glPopAttrib();
    }
};
static model cabin;
void invalidate_media(){cabin.photoDirty=true;}
bool set_photo(const std::string &path)
{
    if(playable(path)){
        if(!open_media(path))return false;
    }else if(!path.empty() && path!="off"){
        auto *test=model::decode_photo(path);
        if(!test)return false;
        SDL_FreeSurface(test);
    }
    std::ofstream out(model::preference());
    out<<path<<'\n';
    out.close();
    if(!out)return false;
    cabin.photoDirty=true;
    if(path!="off" && cockpit_feed::left!=cockpit_feed::Display::media)
        cockpit_feed::right=cockpit_feed::Display::media;
    return true;
}
}
