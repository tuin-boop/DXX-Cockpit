using cockpit_feed::Display;

// Original gauges and briefing art use fixed locations on the cockpit texture.
// Copy only when routing a feed across the dashboard. No CPU pixel readback.
struct panel_copy {
    GLuint texture=0;
    int width=0,height=0;

    void capture(bool right){
        const int x=(right?203:63)*SWIDTH/320,w=(right?61:58)*SWIDTH/320;
        const int h=43*SHEIGHT/200,y=SHEIGHT-151*SHEIGHT/200-h;
        glPushAttrib(GL_TEXTURE_BIT);
        if(!texture || !glIsTexture(texture)){
            glGenTextures(1,&texture);
            width=0;
        }
        glBindTexture(GL_TEXTURE_2D,texture);
        if(width!=w || height!=h){
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
            glCopyTexImage2D(GL_TEXTURE_2D,0,GL_RGB,x,y,w,h,0);
            width=w;height=h;
        }else glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,x,y,w,h);
        glPopAttrib();
    }
    void show(bool right) const {
        const float x=right?203:63,end=right?264:121;
        glPushAttrib(GL_ALL_ATTRIB_BITS);
        glDisable(GL_BLEND);glDisable(GL_DEPTH_TEST);glDisable(GL_LIGHTING);
        glDisable(GL_CULL_FACE);glDisable(GL_ALPHA_TEST);
        glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,texture);
        glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_REPLACE);
        glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();glOrtho(0,320,200,0,-1,1);
        glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
        glBegin(GL_QUADS);
        glTexCoord2f(0,1);glVertex2f(x,151);glTexCoord2f(1,1);glVertex2f(end,151);
        glTexCoord2f(1,0);glVertex2f(end,194);glTexCoord2f(0,0);glVertex2f(x,194);
        glEnd();
        glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);
        glPopAttrib();
    }
};

static void draw_weapon_panel(grs_canvas &canvas,const object &ship,bool right,unsigned pack){
    using namespace instrument;
    const auto &pi=ship.ctype.player_info;
    const auto primary=pi.Primary_weapon.get_active();
    const auto secondary=pi.Secondary_weapon.get_active();
    const float x=right?233.5f:92.f;
    constexpr const char *guns[]={"LASER","VULCAN CANNON","SPREADFIRE","PLASMA CANNON","FUSION CANNON"};
    constexpr const char *missiles[]={"CONCUSSION","HOMING","PROXIMITY BOMB","SMART MISSILE","MEGA MISSILE"};
    constexpr const char *extra[]={"SUPER LASER V","SUPER LASER VI","GAUSS CANNON","HELIX CANNON","PHOENIX","OMEGA CANNON","FLASH MISSILE","GUIDED MISSILE","SMART MINE","MERCURY","EARTHSHAKER"};
    const char *title=pack?extra[pack-30]:right?missiles[unsigned(secondary)]:guns[unsigned(primary)];
    const auto id=pack?static_cast<weapon_id_type>(pack):right?Secondary_weapon_to_weapon_info[secondary]:Primary_weapon_to_weapon_info[primary];
    char line[40]{};
    if(right){
        const unsigned bombs=pi.secondary_ammo[secondary_weapon_index::proximity];
        const unsigned ammo=pack==37?unsigned(wire::ammo):pack?d2pack::gear.ammo[pack-36]:pi.secondary_ammo[secondary];
        if(!pack && secondary==secondary_weapon_index::proximity)
            std::snprintf(line,sizeof(line),"BOMBS  %02u",bombs);
        else std::snprintf(line,sizeof(line),"AMMO %02u   B %02u",ammo,bombs);
    }else if(pack==32 || (!pack && primary==primary_weapon_index::vulcan))
        std::snprintf(line,sizeof(line),"AMMO  %u",vulcan_ammo_scale(pi.vulcan_ammo));
    else if(pack==35)std::snprintf(line,sizeof(line),"CHARGE  %d%%",d2pack::gear.charge*100/F1_0);
    else if(pack==30 || pack==31 || (!pack && primary==primary_weapon_index::laser))
        std::snprintf(line,sizeof(line),"%sLEVEL %u",+(pi.powerup_flags&player_flag::quad_lasers)?"QUAD  ":"",pack?pack-25:unsigned(pi.laser_level)+1);
    else std::snprintf(line,sizeof(line),"ENERGY  %d",f2i(pi.energy));
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_TEXTURE_2D);glDisable(GL_BLEND);glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);glDisable(GL_ALPHA_TEST);glDisable(GL_CULL_FACE);
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();glOrtho(0,320,200,0,-1,1);
    glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
    glBegin(GL_QUADS);
    color(0x020e0c);rect(right?203:63,151,right?61:58,43);
    color(0x205d56);rect(x-26,158,52,.25f);rect(x-26,186,52,.25f);
    color(0x88ffe0);hud_text(x,152.5f,51,4,title);
    color(0xffc867);hud_text(x,188,51,4,line);
    glEnd();
    glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);
    glPopAttrib();
    const auto picture=Weapon_info[id].picture;
    PIGGY_PAGE_IN(picture);
    auto &icon=GameBitmaps[picture];
    // Use one scale for both axes in cockpit texture space. D1 art was
    // authored for 320x200 on a 4:3 monitor, D2 hires for 640x480.
    const float source_width=icon.bm_w*(pack?1.f:5.f/6.f);
    const float scale=std::min(48.f/std::max(1.f,source_width),26.f/std::max(1.f,float(icon.bm_h)));
    const float w=source_width*scale,h=icon.bm_h*scale;
    ogl_ubitmapm_cs(canvas,int((x-w*.5f)*SWIDTH/320),int((172-h*.5f)*SHEIGHT/200),
        std::max(1,int(w*SWIDTH/320+.5f)),std::max(1,int(h*SHEIGHT/200+.5f)),icon,255);
}

