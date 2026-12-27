// Draw in 320x200 dashboard art coordinates before the cabin captures its gauges.
namespace {
// Preview the real gauge (including ammo).
// Game time keeps the preview paused with the simulation.
template<typename Weapon>
static bool monitor_visible(Weapon weapon,bool enabled,bool *after_preview=nullptr)
{
    static auto previous=weapon;
    static fix64 last=GameTime64,until=0;
    if(!enabled || GameTime64<last)
        until=0;
    else if(previous!=weapon)
        until=GameTime64+F1_0*3/2;
    previous=weapon;
    last=GameTime64;
    if(after_preview)
        *after_preview=until!=0 && GameTime64>=until && GameTime64-until<3*F1_0;
    return enabled && GameTime64>=until;
}

namespace instrument {
    auto color=[](unsigned rgb){glColor3ub(rgb>>16,rgb>>8,rgb);};
    auto rect=[](float x,float y,float w,float h){
        glVertex2f(x,y);glVertex2f(x+w,y);glVertex2f(x+w,y+h);glVertex2f(x,y+h);
    };
    auto label=[](float x,float y,const char *str,float size=.52f){
        // Three by five phosphor glyphs, high bit first.
        static constexpr unsigned glyphs[]={
            0x7b6f,0x2c97,0x73e7,0x73cf,0x5bc9,0x79cf,0x79ef,0x7249,0x7bef,0x7bcf,
            0x7bed,0x6bae,0x7927,0x6b6e,0x79e7,0x79e4,0x796f,0x5bed,0x7497,0x124e,
            0x5bad,0x4927,0x5fed,0x5f6d,0x7b6f,0x7be4,0x7b7b,0x6bad,0x79cf,0x7492,
            0x5b6f,0x5b6a,0x5bfd,0x5aad,0x5a92,0x72a7};
        for(;*str;++str,x+=size*4){
            const auto c=*str;
            const unsigned bits=c>='0'&&c<='9'?glyphs[c-'0']:c>='A'&&c<='Z'?glyphs[c-'A'+10]:c=='+'?0x5d0:c=='-'?0x1c0:0;
            for(int i=0;i<15;++i)if(bits&(1<<(14-i)))rect(x+(i%3)*size,y+(i/3)*size,size,size);
        }
    };

