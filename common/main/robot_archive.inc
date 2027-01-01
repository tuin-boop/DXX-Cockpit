#include "panel_font.inc"

#include "robot_dossiers.inc"

struct robot_archive_window final : window {
    using window::window;
    unsigned current=0,count=0,variant=0;
    std::array<unsigned,MAX_ROBOT_TYPES> roster{};
    fix64 stamp=0;
    vms_angvec angle{};
    bool dragging=false,spin=true;
    void reset(){
        angle={-1200,0,29500};
        stamp=timer_query();
        spin=true;
        dragging=false;
    }
    void select(int step){
        current=step<0?(current+count-1)%count:(current+1)%count;
        reset();
    }
    void rotate(int dx,int dy){
        spin=false;
        angle.h+=dx;
        angle.p+=dy;
    }
    void draw(){
        using namespace instrument;
        const auto now=timer_query();
        if(spin)angle.h+=std::clamp<fix64>(now-stamp,0,F1_0/12)*6500/F1_0;
        stamp=now;
        const unsigned id=roster[current];
        const auto &r=LevelSharedRobotInfoState.Robot_info[static_cast<robot_id>(id)];
        const bool boss=r.boss_flag!=boss_robot_id{};
        const unsigned tier=boss?0:variant;
        const auto &finish=robot_variant::get(tier);
        const robot_dossier unknown={"Unidentified unit","Unknown","Unknown","No PTMC file is available.","","","Inspect the model for hardpoints."};
        const auto &d=id<std::size(dossiers)?dossiers[id]:unknown;
        auto &canvas=grd_curscreen->sc_canvas;
        gr_set_current_canvas(canvas);
        gr_clear_canvas(canvas,BM_XRGB(0,0,0));
        grs_subcanvas model;
        gr_init_sub_canvas(model,canvas,SWIDTH*23/640,SHEIGHT*71/360,SWIDTH*285/640,SHEIGHT*208/360);
        robot_variant::paint=tier;
        draw_model_picture(model,LevelSharedPolygonModelState.Polygon_models[r.model_num],angle);
        robot_variant::paint=0;
        glPushAttrib(GL_ALL_ATTRIB_BITS);
        glDisable(GL_TEXTURE_2D);glDisable(GL_DEPTH_TEST);glDisable(GL_LIGHTING);
        glDisable(GL_CULL_FACE);glDisable(GL_ALPHA_TEST);glDisable(GL_BLEND);glDisable(GL_SCISSOR_TEST);
        glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();glOrtho(0,640,360,0,-1,1);
        glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
        // Lift the inspection bay exposure without changing the level or briefing lights.
        glEnable(GL_BLEND);glBlendFunc(GL_DST_COLOR,GL_ONE);
        glBegin(GL_QUADS);color(0xc0c0c0);rect(23,71,285,208);glEnd();
        glDisable(GL_BLEND);
        glBegin(GL_QUADS);
        constexpr unsigned cyan=0x70e2d4,white=0xe6efe4,gold=0xffbb56,dim=0x689e9e,rule=0x215051;
        auto text=[](unsigned tint,float x,float y,float height,float width,const char *s){
            color(tint);hud_text(x,y,width,height,s,0);
        };
        char buf[64];
        color(0x071518);rect(0,0,640,51);rect(0,311,640,49);
        color(0x061013);rect(321,62,299,238);
        color(rule);rect(20,50,600,1);rect(20,311,600,1);
        text(gold,21,10,9,180,"PTMC  /  INTELLIGENCE");
        text(white,20,24,18,270,"ROBOT ARCHIVE");
        std::snprintf(buf,sizeof(buf),"FILE  %02u / %02u",current+1,count);
        text(cyan,510,21,12,110,buf);
        for(unsigned i=0;i<count;++i){
            color(i==current?gold:rule);
            rect(341+i*279.f/count,41,270.f/count-1,i==current?3:1.5f);
        }
        color(cyan);
        for(float x:{20.f,310.f})for(float y:{63.f,285.f}){
            rect(x,y,x<100?13:-13,1);rect(x,y,1,y<100?10:-10);
        }
        color(rule);
        for(int i=1;i<20;++i)for(float x:{20.f,310.f})
            rect(x,63+i*11.1f,x<100?4:-4,.55f);
        text(dim,23,291,8,105,spin?"AUTO ROTATE":"MANUAL VIEW");
        std::snprintf(buf,sizeof(buf),"MODEL  %02u",unsigned(r.model_num));
        text(dim,245,291,8,65,buf);
        if(!boss){
            std::snprintf(buf,sizeof(buf),"V  %s  %d.%d%%",finish.name,finish.weight/10,finish.weight%10);
            text(tier>=5?0xff6868:gold,117,291,8,119,buf);
            if(tier){
                std::snprintf(buf,sizeof(buf),"SPEED +%d%%    RATE +%d%%",finish.speed-100,finish.rate-100);
                color(0x9ad4d2);hud_text(165,65,215,7,buf);
            }
        }
        std::snprintf(buf,sizeof(buf),"%s%s%s",tier?finish.name:"",tier?" ":"",d.name);
        text(tier>=5?0xff6868:gold,333,72,16,277,buf);
        text(cyan,333,94,10,276,d.role);
        color(rule);rect(333,111,274,.6f);rect(333,181,274,.6f);
        auto row=[&](int y,const char *key,const char *value){
            text(dim,333,y,10,86,key);text(white,428,y,10,179,value);
        };
        row(119,"ARMAMENT",d.weapon);
        std::snprintf(buf,sizeof(buf),"%d",f2i(robot_variant::hp(r.strength,tier)));row(134,"SHIELDS",buf);
        std::snprintf(buf,sizeof(buf),"%u",unsigned(robot_variant::points(r.score_value,tier)));row(149,"SCORE",buf);
        row(164,"SYSTEM",r.boss_flag!=boss_robot_id{}?"Cloak / teleport":r.cloak_type?"Cloaking device":r.attack_type?"Contact attack":r.n_guns?"Ranged attack":"Support");
        text(cyan,333,191,9,150,"FIELD REPORT");
        text(white,333,207,10,276,d.line1);text(white,333,221,10,276,d.line2);text(white,333,235,10,276,d.line3);
        text(gold,333,258,9,150,"PILOT NOTE");
        text(white,333,274,10,276,d.advice);
        color(0x103538);rect(20,322,90,25);rect(530,322,90,25);
        color(cyan);hud_text(65,329,76,11,"< PREV");hud_text(575,329,76,11,"NEXT >");
        color(white);hud_text(320,321,388,10,"Arrows or wheel  Browse    Drag or WASD  Rotate");
        color(dim);hud_text(320,338,388,9,"V  Variant    SPACE  Spin    R  Reset    ESC  Back");
        glEnd();
        glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);glPopAttrib();
    }
    window_event_result event_handler(const d_event &event) override {
        switch(event.type){
            case event_type::window_created:
                for(unsigned i=0;i<LevelSharedRobotInfoState.N_robot_types && i<roster.size();++i){
                    const auto model=LevelSharedRobotInfoState.Robot_info[static_cast<robot_id>(i)].model_num;
                    if(model!=polygon_model_index::None && unsigned(model)<LevelSharedPolygonModelState.N_polygon_models)
                        roster[count++]=i;
                }
                reset();
                break;
            case event_type::window_activated:
                key_toggle_repeat(1);stamp=timer_query();break;
            case event_type::window_deactivated:
            case event_type::window_close:
                dragging=false;key_toggle_repeat(0);return window_event_result::ignored;
            case event_type::window_draw:
                if(!count)return window_event_result::close;
                draw();timer_delay(F1_0/90);break;
            case event_type::key_command:
                if(!count)return window_event_result::close;
                switch(event_key_get(event)){
                    case KEY_ESC:return window_event_result::close;
                    case KEY_LEFT:select(-1);break;
                    case KEY_RIGHT:select(1);break;
                    case KEY_A:rotate(-1400,0);break;
                    case KEY_D:rotate(1400,0);break;
                    case KEY_W:rotate(0,-1400);break;
                    case KEY_S:rotate(0,1400);break;
                    case KEY_SPACEBAR:spin=!spin;break;
                    case KEY_R:reset();break;
                    case KEY_V:
                        if(LevelSharedRobotInfoState.Robot_info[static_cast<robot_id>(roster[current])].boss_flag==boss_robot_id{})
                            variant=(variant+1)%robot_variant::count;
                        break;
                }
                break;
            case event_type::mouse_button_down:{
                if(!count)return window_event_result::close;
                const auto button=event_mouse_get_button(event);
                if(button==mbtn::right)return window_event_result::close;
                if(button==mbtn::z_up)select(-1);
                if(button==mbtn::z_down)select(1);
                if(button==mbtn::left){
                    const auto [x,y,z]=mouse_get_pos();
                    if(y>SHEIGHT*311/360 && x<SWIDTH*120/640)select(-1);
                    else if(y>SHEIGHT*311/360 && x>SWIDTH*520/640)select(1);
                    else dragging=true;
                }
                break;
            }
            case event_type::mouse_button_up:
                if(event_mouse_get_button(event)==mbtn::left)dragging=false;
                break;
            case event_type::mouse_moved:
                if(dragging){
                    const auto delta=event_mouse_get_delta(event);
                    rotate(delta[0]*96000/SWIDTH,delta[1]*60000/SHEIGHT);
                }
                break;
            default:return window_event_result::ignored;
        }
        return window_event_result::handled;
    }
};
