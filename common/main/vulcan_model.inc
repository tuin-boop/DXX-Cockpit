// A block-built six-barrel rotor, receiver and gimbal in ship coordinates.
// Both views use the same dimensions, depth buffer and rotating assembly.
g3s_lrgb descentquest_object_static_light(const d_level_unique_light_state &, vcobjptridx_t);
void descentquest_eye_space(const vms_vector &, float out[3]);
static void draw_vulcan(const object &ship,const vms_vector &eye,const vms_matrix &view,float sx,float sy)
{
    const vulcan_mount gun(ship,pyro::gun_view);
    const auto player=LevelUniqueObjectState.Objects.vcptridx(Viewer);
    const bool per_pixel=dqvr_settings()->pixel_lighting;
    const auto base=per_pixel?descentquest_object_static_light(LevelUniqueLightState,player)
                             :compute_object_light(LevelUniqueLightState,player);
    float centre[3];
    descentquest_eye_space(ship.pos,centre);
    auto sample=[&](const vms_vector &pos){
        std::array<float,3> light{f2fl(base.r),f2fl(base.g),f2fl(base.b)};
        if(per_pixel){
            float point[3];
            descentquest_eye_space(pos,point);
            desktop_sample_lights(point,centre,light.data());
        }
        for(auto &c:light)c=std::clamp(c,0.f,1.f);
        return light;
    };
    const auto receiver=sample(gun.pivot);
    const auto muzzle=sample(vm_vec_scale_add(gun.pivot,gun.basis.fvec,fl2f(2.56f)));
    auto transform=[&](const vms_matrix &b){
        auto axis=[&](const vms_vector &v,const vms_vector &n){return f2fl(vm_vec_build_dot(v,n));};
        const auto d=vm_vec_build_sub(gun.pivot,eye);
        const GLfloat m[]={
            axis(b.rvec,view.rvec),axis(b.rvec,view.uvec),-axis(b.rvec,view.fvec),0,
            axis(b.uvec,view.rvec),axis(b.uvec,view.uvec),-axis(b.uvec,view.fvec),0,
            axis(b.fvec,view.rvec),axis(b.fvec,view.uvec),-axis(b.fvec,view.fvec),0,
            axis(d,view.rvec),axis(d,view.uvec),-axis(d,view.fvec),1};
        glLoadMatrixf(m);
    };
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_CULL_FACE);glDisable(GL_BLEND);glDisable(GL_ALPHA_TEST);
    glDisable(GL_TEXTURE_2D);glDisable(GL_LIGHTING);glDisable(GL_FOG);
    glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glDepthFunc(GL_LEQUAL);
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();
    glFrustum(-.1/sx,.1/sx,-.1/sy,.1/sy,.1,5000);
    glMatrixMode(GL_MODELVIEW);glPushMatrix();
    auto box=[&](float x,float y,float z,float w,float h,float l,unsigned color,bool flame=false){
        constexpr int faces[][4]={{0,1,3,2},{4,6,7,5},{0,4,5,1},{2,3,7,6},{0,2,6,4},{1,5,7,3}};
        constexpr float shade[]={.82f,.64f,.68f,1.f,.55f,.86f};
        const float heat=pyro::flash*std::clamp(z*.32f,0.f,.85f);
        const float along=std::clamp(z/2.56f,0.f,1.f);
        const auto lit=[&](int c,unsigned value){
            const float light=flame?1.f:receiver[c]+along*(muzzle[c]-receiver[c]);
            return float(value&255)*light;
        };
        const float r=lit(0,color>>16),g=lit(1,color>>8),b=lit(2,color);
        glBegin(GL_QUADS);
        for(int i=0;i<6;++i){
            const float s=shade[i]/255.f;
            glColor3f(r*s+heat,g*s+heat*.39f,b*s+heat*.08f);
            for(auto k:faces[i])glVertex3f(x+((k&1)?.5f:-.5f)*w,y+((k&2)?.5f:-.5f)*h,z+((k&4)?.5f:-.5f)*l);
        }
        glEnd();
    };
    constexpr unsigned steel=0x72889a,iron=0x344452,black=0x15202c,amber=0xf59a34;
    if(!pyro::gun_view){
        transform(ship.orient);
        box(0,.84f,0,1.12f,1.12f,1.35f,iron);
        box(0,.49f,0,1.34f,.18f,1.18f,black);
        box(0,.34f,0,1.20f,.15f,1.06f,steel);
        for(float s:{-1.f,1.f}){
            box(s*.56f,.09f,0,.18f,.72f,.72f,iron);
            box(s*.66f,0,0,.08f,.36f,.42f,amber);
        }
    }
    transform(gun.basis);
    box(0,0,-.11f,.99f,.77f,1.26f,iron);
    box(0,0,-.73f,.84f,.66f,.19f,black);
    box(0,0,.50f,.86f,.69f,.22f,steel);
    box(0,0,.64f,.73f,.61f,.12f,black);
    for(float side:{-1.f,1.f}){
        box(side*.445f,-.21f,-.07f,.18f,.31f,1.25f,black);
        for(int j=0;j<6;++j)box(side*.46f,-.22f,-.55f+j*.18f,.18f,.23f,.09f,steel);
        box(side*.31f,-.371f,.16f,.12f,.064f,.58f,amber);
    }
    // Recessed cooling slots and brass fasteners on the underside.
    box(0,-.35f,.545f,.61f,.038f,.116f,iron);
    for(int j=-4;j<=4;++j)
        box(j*.056f,-.372f,.545f,.029f,.014f,.081f,black);
    for(float side:{-1.f,1.f}){
        box(side*.355f,-.349f,.512f,.12f,.047f,.186f,iron);
        box(side*.355f,-.376f,.517f,.077f,.018f,.074f,steel);
        box(side*.355f,-.387f,.517f,.041f,.011f,.039f,black);
        for(int j=0;j<3;++j)box(side*.29f,-.31f,.642f+j*.018f,.081f,.024f,.010f,amber);
    }
    if(!pyro::gun_view){
        box(0,-.57f,0,.36f,.42f,.43f,black);
        box(0,-.87f,0,.43f,.31f,.34f,steel);
        box(0,-.88f,.18f,.31f,.24f,.06f,black);
        box(0,-.88f,.216f,.20f,.16f,.03f,0x42c7e3);
    }
    glTranslatef(0,0,-.064f*pyro::flash);
    glRotatef(pyro::rotor,0,0,1);
    box(0,0,1.52f,.13f,.13f,1.73f,black);
    for(int k=0;k<6;++k){
        glRotatef(60,0,0,1);
        box(.197f,0,1.57f,.115f,.115f,1.82f,k%2?0x566879:steel);
        box(.263f,0,1.54f,.024f,.041f,1.52f,0x9aaab0);
        for(float z:{.82f,1.04f,2.14f,2.32f}){
            box(.19f,0,z,.248f,.32f,.107f,iron);
            box(.319f,0,z,.034f,.20f,.083f,z==2.32f?amber:steel);
            box(.34f,0,z,.016f,.05f,.046f,black);
        }
        box(.197f,0,2.48f,.147f,.147f,.16f,steel);
        box(.197f,0,2.564f,.091f,.091f,.01f,black);
        if(pyro::flash>.12f && k==0){
            box(.197f,0,2.58f+.23f*pyro::flash,.15f,.15f,.52f*pyro::flash,0xffdb71,true);
            box(.197f,0,2.63f+.39f*pyro::flash,.071f,.071f,.8f*pyro::flash,0xff6916,true);
        }
    }
    glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);glPopAttrib();
}
