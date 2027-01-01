#if DXX_BUILD_DESCENT == 1 && !defined(DXX_DESCENTQUEST)
#include "d2_pack.h"
#include "interp.h"
#include "digi.h"
#include "palette.h"
#include <filesystem>
#include <fstream>
#include <vector>
#include <map>
#include <stdexcept>

namespace d2pack {
using namespace dcx;
using namespace dsx;
namespace fs=std::filesystem;
namespace {
using bytes=std::vector<uint8_t>;
struct reader {
    const bytes &data;
    size_t p;
    uint8_t u8(){return data.at(p++);}
    unsigned u16(){auto n=u8();return n+unsigned(u8())*256;}
    int i32(){const unsigned n=u16();return int(n|(u16()<<16));}
    vms_vector vec(){return {i32(),i32(),i32()};}
    template<class A> void values(A &a){for(auto &v:a)v=i32();}
};
// Only load original PC model bytecode from a known retail HAM. Never
// add a user-selected directory to the game's executable or asset paths.
bytes read_asset(const fs::path &root,const char *name,size_t maxlen){
    std::ifstream in(root/name,std::ios::binary|std::ios::ate);
    if(!in || in.tellg()<=0 || size_t(in.tellg())>maxlen)
        throw std::runtime_error(std::string("Missing or invalid ")+name);
    bytes data(size_t(in.tellg()));
    if(!in.seekg(0).read(reinterpret_cast<char *>(data.data()),data.size()))
        throw std::runtime_error(std::string("Cannot read ")+name);
    return data;
}
uint32_t checksum(const bytes &b){
    uint32_t v=~0u;
    for(auto x:b){v^=x;for(int j=0;j<8;++j)v=(v>>1)^((0u-(v&1))&0xedb88320u);}
    return ~v;
}
struct assets {
    bytes ham,pig,hog,snd;
    std::array<uint8_t,256> palette{};
    std::map<int,bitmap_index> bitmaps;
    std::map<int,sound_effect> sounds;
    std::array<size_t,166> offsets{};
    size_t base=0;
    explicit assets(const fs::path &path):
        ham(read_asset(path,"DESCENT2.HAM",2000000)),pig(read_asset(path,"GROUPA.PIG",6000000)),
        hog(read_asset(path,"DESCENT2.HOG",16000000)),snd(read_asset(path,"DESCENT2.S22",6000000)){
        if(checksum(ham)!=0x3029b379u)throw std::runtime_error("Use retail PC Descent II HAM v3");
        if(checksum(pig)!=0x6dcf8432u)throw std::runtime_error("Use the retail GROUPA.PIG");
        if(checksum(snd)!=0x97f8408bu)throw std::runtime_error("Use the retail DESCENT2.S22");
        for(size_t p=3;p+17<=hog.size();){
            const auto len=unsigned(reader{hog,p+13}.i32());
            if(len>hog.size()-p-17)break;
            if(len>=768 && !strncasecmp(reinterpret_cast<const char*>(hog.data()+p),"groupa.256",11)){base=p+17;break;}
            p+=17+len;
        }
        if(!base)throw std::runtime_error("Missing GROUPA palette in DESCENT2.HOG");
        size_t pos=98784+734*166;
        for(unsigned i=0;i<166;++i){
            offsets[i]=pos;
            pos+=reader{ham,98784u+734*i+4}.i32();
        }
    }
    bitmap_index bitmap(unsigned id){
        if(!id)return bitmap_index{};
        if(auto it=bitmaps.find(id);it!=bitmaps.end())return it->second;
        reader h{pig,12u+(id-1)*18+9};
        int w=h.u8(),height=h.u8(),extra=h.u8(),flags=h.u8();
        w+=(extra&15)*256;height+=(extra>>4)*256;
        h.u8();
        reader src{pig,12u+2589*18+unsigned(h.i32())};
        const bool rle=flags&8;
        if(rle)src.p+=4+height*((flags&32)?2:1);
        static std::map<unsigned,bytes> storage;
        auto &pixels=storage[id];pixels.resize(w*height);
        for(int y=0;y<height;++y){
            int x=0;
            while(x<w){
                unsigned v=src.u8(),n=1;
                if(rle&&(v&224)==224){n=v&31;v=src.u8();}
                if(n==0||n>unsigned(w-x))throw std::runtime_error("Bad D2 texture run");
                std::fill_n(pixels.data()+y*w+x,n,palette[v]);x+=n;
            }
            if(rle && src.u8()!=224)throw std::runtime_error("Bad D2 texture row");
        }
        grs_bitmap bm{};
        gr_init_bitmap(bm,bm_mode::linear,0,0,w,height,w,pixels.data());
        bm.set_flags(flags&7);
        const auto key="d2b"+std::to_string(id);
        const auto bi=piggy_register_bitmap(bm,key,0);
        if(bi==bitmap_index{})throw std::runtime_error("D2 bitmap capacity");
        return bitmaps[id]=bi;
    }
    sound_effect sound(unsigned id,sound_effect fallback_sound){
        if(id>=254)return fallback_sound;
        const int file=ham[20036+id];
        if(file>=183)return fallback_sound;
        if(auto it=sounds.find(file);it!=sounds.end())return it->second;
        for(int slot=249;slot>0;--slot){
            if(Sounds[slot]!=sound_effect::None||Num_sound_files>=249)continue;
            reader h{snd,12u+file*20+8};
            const unsigned length=h.i32();h.i32();
            const auto offset=12u+183*20+h.i32();
            if(offset+length>snd.size())return fallback_sound;
            auto sample=std::make_unique<uint8_t[]>(length/2);
            for(unsigned i=0;i<length/2;++i)sample[i]=(snd[offset+2*i]+snd[offset+2*i+1])/2;
            auto index=piggy_register_sound(digi_sound{.length{length/2},.freq{sound_sample_rate::_11k},
                .data{digi_sound::allocated_data{std::move(sample)}}},"d2s"+std::to_string(file));
            Sounds[slot]=static_cast<sound_effect>(index);
            AltSounds[slot]=static_cast<sound_effect>(slot);
            return sounds[file]=static_cast<sound_effect>(slot);
        }
        return fallback_sound;
    }
    polygon_model_index model(unsigned src){
        if(src<40 || src>=165)return polygon_model_index::None;
        const auto idx=static_cast<polygon_model_index>(85+src-40);
        auto &st=LevelSharedPolygonModelState;
        auto &m=st.Polygon_models[idx];
        if(m.model_data)return idx;
        reader h{ham,98784u+734*src};
        m.n_models=h.i32();m.model_data_size=h.i32();h.i32();
        h.values(m.submodel_ptrs);
        for(auto &v:m.submodel_offsets)v=h.vec();
        for(auto &v:m.submodel_norms)v=h.vec();
        for(auto &v:m.submodel_pnts)v=h.vec();
        h.values(m.submodel_rads);
        for(auto &v:m.submodel_parents)v=h.u8();
        for(auto &v:m.submodel_mins)v=h.vec();
        for(auto &v:m.submodel_maxs)v=h.vec();
        m.mins=h.vec();m.maxs=h.vec();m.rad=h.i32();
        m.n_textures=h.u8();const auto start=h.u16();m.first_texture=210+start;
        m.simpler_model=polygon_simpler_model_index::None;
        for(unsigned i=start;i<start+m.n_textures;++i){
            auto tex=reader{ham,1298438+1200+2*i}.u16();
            auto pic=reader{ham,1298438+2*tex}.u16();
            auto slot=static_cast<object_bitmap_index>(210+tex);
            ObjBitmapPtrs[210+i]=slot;
            ObjBitmaps[slot]=bitmap(pic);
        }
        m.model_data=std::make_unique<uint8_t[]>(m.model_data_size);
        std::memcpy(m.model_data.get(),ham.data()+offsets[src],m.model_data_size);
        g3_init_polygon_model({m.model_data.get(),m.model_data_size});
        Dying_modelnums[idx]=Dead_modelnums[idx]=polygon_model_index::None;
        st.N_polygon_models=std::max<unsigned>(st.N_polygon_models,unsigned(idx)+1);
        return idx;
    }
    vclip_index clip(unsigned id){
        if(id>=107)return vclip_index::None;
        const auto target=static_cast<vclip_index>(id+70);
        auto &v=Vclip[target];
        if(v.num_frames>0 && v.num_frames<=30)return target;
        reader h{ham,20548+82*id};
        v.play_time=h.i32();v.num_frames=h.i32();v.frame_time=h.i32();v.flags=h.i32();
        h.u16();v.sound_num=sound_effect::None;
        if(v.num_frames<1||v.num_frames>30){v.num_frames=0;return vclip_index::None;}
        for(unsigned j=0;j<v.num_frames;++j)v.frames[j]=bitmap(h.u16());
        v.light_value=reader{ham,20548+82*id+78}.i32();
        Num_vclips=std::max<unsigned>(Num_vclips,id+71);
        return target;
    }
    void weapons(){
        for(unsigned i=30;i<=57;++i){
            if(!projectile(i))continue;
            const size_t p=90258+125*i;
            auto &w=Weapon_info[static_cast<weapon_id_type>(i)];
            w=Weapon_info[ham[p]==2?weapon_id_type::CONCUSSION_ID:weapon_id_type::PLASMA_ID];
            w.render=static_cast<weapon_info::render_type>(ham[p]);
            w.persistent=static_cast<weapon_info::persistence_flag>(ham[p+1]);
            w.model_num=model(ham[p+2]);w.model_num_inner=model(ham[p+4]);
            w.flash_vclip=clip(ham[p+6]);w.robot_hit_vclip=clip(ham[p+7]);w.wall_hit_vclip=clip(ham[p+10]);
            w.flash_sound=sound(ham[p+8],w.flash_sound);
            w.robot_hit_sound=sound(ham[p+12],w.robot_hit_sound);
            w.wall_hit_sound=sound(ham[p+16],w.wall_hit_sound);
            w.fire_count=ham[p+11];w.ammo_usage=ham[p+14];
            w.weapon_vclip=w.render==weapon_info::render_type::vclip?clip(ham[p+15]):vclip_index::None;
            w.destroyable=ham[p+18];w.matter=static_cast<weapon_info::matter_flag>(ham[p+19]);
            w.bounce=static_cast<weapon_info::bounce_type>(ham[p+20]);w.homing_flag=ham[p+21];
            reader h{ham,p+27};
            w.energy_usage=h.i32();w.fire_wait=h.i32();h.i32();h.u16();
            w.blob_size=h.i32();w.flash_size=h.i32();w.impact_size=h.i32();
            h.values(w.strength);h.values(w.speed);
            w.mass=h.i32();w.drag=h.i32();w.thrust=h.i32();w.po_len_to_width_ratio=h.i32();
            w.light=h.i32();w.lifetime=h.i32();w.damage_radius=h.i32();
            if(i<=40){
                const unsigned low=h.u16(),high=h.u16();
                // Both Super Laser levels share one picture.
                w.picture=i==31?Weapon_info[weapon_id_type{30}].picture:bitmap(high?high:low);
            }
        }
        for(unsigned i=0;i<11;++i){
            unsigned index=reader{ham,98012+powerups[i]*16}.i32();
            pickup_clip[i]=unsigned(clip(index));
        }
        if(N_weapon_types<=29)Weapon_info[weapon_id_type{29}]=Weapon_info[weapon_id_type::PLAYER_SMART_HOMING_ID];
        Weapon_info[weapon_id_type{38}].damage_radius=i2f(30);
        N_weapon_types=58;
    }
    void robot(unsigned id){
        auto &ri=LevelSharedRobotInfoState.Robot_info[static_cast<robot_id>(id)];
        ri=LevelSharedRobotInfoState.Robot_info[static_cast<robot_id>(fallback(id))];
        reader h{ham,49410+480*id};
        ri.model_num=model(h.i32());
        for(auto &v:ri.gun_points)v=h.vec();
        for(auto &v:ri.gun_submodels)v=h.u8();
        h.p+=8;
        const auto weapon=h.u8();secondary_shot[id]=h.u8();ri.n_guns=h.u8();
        ri.weapon_type=static_cast<weapon_id_type>(weapon);
        h.p+=5;ri.score_value=h.u16();h.p+=2;
        ri.lighting=h.i32();ri.strength=h.i32();ri.mass=h.i32();ri.drag=h.i32();
        h.values(ri.field_of_view);h.values(ri.firing_wait);h.p+=20;h.values(ri.turn_time);
        h.values(ri.max_speed);h.values(ri.circle_distance);
        for(auto &n:ri.rapidfire_count)n=h.u8();
        for(auto &n:ri.evade_speed)n=h.u8();
        ri.cloak_type=h.u8();ri.attack_type=h.u8();
        ri.see_sound=sound(h.u8(),ri.see_sound);ri.attack_sound=sound(h.u8(),ri.attack_sound);
        ri.claw_sound=sound(h.u8(),ri.claw_sound);
        h.p+=17;
        for(auto &group:ri.anim_states)for(auto &j:group){
            j.n_joints=h.u16();int offset=h.u16();
            j.offset=j.n_joints?600+offset:0;
        }
        if(h.i32()!=0xabcd)throw std::runtime_error("D2 robot record mismatch");
        if(id==42||id==49||id==56)ri.attack_type=1;
        if(id==30||id==48){
            ri.contains.type=contained_object_type::robot;
            ri.contains.id.robot=static_cast<robot_id>(id==30?50:63);
            ri.contains.count=4;ri.contains_prob=12;
        }
    }
    void install(){
        if(LevelSharedRobotInfoState.N_robot_types!=24)throw std::runtime_error("Full Descent 1 data required");
        for(unsigned i=0;i<254;++i)palette[i]=gr_find_closest_color(hog[base+i*3],hog[base+i*3+1],hog[base+i*3+2]);
        palette[254]=254;palette[255]=255;
        reader j{ham,81094};
        for(int i=600;i<1745;++i){
            auto &joint=LevelSharedRobotJointState.Robot_joints[i];
            joint.jointnum=j.u16();joint.angles.p=j.u16();joint.angles.b=j.u16();joint.angles.h=j.u16();
        }
        LevelSharedRobotJointState.N_robot_joints=1745;
        weapons();
        for(unsigned i=24;i<64;++i)LevelSharedRobotInfoState.Robot_info[static_cast<robot_id>(i)].model_num=polygon_model_index::None;
        for(auto i:roster)robot(i);
        LevelSharedRobotInfoState.N_robot_types=64;
    }
};
fs::path pref(){return fs::u8path(PHYSFS_getBaseDir())/"d2-pack.ini";}
}
bool configure(std::string path,bool on){
    try{
        if(on){assets check(fs::u8path(path));}
        std::ofstream out(pref(),std::ios::trunc);
        if(!(out<<int(on)<<'\n'<<path<<'\n').flush())throw std::runtime_error("Cannot save d2-pack.ini");
        folder=std::move(path);enabled=on;
        status="Restart to apply";
        return true;
    }catch(const std::exception &e){status=e.what();return false;}
}
void start(){
    try{
        std::ifstream in(pref());std::string mode,path;
        if(std::getline(in,mode)&&std::getline(in,path)&&!path.empty()){
            folder=path;enabled=(mode=="1");
        }
        if(!enabled)return;
        assets files(fs::u8path(folder));
        files.install();ready=true;status="On";
    }catch(const std::exception &e){status=e.what();ready=false;}
}
}
#endif