    // Render the live HUD font in panel coordinates inside the current quad batch.
    static void hud_text(float cx,float y,float max_width,float height,const char *text)
    {
        const auto &font=*GAME_FONT;
        const bool prop=font.ft_flags&FT_PROPORTIONAL;
        const bool colored=font.ft_flags&FT_COLOR;
        auto width=[&](unsigned char ch)->unsigned{
            if(ch<font.ft_minchar || ch>font.ft_maxchar)return font.ft_w/2;
            return prop?font.ft_widths[ch-font.ft_minchar]:font.ft_w;
        };
        unsigned total=0;
        for(auto p=text;*p;++p)total+=width(*p);
        if(!total || !font.ft_h)return;
        const float sy=height/font.ft_h,sx=std::min(sy,max_width/total);
        float x=cx-total*sx*.5f;
        for(auto p=text;*p;++p){
            const unsigned char ch=*p;
            const unsigned w=width(ch);
            if(ch>=font.ft_minchar && ch<=font.ft_maxchar && ch!=' '){
                const unsigned idx=ch-font.ft_minchar,stride=colored?w:(w+7)/8;
                const auto data=prop?font.ft_chars[idx]:font.ft_data+idx*stride*font.ft_h;
                for(unsigned row=0;row<font.ft_h;++row){
                    const auto line=data+row*stride;
                    auto lit=[&](unsigned col){return colored?line[col]!=255:(line[col/8]&(128u>>(col%8)))!=0;};
                    for(unsigned col=0;col<w;){
                        if(!lit(col)){++col;continue;}
                        const auto start=col;
                        while(col<w && lit(col))++col;
                        rect(x+start*sx,y+row*sy,(col-start)*sx,sy);
                    }
                }
            }
            x+=w*sx;
        }
    }
}
#include "guided_display.inc"
static void draw_gun_sight(unsigned ammo,bool missile=false)
{
    using namespace instrument;
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_TEXTURE_2D);glDisable(GL_DEPTH_TEST);glDisable(GL_LIGHTING);
    glDisable(GL_ALPHA_TEST);glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    const float w=270.f*SWIDTH/SHEIGHT;
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();glOrtho(-w,w,270,-270,-1,1);
    glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
    glBegin(GL_QUADS);
    glColor4ub(3,14,19,199);
    rect(-139,218,278,27);rect(-79,-242,158,20);
    const unsigned yaw=(pyro::gun_yaw*360u+32768u)/65536u%360;
    const char *bearing=yaw<45||yaw>=315?"FWD":yaw<135?"RIGHT":yaw<225?"REAR":"LEFT";
    char info[64];
    std::snprintf(info,sizeof(info),"VULCAN   %03u %-5s   AMMO %05u",yaw,bearing,ammo);
    if(missile)std::snprintf(info,sizeof(info),"GUIDED   LINK %02d S   7 EXIT",f2i(wire::rocket->lifeleft+F1_0-1));
    color(0x88ffe0);hud_text(0,224,252,15,info);
    color(0xffbf55);hud_text(0,-238,147,13,missile?"MISSILE CAM":"TURRET CAM   ALT");
    rect(-139,218,25,1.3f);rect(114,218,25,1.3f);
    color(0x9cffe3);
    for(int i=-4;i<=4;++i)rect(i*27.f-.5f,211,1,i%2?3:6);
    for(int pass=0;pass<2;++pass){
        const float e=pass?0.f:.8f;
        color(pass?(pyro::flash>.2f?0xffbe47:0x9dffe5):0x062128);
        for(float sign:{-1.f,1.f}){
            rect(sign*14-6-e,-.75f-e,12+2*e,1.5f+2*e);
            rect(-.75f-e,sign*14-6-e,1.5f+2*e,12+2*e);
        }
        rect(-1-e,-1-e,2+2*e,2+2*e);
    }
    glEnd();glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);glPopAttrib();
}
struct contact {float x,up,z,distance;};
static void draw_radar_contacts(const object &ship,const float *axes)
{
    using namespace instrument;
    constexpr float range=200;
    std::vector<contact> targets;
    for(const auto &bot:LevelUniqueObjectState.Objects.vcptr){
        if(bot.type!=object_type::OBJ_ROBOT || (bot.flags&(OF_SHOULD_BE_DEAD|OF_EXPLODING)) || bot.shields<0)continue;
        const float dx=f2fl(bot.pos.x)-f2fl(ship.pos.x),dy=f2fl(bot.pos.y)-f2fl(ship.pos.y),dz=f2fl(bot.pos.z)-f2fl(ship.pos.z);
        const float r=std::sqrt(dx*dx+dy*dy+dz*dz);
        if(r>range)continue;
        auto project=[&](int i){return dx*axes[i]+dy*axes[i+1]+dz*axes[i+2];};
        targets.push_back({project(0),project(3),project(6),r});
    }
    std::sort(targets.begin(),targets.end(),[](const contact &a,const contact &b){return a.distance<b.distance;});
    glBegin(GL_QUADS);
    color(0x155346);rect(65,157,54,.22f);rect(98,158,.2f,33);
    char buf[32];
    color(0x81ff97);label(68,153,"THREAT");
    std::snprintf(buf,sizeof(buf),"CNT %02u",static_cast<unsigned>(targets.size()));
    color(0x66e8dd);label(101,153,buf);
    constexpr float cx=82,cy=174,radius=14;
    const float sweep=std::fmod(static_cast<double>(GameTime64)/F1_0,3.)*2.0943951;
    color(0x18554e);rect(cx-radius,cy,28,.2f);rect(cx,cy-radius,.2f,28);
    for(int i=0;i<240;++i){
        const float a=i*.02617994f;
        for(float r:{4.6f,9.3f,14.f})rect(cx+r*std::sin(a),cy-r*std::cos(a),.28f,.28f);
    }
    for(int i=0;i<10;++i){
        const float a=sweep-i*.026f;
        color(i==0?0x6de5df:0x104840);
        for(float r=1;r<radius;r+=.24f)rect(cx+r*std::sin(a),cy-r*std::cos(a),.32f,.32f);
    }
    color(0x96fff4);rect(cx-.3f,cy-1,.6f,2);rect(cx-1,cy+.4f,2,.5f);
    color(0x55aaa0);label(100,160,"BRG RNG");
    label(100,187,"200 U");
    glEnd();
    // In ship coordinates positive up points toward the top of the scope.
    // Use the same height tolerance for the symbols and the range list.
    constexpr float level_band=4.f;
    auto elevation=[](float up){return up>level_band?1:up<-level_band?-1:0;};
    glBegin(GL_TRIANGLES);
    // Paint nearer contacts last so overlapping blips keep the gold marker.
    for(size_t i=targets.size();i>0;--i){
        const auto &t=targets[i-1];
        const float x=cx+t.x*radius/range,y=cy-t.z*radius/range;
        const int direction=elevation(t.up);
        for(float scale:{1.23f,1.f}){
            color(scale>1?0x020e0c:i==1?0xffbe66:0xff554b);
            if(direction){
                glVertex2f(x,y-direction*1.36f*scale);
                glVertex2f(x-1.42f*scale,y+direction*.94f*scale);
                glVertex2f(x+1.42f*scale,y+direction*.94f*scale);
            }else{
                // Compensate for the tall pixels of the dashboard artwork.
                float px=x+1.14f*scale,py=y;
                for(int j=1;j<=16;++j){
                    glVertex2f(x,y);glVertex2f(px,py);
                    const float angle=j*.392699082f;
                    px=x+1.14f*scale*std::cos(angle);
                    py=y+1.04f*scale*std::sin(angle);
                    glVertex2f(px,py);
                }
            }
        }
    }
    glEnd();
    glBegin(GL_QUADS);
    for(size_t i=0;i<targets.size() && i<4;++i){
        const auto &t=targets[i];
        color(i==0?0xffbe66:0xff554b);
        const int direction=elevation(t.up);
        const int heading=(360+int(std::round(std::atan2(t.x,t.z)*57.29578f)))%360;
        std::snprintf(buf,sizeof(buf),"%03d %03d%c",heading,int(t.distance),direction>0?'+':direction<0?'-':' ');
        label(100,165+5*i,buf,.49f);
    }
    const auto &info=ship.ctype.player_info;
    const auto weapon=info.Primary_weapon.get_active();
    static constexpr const char *names[]={"LASER","VULCAN","SPREAD","PLASMA","FUSION"};
    const unsigned idx=static_cast<unsigned>(weapon);
    color(0x91f898);
    if(weapon==primary_weapon_index::vulcan)std::snprintf(buf,sizeof(buf),"VULCAN %u",vulcan_ammo_scale(info.vulcan_ammo));
    else std::snprintf(buf,sizeof(buf),"%s",idx<5?names[idx]:"");
    label(73,189,buf);
    glEnd();
}

