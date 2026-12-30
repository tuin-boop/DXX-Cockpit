#include "mpv/render.h"
#include "music_volume.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include <atomic>
#include <vector>

void songs_pause();
void songs_resume();

namespace pyro {
namespace {
#define MEDIA_API(X) X(create) X(initialize) X(set_option_string) X(command_async) X(wait_event) \
 X(get_property) X(set_property) X(terminate_destroy) X(render_context_create) X(render_context_free) \
 X(render_context_set_update_callback) X(render_context_update) X(render_context_render)
struct decoder {
    void *library{};
#define MEMBER(name) decltype(&mpv_##name) name{};
    MEDIA_API(MEMBER)
#undef MEMBER
    bool load(){
        if(library)return true;
        auto *dir=SDL_GetBasePath();
        if(!dir)return false;
        library=SDL_LoadObject((std::string(dir)+"libmpv-2.dll").c_str());
        SDL_free(dir);
        if(!library)return false;
#define RESOLVE(name) name=std::bit_cast<decltype(name)>(SDL_LoadFunction(library,"mpv_" #name)); \
        if(!name){SDL_UnloadObject(library);library=nullptr;return false;}
        MEDIA_API(RESOLVE)
#undef RESOLVE
        return true;
    }
} api;
#undef MEDIA_API

struct player {
    mpv_handle *handle{};
    mpv_render_context *render{};
    std::string path;
    std::wstring title;
    bool audioOnly{},sound{},playing{};
    int volume=-1;
    double duration{};
    Uint64 lastPaint{},scrollStart{};
    std::atomic<bool> dirty{true};
    alignas(64) unsigned char pixels[media_w*media_h*4]{};
    ~player(){
        if(render)api.render_context_free(render);
        if(handle)api.terminate_destroy(handle);
    }
    static void update(void *p){static_cast<player *>(p)->dirty.store(true);}
    bool open(const std::string &file){
        if(!api.load() || !(handle=api.create()))return false;
        path=file;
        audioOnly=!SDL_strcasecmp(path.c_str()+path.size()-4,".mp3");
        const auto base=path.substr(path.find_last_of("/\\")+1);
        title.resize(MultiByteToWideChar(CP_UTF8,0,base.data(),base.size(),nullptr,0));
        MultiByteToWideChar(CP_UTF8,0,base.data(),base.size(),title.data(),title.size());
        auto option=[&](const char *name,const char *value){return api.set_option_string(handle,name,value);};
        option("config","no");option("load-scripts","no");option("ytdl","no");
        option("audio-file-auto","no");option("sub-auto","no");option("cover-art-auto","no");
        option("osd-level","0");option("terminal","no");option("loop-file","inf");
        option("pause","yes");option("vo","libmpv");option("hwdec","no");
        option("vd-lavc-threads","3");option("video-sync","audio");
        option("demuxer-lavf-o","protocol_whitelist=file");
        option("demuxer","lavf");
        option("demuxer-lavf-format",audioOnly?"mp3":!SDL_strcasecmp(path.c_str()+path.size()-4,".mp4")?"mov":"matroska");
        option("sid","no");
        if(audioOnly)option("vid","no");
        if(api.initialize(handle)<0)return false;
        if(!audioOnly){
            char backend[]="sw";
            mpv_render_param params[]={{MPV_RENDER_PARAM_API_TYPE,backend},{}};
            if(api.render_context_create(&render,handle,params)<0)return false;
            api.render_context_set_update_callback(render,update,this);
        }
        const char *args[]={"loadfile",path.c_str(),"replace",nullptr};
        if(api.command_async(handle,0,args)<0)return false;
        const auto start=SDL_GetTicks64();
        while(SDL_GetTicks64()-start<3000){
            auto *e=api.wait_event(handle,.03);
            if(e->event_id==MPV_EVENT_END_FILE || e->event_id==MPV_EVENT_SHUTDOWN || e->error<0)return false;
            if(e->event_id!=MPV_EVENT_FILE_LOADED)continue;
            int64_t aid=0,vid=0;
            sound=api.get_property(handle,"aid",MPV_FORMAT_INT64,&aid)>=0 && aid>0;
            if(audioOnly?!sound:(api.get_property(handle,"vid",MPV_FORMAT_INT64,&vid)<0 || vid<=0))return false;
            api.get_property(handle,"duration",MPV_FORMAT_DOUBLE,&duration);
            // Cover the monitor for landscape movies, fit portrait and square movies.
            if(render){
                int64_t w=0,h=0;
                api.get_property(handle,"dwidth",MPV_FORMAT_INT64,&w);
                api.get_property(handle,"dheight",MPV_FORMAT_INT64,&h);
                double crop=w>h || !w ? 1. : 0.;
                api.set_property(handle,"panscan",MPV_FORMAT_DOUBLE,&crop);
            }
            return true;
        }
        return false;
    }
    void track(){
        double pos=0;
        api.get_property(handle,"time-pos",MPV_FORMAT_DOUBLE,&pos);
        if(!std::isfinite(pos) || pos<0)pos=0;
        BITMAPINFO info{};
        info.bmiHeader={sizeof(BITMAPINFOHEADER),media_w,-media_h,1,32,BI_RGB};
        HDC dc=CreateCompatibleDC(nullptr);
        void *bits=nullptr;
        auto bmp=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);
        if(!bmp){DeleteDC(dc);return;}
        auto old=SelectObject(dc,bmp);
        SetBkMode(dc,TRANSPARENT);
        auto box=[&](int x,int y,int w,int h,COLORREF c){
            RECT r{x,y,x+w,y+h};auto brush=CreateSolidBrush(c);
            FillRect(dc,&r,brush);DeleteObject(brush);
        };
        auto text=[&](const std::wstring &s,int x,int y,int height,COLORREF c,bool scroll=false){
            auto font=CreateFontW(-height,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,L"Segoe UI");
            auto prev=SelectObject(dc,font);
            SetTextColor(dc,c);
            SIZE extent{};GetTextExtentPoint32W(dc,s.data(),s.size(),&extent);
            RECT region{24,0,media_w-24,media_h};
            int excess=extent.cx-(media_w-48);
            if(scroll && excess>0){
                if(!scrollStart)scrollStart=SDL_GetTicks64();
                double t=std::fmod((SDL_GetTicks64()-scrollStart)*.046,excess+150.);
                x-=std::clamp(int(t)-65,0,excess);
            }
            ExtTextOutW(dc,x,y,ETO_CLIPPED,&region,s.data(),s.size(),nullptr);
            SelectObject(dc,prev);DeleteObject(font);
        };
        const auto mint=RGB(107,255,170),cyan=RGB(94,235,237),dim=RGB(22,76,80);
        box(0,0,media_w,media_h,RGB(3,18,22));
        text(L"NOW PLAYING",25,21,34,mint);text(L"MP3",399,21,34,cyan);
        box(24,73,464,3,dim);
        text(title,24,124,44,RGB(221,255,243),true);
        box(24,229,464,9,dim);
        if(duration>0)box(24,229,int(464*std::clamp(pos/duration,0.,1.)),9,mint);
        auto clock=[](double t){
            wchar_t s[32];int n=t>0 && t<1.e8?int(t):0;
            swprintf(s,32,L"%02d:%02d",n/60,n%60);return std::wstring(s);
        };
        text(clock(pos),24,260,35,cyan);text(clock(duration),365,260,35,cyan);
        GdiFlush();std::memcpy(pixels,bits,sizeof(pixels));
        SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);
    }
};
std::unique_ptr<player> current;
}
bool playable(const std::string &path){
    if(path.size()<7 || path[1]!=':' || (path[2]!='\\' && path[2]!='/'))return false;
    auto *ext=SDL_strrchr(path.c_str(),'.');
    return ext && (!SDL_strcasecmp(ext,".mp4") || !SDL_strcasecmp(ext,".webm") || !SDL_strcasecmp(ext,".mp3"));
}
bool open_media(const std::string &path){
    if(!playable(path))return false;
    if(current && current->path==path)return true;
    auto next=std::make_unique<player>();
    if(!next->open(path))return false;
    close_media();
    current=std::move(next);
    return true;
}
void play_media(bool active,int volume){
    if(!current)return;
    active=active && !media_suspended;
    auto &p=*current;
    if(active && p.volume!=volume){
        p.volume=volume;
        double level=std::clamp(volume*80./music_gain::full,0.,80.);
        api.set_property(p.handle,"volume",MPV_FORMAT_DOUBLE,&level);
    }
    if(active==p.playing)return;
    p.playing=active;
    int pause=!active;
    api.set_property(p.handle,"pause",MPV_FORMAT_FLAG,&pause);
    if(p.sound){if(active)songs_pause();else songs_resume();}
}
void close_media(){play_media(false,0);current.reset();}
const void *media_frame(bool force){
    if(!current)return nullptr;
    auto &p=*current;
    if(p.audioOnly){
        auto now=SDL_GetTicks64();
        if(!force && now-p.lastPaint<65)return nullptr;
        p.lastPaint=now;p.track();
    }else{
        if(!p.dirty.exchange(false) && !force)return nullptr;
        const auto changes=api.render_context_update(p.render);
        if(!(changes&MPV_RENDER_UPDATE_FRAME) && !force)return nullptr;
        int size[]={media_w,media_h},wait=0;
        char format[]="bgr0";size_t stride=media_w*4;
        mpv_render_param params[]={{MPV_RENDER_PARAM_SW_SIZE,size},{MPV_RENDER_PARAM_SW_FORMAT,format},
            {MPV_RENDER_PARAM_SW_STRIDE,&stride},{MPV_RENDER_PARAM_SW_POINTER,p.pixels},
            {MPV_RENDER_PARAM_BLOCK_FOR_TARGET_TIME,&wait},{}};
        if(api.render_context_render(p.render,params)<0)return nullptr;
    }
    return p.pixels;
}
}
