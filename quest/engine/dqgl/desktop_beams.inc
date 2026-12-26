#include "weapon_smoke.h"
namespace remaster {
namespace {
struct Lamp { float p[3],n[3],gain,color[3]; };
std::vector<Lamp> lamps;
float beam;
float dot3(const float *a,const float *b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
void begin_beams(){
    lamps.clear();
    bolt_count=0;
    beam=flashlight?get(torch)*.2f:0.f;
    if(!world)return;
    const auto &s=state();
    for(GLuint prog:{s.program,s.program_opaque})if(prog){
        glUseProgram(prog);
        glUniform1f(glGetUniformLocation(prog,"u_torch"),beam);
        glUniform3fv(glGetUniformLocation(prog,"u_shipOffset"),1,ship_offset);
        glUniform3fv(glGetUniformLocation(prog,"u_shipAxis"),1,ship_forward);
    }
    glUseProgram(0);
}
}
void lamp(const float *p,const float *n,float gain,const float *rgb){
    for(const auto &l:lamps)
        if(std::abs(l.p[0]-p[0])<.1f && std::abs(l.p[1]-p[1])<.1f && std::abs(l.p[2]-p[2])<.1f)return;
    lamps.push_back({{p[0],p[1],p[2]},{n[0],n[1],n[2]},gain,{rgb[0],rgb[1],rgb[2]}});
}
#include "desktop_mega.inc"
void scatter(const float *eye,const float *view,float sx,float sy,float time){
    if(!world)return;
    const bool fire=bolt_count || (get(particles) && std::any_of(std::begin(blasts),std::end(blasts),
        [](const Detonation &b){return b.age<burn_time;}));
    if(!fire && ((lamps.empty() && !beam) || (!get(shafts) && !get(dust))))return;
    // Eye-space cones for the closest visible lighting panels. Beam lengths
    // and radii are in game units. Stop integrating at the first solid pixel.
    float source[12][4]{},dir[12][4]{},rank[12]{},tints[12][3]{};
    int used=0;
    for(const auto &l:lamps){
        float rel[3];
        for(int i=0;i<3;++i)rel[i]=l.p[i]-eye[i];
        const float d=dot3(rel,rel);
        if(d>90*90 || dot3(rel,l.n)>.05f || dot3(rel,view+6)<-12)continue;
        // Keep colored strips visible in rooms with rows of ceiling lights.
        const float priority=d*(std::min({l.color[0],l.color[1],l.color[2]})<.55f?.22f:1.f);
        int k=used<12?used:std::max_element(rank,rank+12)-rank;
        if(used==12 && priority>=rank[k])continue;
        if(used<12)++used;
        rank[k]=priority;
        for(int j=0;j<3;++j){
            source[k][j]=dot3(rel,view+j*3);
            dir[k][j]=dot3(l.n,view+j*3);
            tints[k][j]=l.color[j];
        }
        source[k][3]=l.gain*std::clamp((90.f-std::sqrt(d))/32.f,0.f,1.f);
        dir[k][3]=18;
    }
    if(!used && !beam && !fire)return;
    static GLuint program,point,depth;
    static int width,height;
    if(!program || !glIsTexture(depth)){
        mega_shader=0;
        const auto v=compile(GL_VERTEX_SHADER,glow_vs);
        const auto f=compile(GL_FRAGMENT_SHADER,R"(#version 330 compatibility
in vec2 v_uv;
out vec4 outColor;
uniform sampler2D depthTex;
uniform vec4 source[12],axis[12];
uniform vec3 hues[12],shipAxis,shipOffset;
uniform int lamps;
uniform vec4 params;
void main(){
    vec3 ray=vec3((v_uv*2.-1.)/params.xy,1.);
    float z=texture(depthTex,v_uv).r;
    float dist=length(ray)*.1/(1.-z*.99998);
    ray=normalize(ray);
    vec3 amount=vec3(0);
    for(int i=0;i<lamps;++i){
        vec3 p=source[i].xyz,n=axis[i].xyz;
        // Integrate several overlapping sections of the widening cone.
        // Each section is clipped by the actual scene depth.
        vec3 mid=p+n*8.;
        vec3 delta=mid-ray*clamp(dot(mid,ray),0.,dist);
        if(dot(delta,delta)>144.)continue;
        float l=0.;
        for(int j=0;j<6;++j){
            float along=1.+float(j)*2.65;
            vec3 centre=p+n*along;
            float radius=1.38+along*.235;
            float t=dot(centre,ray);
            vec3 offset=centre-t*ray;
            float w=dot(offset,offset)/(radius*radius);
            float visible=smoothstep(-radius,radius,dist-t)*smoothstep(0.,2.,t);
            l+=visible*exp2(-2.45*w)*(1.-along/axis[i].w);
        }
        amount+=l*source[i].w*hues[i];
    }
    // The scattering cone and the surface spotlight share one ship axis.
    float cone=0.;
    if(params.z>0.){
        vec3 forward=normalize(shipAxis);

        for(int j=0;j<10;++j){
            float s=float(j)+1.,t=.45*s*s;
            vec3 rel=ray*t-shipOffset;
            float depthAlong=dot(rel,forward);
            float axial=depthAlong-.6;
            if(axial<=0.)continue;
            float width=.45+.49*axial;
            float radial=max(0.,dot(rel,rel)-depthAlong*depthAlong)/(width*width);
            cone+=(1.-smoothstep(.20,1.08,radial))*smoothstep(-s*.5,s*.5,dist-t);
        }
    }
    vec3 glow=min(vec3(.34),amount*.20)+vec3(.86,.95,1.)*cone*.019*params.z;
    outColor=vec4(glow*params.w,0.);
})");
        program=link(v,f);glDeleteShader(v);glDeleteShader(f);
        const auto pv=compile(GL_VERTEX_SHADER,R"(#version 330 compatibility
uniform vec2 scale;
out vec4 dustColor;
void main(){
    vec3 p=gl_Vertex.xyz;
    gl_Position=vec4(p.xy*scale,p.z*1.00004-.200004,p.z);
    gl_PointSize=gl_Vertex.w;
    dustColor=gl_Color;
})");
        const auto pf=compile(GL_FRAGMENT_SHADER,R"(#version 330 compatibility
in vec4 dustColor;
out vec4 outColor;
void main(){
    vec2 d=gl_PointCoord*2.-1.;
    outColor=vec4(dustColor.rgb*(1.-smoothstep(.04,1.,dot(d,d))),0.);
})");
        point=link(pv,pf);glDeleteShader(pv);glDeleteShader(pf);
        glGenTextures(1,&depth);width=height=0;
    }
    if(!program || !point)return;
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_ALPHA_TEST);glDisable(GL_CULL_FACE);glDisable(GL_SCISSOR_TEST);
    glEnable(GL_BLEND);glBlendFunc(GL_ONE_MINUS_DST_COLOR,GL_ONE);
    glDepthMask(GL_FALSE);
    glDisable(GL_DEPTH_TEST);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D,depth);
    if(get(shafts) || fire){
        if(width!=::screen[2] || height!=::screen[3]){
            width=::screen[2];height=::screen[3];
            glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT24,width,height,0,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        }
        glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,::screen[0],::screen[1],width,height);
    }
    if(fire)draw_mega(eye,view,sx,sy,time);
    if(get(shafts)){
        glUseProgram(program);
        auto loc=[](const char *name){return glGetUniformLocation(program,name);};
        glUniform3fv(loc("shipOffset"),1,ship_offset);
        glUniform3fv(loc("shipAxis"),1,ship_forward);
        glUniform3fv(loc("hues"),used,&tints[0][0]);
        glUniform1i(loc("depthTex"),0);glUniform1i(loc("lamps"),used);
        glUniform4fv(loc("source"),used,&source[0][0]);
        glUniform4fv(loc("axis"),used,&dir[0][0]);
        glUniform4f(loc("params"),sx,sy,beam,get(shafts)*.2f);
        static constexpr float quad[]={-1,-1,1,-1,-1,1,1,1};
        glDisableVertexAttribArray(1);glDisableVertexAttribArray(2);
        glEnableVertexAttribArray(0);glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,quad);
        glDrawArrays(GL_TRIANGLE_STRIP,0,4);
    }
    glDisableVertexAttribArray(0);glDisableVertexAttribArray(1);glDisableVertexAttribArray(2);
    if(get(dust)){
        // Stable world-space motes. Only draw them where a beam catches them.
        glUseProgram(point);
        glUniform2f(glGetUniformLocation(point,"scale"),sx,sy);
        glEnable(GL_DEPTH_TEST);glEnable(GL_PROGRAM_POINT_SIZE);
        glEnable(GL_POINT_SPRITE);
        constexpr float cell=1.35f;
        const int x0=std::floor(eye[0]/cell),y0=std::floor(eye[1]/cell),z0=std::floor(eye[2]/cell);
        const float strength=get(dust)*.2f;
        glBegin(GL_POINTS);
        for(int x=x0-10;x<=x0+10;++x)for(int y=y0-10;y<=y0+10;++y)for(int z=z0-10;z<=z0+10;++z){
            unsigned hash=x*73856093u ^ y*19349663u ^ z*83492791u;
            auto random=[&](){hash^=hash>>16;hash*=0x7feb352du;hash^=hash>>15;return (hash&65535)/65536.f;};
            float r[3]={(x+random())*cell-eye[0],(y+random())*cell-eye[1],(z+random())*cell-eye[2]};
            float d=dot3(r,r);
            if(d>196 || d<1.5 || dot3(r,view+6)<.8)continue;
            const float phase=random()*6.283f+time*(.3f+random()*.44f);
            r[0]+=.29f*std::sin(phase);r[1]+=.33f*std::cos(.83f*phase);r[2]+=.21f*std::sin(.6f*phase);
            const float p[]={dot3(r,view),dot3(r,view+3),dot3(r,view+6)};
            if(p[2]<.8f || std::abs(p[0]*sx)>p[2] || std::abs(p[1]*sy)>p[2])continue;
            const float rel[]={p[0]-ship_offset[0],p[1]-ship_offset[1],p[2]-ship_offset[2]};
            const float axial=dot3(rel,ship_forward);
            const float width=.45f+.49f*(axial-.6f);
            const float light=axial>.6f?beam*std::clamp(1.f-(dot3(rel,rel)-axial*axial)/(width*width),0.f,1.f):0.f;
            float lit[3]={light*.86f,light*.95f,light};
            for(int i=0;i<used;++i){
                const float v[]={p[0]-source[i][0],p[1]-source[i][1],p[2]-source[i][2]};
                const float h=dot3(v,dir[i]);
                if(h<0 || h>18)continue;
                const float w=2.1f+.34f*h;
                const float local=source[i][3]*std::max(0.f,1.f-(dot3(v,v)-h*h)/(w*w))*(1.f-h/18);
                for(int k=0;k<3;++k)lit[k]+=local*tints[i][k];
            }
            const float brightness=std::min(.76f,strength*(.72f+.47f*std::sin(phase*2))*
                std::clamp((196-d)/85,0.f,1.f)*std::min(1.f,(d-1.5f)/5));
            if(brightness*std::max({lit[0],lit[1],lit[2]})<.018f)continue;
            glColor3f(brightness*lit[0],brightness*lit[1],brightness*lit[2]);
            glVertex4f(p[0],p[1],p[2],std::clamp(::screen[3]*(.017f+.017f*random())/p[2],1.65f,4.4f));
        }
        glEnd();
    }
    glUseProgram(0);glPopAttrib();
}
}