static void draw_ship_tips()
{
    using namespace instrument;
    struct tip {const char *key,*action;};
    static constexpr tip tips[]={
        {"PRESS O","HIDE TIPS"},
        {"HOLD ALT","LOOK AROUND"},
        {"PRESS Y","RADAR"},
        {"PRESS U","RIGHT SCREEN"},
        {"HOLD H","ENERGY TO SHIELDS"},
        {"HOLD TAB","ORBIT SHIP"},
        {"SHIFT+1","LASER PATTERN"},
        {"HOLD F","FLASHLIGHT"},
        {"MOUSE WHEEL","ZOOM"},
        {"VULCAN + ALT","TURRET CAM"},
        {"PRESS 7","GUIDED / HOMING"},
        {"TAP TAB","MAP"},
    };
    constexpr fix64 cycle=10*F1_0,visible=6*F1_0,sweep=3*F1_0/4;
    static fix64 epoch=GameTime64,last=GameTime64,fade_end=0;
    static bool enabled=false;
    static unsigned index=0;
    const bool on=remaster::get(remaster::ship_tips);
    if(GameTime64<last || (on && !enabled)){
        epoch=GameTime64;
        fade_end=0;
    }
    const auto age=GameTime64-epoch;
    const auto phase=age%cycle;
    if(on || enabled){
        index=(age/cycle)%std::size(tips);
        fade_end=GameTime64+std::min({sweep,phase,visible-phase});
    }
    enabled=on;
    last=GameTime64;
    if(GameTime64>=fade_end)return;
    const auto &msg=tips[index];
    const float t=float(fade_end-GameTime64)/sweep;
    const float progress=t*t*(3-2*t);
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_TEXTURE_2D);glDisable(GL_DEPTH_TEST);glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);glDisable(GL_ALPHA_TEST);
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();glOrtho(0,320,200,0,-1,1);
    glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
    // Clip each wipe to its own strip. Keep the edges of the energy bars visible.
    glEnable(GL_SCISSOR_TEST);
    for(bool right:{false,true}){
        const float cx=right?219.f:105.f;
        const float inner=cx+(right?-26.f:26.f);
        const float edge=inner+(right?52.f:-52.f)*progress;
        const int x0=int(std::min(inner,edge)*SWIDTH/320);
        const int x1=int(std::max(inner,edge)*SWIDTH/320);
        glScissor(x0,0,x1-x0,SHEIGHT);
        glBegin(GL_QUADS);
        glColor4ub(8,6,3,200);rect(cx-26,131.65f,52,6.6f);
        color(right?0xffefb5:0xffbb4a);
        const float drift=(right?-3.f:3.f)*(1-progress);
        hud_text(cx+drift,132.05f,49,5.9f,right?msg.action:msg.key);
        if(progress<1){
            const float glow=4*t*(1-t);
            for(float radius:{5.f,2.5f,1.25f}){
                glColor4f(1,.58f,.12f,glow*.42f/radius);
                rect(edge-radius,131.65f,2*radius,6.6f);
            }
            glColor4f(1,.94f,.68f,glow);
            rect(edge-.6f,131.65f,1.2f,6.6f);
        }
        glEnd();
    }
    glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);
    glPopAttrib();
}

