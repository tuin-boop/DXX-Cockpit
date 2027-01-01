#include "robot_dossiers.inc"

static void update_enemy_contact()
{
    auto &target=cockpit_feed::enemy;
    if(!target.acquired)return;
    if(!target.destroyed){
        const auto bot=LevelUniqueObjectState.Objects.vcptr(target.number);
        if(bot->type==object_type::OBJ_ROBOT && bot->signature==target.signature &&
           static_cast<unsigned>(get_robot_id(bot))==target.type &&
           bot->shields>=0 && !(bot->flags&(OF_EXPLODING|OF_SHOULD_BE_DEAD)))return;
        target.destroyed=true;
        target.clear_at=GameTime64+F1_0*3;
    }
    if(GameTime64>=target.clear_at)target={};
}

static panel_signal draw_enemy_monitor(grs_canvas &canvas)
{
    using namespace instrument;
    const auto &target=cockpit_feed::enemy;
    const bool locked=target.acquired && target.type<LevelSharedRobotInfoState.N_robot_types;
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_TEXTURE_2D);glDisable(GL_BLEND);glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);glDisable(GL_CULL_FACE);glDisable(GL_ALPHA_TEST);
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();glOrtho(0,320,200,0,-1,1);
    glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
    glBegin(GL_QUADS);
    color(0x020e0c);rect(63,151,58,43);
    color(0x205d56);rect(65,158,54,.25f);rect(65,186,54,.25f);
    if(!locked){
        color(0x88ffe0);hud_text(92,152.5f,49,4,"ENEMY INFO");
        color(0x22645e);
        for(int i=-7;i<=7;++i)rect(92+3*i,163,0.35f,i%3?2:4);
        const float sweep=92+21*std::sin(double(GameTime64)*2.5/F1_0);
        color(0x94ffda);rect(sweep,162,.65f,6);
        color(0xffc867);hud_text(92,171,48,4.5f,"HIT A ROBOT");
        color(0x75cdc4);hud_text(92,178,47,3.8f,"TO IDENTIFY");
        color(0x82e0ba);hud_text(92,188,47,3.6f,"Y LEFT  U RIGHT");
    }else{
        // Tactical estimates in the same ID order as the archive. The
        // original briefings only rate a subset of the full roster.
        static constexpr unsigned ratings[]={2,2,2,0,1,3,3,2,1,3,1,1,2,0,0,3,3,4,2,2,1,2,2,4,1,2,2,3,1,2,3,0,0,0,0,0,2,1,1,1,2,1,2,3,2,0,0,3,3,1,2,3,0,3,3,3,1,0,0,0,0,0,0,1};
        static_assert(std::size(ratings)==std::size(dossiers));
        static constexpr const char *names[]={"LOW","MEDIUM","HIGH","SEVERE","BOSS"};
        static constexpr unsigned colors[]={0x82f68a,0xffd66b,0xff9255,0xff584a,0xff4444};
        const auto id=target.type;
        const auto &r=LevelSharedRobotInfoState.Robot_info[static_cast<robot_id>(id)];
        const unsigned base=id<std::size(ratings)?ratings[id]:2;
        const auto rating=base==4?4:std::min(3u,base+(target.variant>=5?2u:target.variant?1u:0u));
        const auto *file=id<std::size(dossiers)?&dossiers[id]:nullptr;
        char title[64];
        const auto &tier=robot_variant::get(target.variant);
        std::snprintf(title,sizeof(title),"%s%s%s",target.variant?tier.name:"",target.variant?" ":"",file?file->name:"UNKNOWN");
        color(target.variant>=5?0xff6565:0x91ffdb);hud_text(92,152.5f,53,4.2f,title);
        color(0x66bcb3);hud_text(107,160,20,3.5f,"THREAT");
        color(colors[rating]);hud_text(107,165,21,4.3f,names[rating]);
        color(0x66bcb3);hud_text(107,172,21,3.5f,"SHIELD");
        const auto hp=target.destroyed?0:LevelUniqueObjectState.Objects.vcptr(target.number)->shields;
        char value[16];
        std::snprintf(value,sizeof(value),"%d",f2i(hp));
        color(0x9cffb1);hud_text(107,176.5f,20,4.5f,value);
        color(0x194439);rect(97,182,20,1.3f);
        color(0x73f0ab);rect(97,182,20*std::clamp(float(hp)/std::max(1,robot_variant::hp(r.strength,target.variant)),0.f,1.f),1.3f);
        color(target.destroyed?0xff8045:0xffd077);
        hud_text(92,188,52,3.8f,target.destroyed?"DESTROYED":file?file->weapon:"UNKNOWN");
    }
    glEnd();
    glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);
    glPopAttrib();
    if(!locked)return {panel_source::scanning};
    const auto model=LevelSharedRobotInfoState.Robot_info[static_cast<robot_id>(target.type)].model_num;
    if(model!=polygon_model_index::None && unsigned(model)<LevelSharedPolygonModelState.N_polygon_models){
        grs_subcanvas bay;
        const int x=65*SWIDTH/320,y=159*SHEIGHT/200,w=30*SWIDTH/320,h=26*SHEIGHT/200;
        // Enlarge the briefing viewport slightly and clip it to the bay.
        const int pad_x=w/9,pad_y=h/9;
        gr_init_sub_canvas(bay,canvas,x-pad_x,y-pad_y,w+2*pad_x,h+2*pad_y);
        glPushAttrib(GL_SCISSOR_BIT);
        glEnable(GL_SCISSOR_TEST);glScissor(x,SHEIGHT-y-h,w,h);
        const vms_angvec angle{-1400,0,static_cast<fixang>(GameTime64/5)};
        robot_variant::paint=target.variant;
        draw_model_picture(bay,LevelSharedPolygonModelState.Polygon_models[model],angle);
        robot_variant::paint=0;
        // The small instrument loses detail in shadow. Lift only the model.
        glPushAttrib(GL_ALL_ATTRIB_BITS);
        glDisable(GL_TEXTURE_2D);glDisable(GL_DEPTH_TEST);glDisable(GL_LIGHTING);
        glDisable(GL_CULL_FACE);glDisable(GL_ALPHA_TEST);
        glEnable(GL_BLEND);glBlendFunc(GL_DST_COLOR,GL_ONE);
        glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();
        glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
        glScissor(x,SHEIGHT-y-h,w,h);glEnable(GL_SCISSOR_TEST);
        glBegin(GL_QUADS);color(0xffffff);rect(-1,-1,2,2);glEnd();
        glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);
        glPopAttrib();
        glPopAttrib();
    }
    return {panel_source::enemy,static_cast<unsigned>(target.signature)};
}
