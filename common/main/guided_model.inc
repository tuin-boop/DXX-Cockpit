// +Z runs from the exhaust to the red cap. Stacked voxel rows form the casing.
static void draw_guided_models(const vms_vector &eye,const vms_matrix &view,float sx,float sy)
{
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_CULL_FACE);glDisable(GL_BLEND);glDisable(GL_ALPHA_TEST);
    glDisable(GL_TEXTURE_2D);glDisable(GL_LIGHTING);glDisable(GL_FOG);
    glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glDepthFunc(GL_LEQUAL);
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();
    glFrustum(-.1/sx,.1/sx,-.1/sy,.1/sy,.1,5000);
    glMatrixMode(GL_MODELVIEW);glPushMatrix();
    for(const auto *o:wire::visible){
        const bool pack=o->type==object_type::OBJ_POWERUP;
        const auto d=vm_vec_build_sub(o->pos,eye);
        auto dot=[](const vms_vector &a,const vms_vector &b){return f2fl(vm_vec_build_dot(a,b));};
        const auto &b=pack?view:o->orient;
        const GLfloat m[]={
            dot(b.rvec,view.rvec),dot(b.rvec,view.uvec),-dot(b.rvec,view.fvec),0,
            dot(b.uvec,view.rvec),dot(b.uvec,view.uvec),-dot(b.uvec,view.fvec),0,
            dot(b.fvec,view.rvec),dot(b.fvec,view.uvec),-dot(b.fvec,view.fvec),0,
            dot(d,view.rvec),dot(d,view.uvec),-dot(d,view.fvec),1};
        glLoadMatrixf(m);
        const float t=float(GameTime64% (F1_0*8))/F1_0;
        if(pack){glRotatef(-88,1,0,0);glRotatef(t*90,0,0,1);}
        const float unit=pack?f2fl(o->size)/20.f:.085f;
        glScalef(unit,unit,unit);
        auto box=[](float x,float y,float z,float w,float h,float l,unsigned rgb,float lum=1.f){
            constexpr int faces[][4]={{0,1,3,2},{4,6,7,5},{0,4,5,1},{2,3,7,6},{0,2,6,4},{1,5,7,3}};
            constexpr float shade[]={.48f,1.f,.72f,.94f,.56f,.82f};
            for(int i=0;i<6;++i){
                const float f=shade[i]*lum/255.f;
                glColor3f((rgb>>16)*f,((rgb>>8)&255)*f,(rgb&255)*f);
                for(auto k:faces[i])glVertex3f(x+((k&1)?.5f:-.5f)*w,y+((k&2)?.5f:-.5f)*h,z+((k&4)?.5f:-.5f)*l);
            }
        };
        auto ring=[&](int z,int n,int r,unsigned rgb){
            for(int y=-r+1;y<r;++y){
                const float x=std::floor(std::sqrt(float(r*r-y*y)));
                box(0,y,z+n*.5f,x*2,1,n,rgb,1.f-.45f*std::abs(y)/r);
            }
        };
        const int copies=pack && get_powerup_id(*o)==powerup_type_t::POW_HOMING_AMMO_4?4:1;
        for(int j=0;j<copies;++j){
            glPushMatrix();
            if(copies==4){glTranslatef(j&1?6:-6,j&2?6:-6,0);glScalef(.78f,.78f,.78f);}
            glBegin(GL_QUADS);
            ring(-21,2,3,0x353942);ring(-19,6,4,0xb7bdc2);ring(-13,2,4,0x23356d);
            ring(-11,18,3,0xbcc4cc);ring(7,1,4,0x424652);ring(8,5,4,0xd4d7da);
            ring(13,3,4,0x263571);ring(16,2,4,0xc80c13);ring(18,2,3,0xe7181e);
            ring(20,2,2,0xf22626);ring(22,1,1,0xff4333);
            for(float side:{-1.f,1.f})for(int i=0;i<3;++i){
                box(side*(3+i),0,4-i,1,1,5-i,0x989ea4);
                box(0,side*(3+i),4-i,1,1,5-i,0x989ea4);
            }
            if(!pack){ring(-24,3,2,0xff7c18);ring(-27,3,1,0xffda73);}
            glEnd();glPopMatrix();
        }
    }
    glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);glPopAttrib();
}