static void draw_vulcan_prompt()
{
    using namespace instrument;
    glBegin(GL_QUADS);
    color(0x227666);rect(69,155,46,.45f);rect(69,191.5f,46,.45f);
    color(0x91f898);hud_text(92,157,38,6,"PRESS");
    color(0xffbe66);rect(78,165,28,12);
    color(0x020e0c);hud_text(92,166,25,10,"ALT");
    color(0x91f898);hud_text(92,177.5f,22,6,"FOR");
    color(0x83ffef);hud_text(92,184,51,6.5f,"VULCAN CAM");
    glEnd();
}


// Identify the actual image on the glass, including automatic previews and
// consecutive missiles. Animation frames and ammo changes are the same feed.
enum class panel_source { weapon, radar, hint, guided, rear, media, missile };
struct panel_signal {
    panel_source source;
    unsigned id=0;
};
struct panel_switch {
    panel_signal previous{};
    fix64 last=0,start=0;
    bool initialized=false,active=false;

    void draw(panel_signal signal,float x,float width)
    {
        if(!initialized || GameTime64<last)
            active=false;
        else if(signal.source!=previous.source || signal.id!=previous.id){
            active=true;
            start=GameTime64;
        }
        initialized=true;
        previous=signal;
        last=GameTime64;
        if(!active)return;
        constexpr fix64 duration=F1_0/4;
        if(GameTime64-start>=duration){active=false;return;}
        const float t=float(GameTime64-start)/duration;
        // A pair of phosphor traces opens out from the centre of the tube.
        // Leave the live image visible through the dimmed portion.
        const float open=t*t*(3-2*t);
        const float edge=21.5f*(1-open);
        using instrument::rect;
        glPushAttrib(GL_ALL_ATTRIB_BITS);
        glDisable(GL_TEXTURE_2D);glDisable(GL_DEPTH_TEST);glDisable(GL_LIGHTING);
        glDisable(GL_CULL_FACE);glDisable(GL_ALPHA_TEST);
        glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();glOrtho(0,320,200,0,-1,1);
        glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
        glBegin(GL_QUADS);
        glColor4f(.01f,.045f,.055f,.84f*(1-t));
        rect(x,151,width,edge);rect(x,194-edge,width,edge);
        // Local deterministic noise leaves the game's random sequence alone.
        unsigned seed=unsigned(x)+unsigned(t*15)*931u;
        auto sample=[&](){seed=1664525u*seed+1013904223u;return float(seed>>16)/65536.f;};
        for(int i=0;i<64;++i){
            const float length=width*(.03f+.38f*sample());
            const float left=x+(width-length)*sample();
            const float y=151+42.6f*sample();
            glColor4f(.48f,1,.87f,(.1f+.48f*sample())*(1-t)*(1-t));
            rect(left,y,length,.3f);
        }
        for(float y=151;y<193.9f;y+=1.2f){
            glColor4f(.02f,.06f,.09f,.32f*(1-t));
            rect(x,y,width,.3f);
        }
        for(float y:{151+edge,194-edge}){
            for(float radius:{2.2f,.95f,.30f}){
                const float top=std::max(151.f,y-radius);
                const float bottom=std::min(194.f,y+radius);
                const float intensity=radius>1?.15f:radius>.5f?.42f:.95f;
                glColor4f(intensity,1,.87f,intensity*(1-t*t));
                rect(x,top,width,bottom-top);
            }
        }
        glEnd();
        glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);
        glPopAttrib();
    }
};