static void draw_missile_standby(){
    using namespace instrument;
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_TEXTURE_2D);glDisable(GL_BLEND);glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);glDisable(GL_ALPHA_TEST);glDisable(GL_CULL_FACE);
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();glOrtho(0,320,200,0,-1,1);
    glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
    glBegin(GL_QUADS);
    color(0x020e0c);rect(203,151,61,43);
    color(0x205d56);rect(205,158,57,.25f);rect(205,186,57,.25f);
    color(0x88ffe0);hud_text(233.5f,152.5f,53,4,"MISSILE CAM");
    color(0xffc867);hud_text(233.5f,169,50,6,"STANDBY");
    color(0x82e0ba);hud_text(233.5f,188,54,3.6f,"AWAITING LAUNCH");
    glEnd();
    glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);
    glPopAttrib();
}

static void draw_cockpit_panels(grs_canvas &canvas,const object &ship,const float *axes){
    namespace feed=cockpit_feed;
    const auto &pi=ship.ctype.player_info;
    const bool solo=!(Game_mode&GM_MULTI);
    if(solo)update_enemy_contact();
    if(!feed::photo_available){
        if(feed::left==Display::media)feed::left=Display::primary;
        if(feed::right==Display::media)feed::right=Display::secondary;
    }
    auto left=feed::left,right=feed::right;
    if(!solo){
        if(left==Display::radar || left==Display::enemy)left=Display::primary;
        if(right==Display::radar || right==Display::enemy)right=Display::secondary;
    }
    const auto selected=[&](Display mode){return left==mode || right==mode;};
    pyro::play_media(pyro::cabin.media && selected(Display::media),CGameCfg.MusicVolume);
    const object *rocket=nullptr;
    if(feed::tracking){
        const auto candidate=LevelUniqueObjectState.Objects.vcptr(feed::missile);
        if(candidate->type==object_type::OBJ_WEAPON && candidate->signature==feed::signature &&
           !(candidate->flags&(OF_SHOULD_BE_DEAD|OF_EXPLODING)) && candidate->lifeleft>0 &&
           candidate->ctype.laser_info.parent_signature==ship.signature &&
           candidate->ctype.laser_info.parent_num==get_local_player().objnum)
            rocket=&*candidate;
        else feed::tracking=false;
    }

    // Temporary previews never change the chosen modes. Do not duplicate a
    // weapon display already pinned on the other side.
    static auto last_left=left,last_right=right;
    const auto primary=pi.Primary_weapon.get_active();
    const unsigned details=primary==primary_weapon_index::laser
        ? (static_cast<unsigned>(pi.laser_level)<<1) | unsigned(+(pi.powerup_flags & player_flag::quad_lasers)!=0)
        : 0;
    bool after=false;
    const bool can_preview_primary=last_left==left && left==Display::radar && right!=Display::primary;
    const bool preview_primary=weapon_preview(std::pair{primary,details},can_preview_primary,&after);
    const bool can_preview=last_right==right && left!=Display::secondary &&
        (right==Display::rear || right==Display::media || right==Display::radar);
    const bool preview_secondary=weapon_preview(std::pair{pi.Secondary_weapon.get_active(),wire::selected},
        can_preview && !wire::selected);
    last_left=left;last_right=right;
    const bool hint=left==Display::radar && after && primary==primary_weapon_index::vulcan;
    if(preview_primary || (can_preview_primary && d2pack::gear.primary && GameTime64<d2pack::preview_primary))left=Display::primary;
    if(can_preview && (wire::selected?GameTime64<wire::preview_until:(preview_secondary || (d2pack::gear.secondary && GameTime64<d2pack::preview_secondary))))
        right=Display::secondary;
    if(rocket && feed::auto_missile && !selected(Display::missile))right=Display::missile;

    auto render=[&](Display mode)->panel_signal{
        switch(mode){
            case Display::primary:
                draw_weapon_panel(canvas,ship,false,d2pack::gear.primary);
                if(auto w=d2pack::gear.primary)return {panel_source::weapon,w};
                return {panel_source::weapon,static_cast<unsigned>(primary)|(details<<8)};
            case Display::secondary:
                if(wire::selected && !d2pack::ready){draw_guided_display();return {panel_source::guided};}
                draw_weapon_panel(canvas,ship,true,wire::selected?37:d2pack::gear.secondary);
                if(wire::selected)return {panel_source::guided};
                if(auto w=d2pack::gear.secondary)return {panel_source::secondary,w};
                return {panel_source::secondary,static_cast<unsigned>(pi.Secondary_weapon.get_active())};
            case Display::radar:
                draw_threat_scope(ship,axes,hint);
                return {hint?panel_source::hint:panel_source::radar};
            case Display::enemy:return draw_enemy_monitor(canvas);
            case Display::media:pyro::cabin.draw_photo();return {panel_source::media};
            case Display::rear:draw_camera(canvas,&ship,false);return {panel_source::rear};
            case Display::missile:
                if(rocket){
                    draw_camera(canvas,rocket,true);
                    return {panel_source::missile,static_cast<unsigned>(feed::signature)};
                }
                draw_missile_standby();return {panel_source::standby};
        }
        return {};
    };
    const auto right_source=[](Display mode){
        return mode==Display::secondary || mode==Display::rear || mode==Display::media || mode==Display::missile;
    };
    static panel_copy copies[2];
    panel_signal signals[2]{};
    if(!right_source(left) && right_source(right)){
        signals[1]=render(right);
        signals[0]=render(left);
    }else if(left==right){
        // Mirror the same frame, including a video or live camera.
        signals[0]=signals[1]=render(left);
        copies[0].capture(right_source(left));
        copies[0].show(!right_source(left));
    }else{
        // Capture existing weapon artwork before an overlay can cover it.
        const bool right_first=right==Display::primary || right==Display::secondary;
        for(bool side:{right_first,!right_first}){
            const auto mode=side?right:left;
            signals[side]=render(mode);
            copies[side].capture(right_source(mode));
        }
        copies[0].show(false);copies[1].show(true);
    }
    static panel_switch screens[2];
    screens[0].draw(signals[0],63,58);
    screens[1].draw(signals[1],203,61);
}