static void draw_threat_scope(const object &ship,const float *axes,bool hint)
{
    using namespace instrument;
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_TEXTURE_2D);glDisable(GL_BLEND);glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);glDisable(GL_ALPHA_TEST);
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();glOrtho(0,320,200,0,-1,1);
    glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
    glBegin(GL_QUADS);
    color(0x020e0c);rect(63,151,58,43);
    glEnd();
    if(hint)
        draw_vulcan_prompt();
    else
        draw_radar_contacts(ship,axes);
    glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);
    glPopAttrib();
}

static panel_signal draw_aux_camera(grs_canvas &canvas,const object &ship,bool preview_secondary)
{
    namespace feed=cockpit_feed;
    const object *camera=&ship;
    if(feed::tracking){
        const auto rocket=LevelUniqueObjectState.Objects.vcptr(feed::missile);
        if(rocket->type==object_type::OBJ_WEAPON && rocket->signature==feed::signature &&
           !(rocket->flags&(OF_SHOULD_BE_DEAD|OF_EXPLODING)) && rocket->lifeleft>0 &&
           rocket->ctype.laser_info.parent_signature==ship.signature &&
           rocket->ctype.laser_info.parent_num==get_local_player().objnum)
            camera=&*rocket;
        else feed::tracking=false;
    }
    if(!feed::tracking && wire::selected && (feed::right==feed::RightDisplay::weapons ||
        GameTime64<wire::preview_until)){draw_guided_display();return {panel_source::guided};}
    if(!feed::tracking && (preview_secondary || feed::right!=feed::RightDisplay::rear)){
        if(!preview_secondary && feed::right==feed::RightDisplay::photo){
            pyro::cabin.draw_photo();
            return {panel_source::media};
        }
        return {panel_source::weapon,static_cast<unsigned>(ship.ctype.player_info.Secondary_weapon.get_active())};
    }
    const auto saved=Viewer;
    const auto old_rear=Rear_view;
    Viewer=camera;
    Rear_view=!feed::tracking;
    grs_subcanvas monitor;
    const int x=SWIDTH*203/320,y=SHEIGHT*151/200,w=SWIDTH*61/320,h=SHEIGHT*43/200;
    gr_init_sub_canvas(monitor,canvas,x,y,w,h);
    glPushAttrib(GL_SCISSOR_BIT);
    glEnable(GL_SCISSOR_TEST);glScissor(x,SHEIGHT-y-h,w,h);
    glClear(GL_COLOR_BUFFER_BIT);
    gr_set_current_canvas(monitor);
    window_rendered_data window;
    render_frame(monitor,Newdemo_state==ND_STATE_RECORDING?-1:0,window);
    gr_set_fontcolor(monitor,BM_XRGB(0,31,0),TRANSPARENCY_COLOR);
    gr_string(monitor,*GAME_FONT,0x8000,FSPACY(2),feed::tracking?"MISSILE":"REAR");
    gr_set_current_canvas(canvas);
    glPopAttrib();
    Viewer=saved;Rear_view=old_rear;
    if(feed::tracking)return {panel_source::missile,static_cast<unsigned>(feed::signature)};
    return {panel_source::rear};
}
}
