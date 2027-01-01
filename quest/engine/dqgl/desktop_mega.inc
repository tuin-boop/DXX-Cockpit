static GLuint mega_shader;
static void draw_mega(const float *eye,const float *view,float sx,float sy,float time)
{
    auto &shader=mega_shader;
    if(!shader){
        const auto v=compile(GL_VERTEX_SHADER,glow_vs);
        const auto f=compile(GL_FRAGMENT_SHADER,R"(#version 330 compatibility
in vec2 v_uv;
out vec4 outColor;
uniform vec2 scale;
uniform sampler2D depthTex;
uniform vec3 center;
uniform vec3 axes[3];
uniform float age,blastScale;
uniform bool plasma,fusion,projectile;
uniform vec3 boltAxis;
uniform float clockTime;
float hash(vec3 p){
    p=fract(p*vec3(.1031,.1030,.0973));
    p+=dot(p,p.yzx+33.33);
    return fract((p.x+p.y)*p.z);
}
float noise3(vec3 p){
    vec3 i=floor(p),u=fract(p);
    u=u*u*(3.-2.*u);
    return mix(mix(mix(hash(i),hash(i+vec3(1,0,0)),u.x),
        mix(hash(i+vec3(0,1,0)),hash(i+vec3(1,1,0)),u.x),u.y),
        mix(mix(hash(i+vec3(0,0,1)),hash(i+vec3(1,0,1)),u.x),
        mix(hash(i+vec3(0,1,1)),hash(i+1.),u.x),u.y),u.z);
}
void main(){
    vec3 ray=vec3((2.*v_uv-1.)/scale,1.);
    float farT=length(ray)*.1/blastScale/(1.-texture(depthTex,v_uv).r*.99998);
    ray=normalize(ray);
    float mid=dot(ray,center);
    float r2=max(0.,dot(center,center)-mid*mid);
    if(projectile){
        float span=sqrt(max(0.,36.-r2));
        float a=max(.15,mid-span),b=min(farT,mid+span);
        if(b<=a)discard;
        vec3 axis=normalize(boltAxis);
        vec3 u=normalize(cross(axis,abs(axis.y)<.92?vec3(0,1,0):vec3(1,0,0)));
        vec3 v=cross(axis,u);
        vec3 glow=vec3(0);
        float stepSize=(b-a)/36.;
        for(int j=0;j<36;++j){
            vec3 q=ray*(a+(float(j)+.5)*stepSize)-center;
            float z=dot(q,axis);
            vec2 p=vec2(dot(q,u),dot(q,v));
            float head=dot(p,p)+z*z*.5;
            float trail=smoothstep(-5.6,-.3,z)*(1.-smoothstep(-.25,.78,z));
            float phase=3.4*z+clockTime*21.;
            vec2 m=vec2(cos(phase),sin(phase))*(.36+.32*trail);
            vec2 f=p-m,g=p+m;
            float strands=exp(-24.*min(dot(f,f),dot(g,g)))*trail;
            glow+=stepSize*(vec3(1.,.83,1.)*exp(-head*4.)*2.6
                +vec3(.45,.065,1.)*(exp(-head*1.35)*.6+strands*1.8)
                +vec3(.41,.036,.64)*trail*exp(-dot(p,p)*3.)*.28);
        }
        outColor=vec4((1.-exp(-glow))*smoothstep(1.7,5.,mid*blastScale),0.);
        return;
    }
    float radius=2.+19.*(1.-exp(-5.*age));
    float wave=2.+48.*age;
    float dist=length(center-ray*clamp(mid,0.,farT));
    if(dist>max(radius*1.35,40.))discard;
    // The shock front sweeps across the visible tunnel surfaces.
    float surface=length(ray*farT-center);
    float ring=(1.-smoothstep(.0,1.3,abs(surface-wave)))*(1.-smoothstep(.15,.83,age));
    float flash=exp(-.0029*surface*surface)*exp(-4.3*age);
    vec3 light=vec3(1.,.51,.18)*flash+vec3(.83,.62,.34)*ring*.54;
    if(plasma)light=vec3(.19,1.,.34)*flash+vec3(.44,1.,.68)*ring*.54;
    if(fusion)light=vec3(.64,.26,1.)*flash+vec3(.85,.62,1.)*ring*.72;
    float halfSpan=sqrt(max(0.,radius*radius*1.75-r2));
    float nearT=max(.08,mid-halfSpan),endT=min(farT,mid+halfSpan);
    vec4 acc=vec4(0);
    // The classic animation supplies the fire. Retain the surface flash,
    // expanding shock front and late smoke without masking the sprite.
    bool classicFire=!fusion && !plasma;
    if(endT>nearT && (!classicFire || age>.42)){
        float stride=(endT-nearT)/24.;
        float t=nearT+stride*(.35+.3*hash(vec3(gl_FragCoord.xy,1.)));
        mat3 basis=mat3(axes[0],axes[1],axes[2]);
        vec3 start=basis*(ray*t-center)/radius,delta=basis*ray*stride/radius;
        for(int i=0;i<24;i++){
            vec3 p=start+float(i)*delta;
            float radiusLocal=length(p);
            if(radiusLocal>1.3)continue;
            vec3 q=3.6*p-vec3(.3,1.55,-.75)*age;
            q+=.34*sin(3.6*p.zxy+age*2.7)+.21*cos(6.7*p.yzx-age*2.4);
            float turbulence=.53*noise3(q)+.28*noise3(q*2.14+age)+.14*noise3(q*4.4-age)+.05*noise3(q*9.);
            float curl=abs(noise3(q*5.7+age*1.6)-.5);
            float fuel=.87-radiusLocal+1.48*(turbulence-.5)+.26*(curl-.17);
            float density=smoothstep(-.075,.18,fuel)*(1.-smoothstep(.84,1.85,age));
            if(classicFire){
                float alpha=1.-exp(-density*stride*.021*smoothstep(.42,.93,age));
                acc+=vec4(.067,.058,.056,1.)*alpha*(1.-acc.a);
                continue;
            }
            float heat=clamp(.42+fuel*.69+1.02*(turbulence-.37)+.78*curl-.71*age,0.,1.);
            vec3 col=mix(vec3(.064,.046,.045),vec3(.91,.093,.008),smoothstep(.24,.56,heat));
            col=mix(col,vec3(1.35,.67,.075),smoothstep(.51,.84,heat));
            col=mix(col,vec3(1.55,1.36,.91),smoothstep(.8,1.,heat));
            if(plasma){
                col=mix(vec3(.016,.052,.044),vec3(.018,.83,.14),smoothstep(.20,.52,heat));
                col=mix(col,vec3(.32,1.35,.49),smoothstep(.48,.81,heat));
                col=mix(col,vec3(1.29,1.56,1.27),smoothstep(.76,1.,heat));
            }
            if(fusion){
                col=mix(vec3(.045,.018,.075),vec3(.39,.025,.98),smoothstep(.20,.54,heat));
                col=mix(col,vec3(1.2,.35,1.46),smoothstep(.5,.82,heat));
                col=mix(col,vec3(1.48,1.32,1.55),smoothstep(.75,1.,heat));
            }
            float alpha=1.-exp(-density*stride*.48);
            acc+=vec4(col,1.)*alpha*(1.-acc.a);
            if(acc.a>.98)break;
        }
    }
    float halo=exp(-dist*dist/(radius*radius*1.4))*exp(-2.7*age);
    if(classicFire)halo*=.16;
    // When flying through a small detonation, keep the target visible
    // through the near smoke while preserving the initial flash.
    float inside=(1.-smoothstep(.65,1.8,length(center)/radius))*(1.-smoothstep(.55,1.,blastScale));
    acc*=1.-inside*(.27+.54*smoothstep(.22,.96,age));
    outColor=vec4(acc.rgb+(fusion?vec3(.38,.09,.75):plasma?vec3(.08,.57,.17):vec3(.62,.19,.035))*halo+light*(1.-acc.a),acc.a);
})");
        shader=link(v,f);glDeleteShader(v);glDeleteShader(f);
    }
    if(!shader)return;
    glUseProgram(shader);
    glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
    auto loc=[](const char *name){return glGetUniformLocation(mega_shader,name);};
    glUniform1i(loc("depthTex"),0);
    glUniform2f(loc("scale"),sx,sy);
    glUniform3fv(loc("axes"),3,view);
    glDisableVertexAttribArray(1);glDisableVertexAttribArray(2);
    glEnableVertexAttribArray(0);
    // Composite overlapping fireballs back to front. Bound each draw to its
    // projected influence so clustered deaths do not cost a full screen each.
    struct Visible {float c[3],age,scale;bool plasma,fusion;};
    Visible visible[std::size(blasts)]{};
    unsigned count=0;
    for(const auto &b:blasts){
        if(b.age>=burn_time)continue;
        float rel[3];
        for(int k=0;k<3;++k)rel[k]=(b.center[k]-eye[k])/b.scale;
        const float z=dot3(rel,view+6);
        if(z<=-40.f)continue;
        unsigned j=count++;
        while(j && visible[j-1].c[2]*visible[j-1].scale<z*b.scale){
            visible[j]=visible[j-1];
            --j;
        }
        visible[j]={{dot3(rel,view),dot3(rel,view+3),z},b.age,b.scale,b.plasma,b.fusion};
    }

    auto draw_volume=[&](const float *c,float extent,float size){
        const float z0=std::max(.08f,c[2]-extent),z1=std::max(.08f,c[2]+extent);
        auto edge=[&](float v,float sign,float projection){
            const float x=v+sign*extent;
            return std::clamp(x*projection/(x*sign>0?z0:z1),-1.f,1.f);
        };
        const float l=edge(c[0],-1,sx),r=edge(c[0],1,sx);
        const float bottom=edge(c[1],-1,sy),top=edge(c[1],1,sy);
        if(l>=r || bottom>=top)return;
        const float quad[]={l,bottom,r,bottom,l,top,r,top};
        glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,quad);
        glUniform3fv(loc("center"),1,c);
        glUniform1f(loc("blastScale"),size);
        glDrawArrays(GL_TRIANGLE_STRIP,0,4);
    };
    glUniform1i(loc("projectile"),0);
    for(unsigned i=0;i<count;++i){
        const auto &b=visible[i];
        glUniform1f(loc("age"),b.age);
        glUniform1i(loc("plasma"),b.plasma);
        glUniform1i(loc("fusion"),b.fusion);
        draw_volume(b.c,40.f,b.scale);
    }
    glUniform1i(loc("projectile"),1);
    glUniform1f(loc("clockTime"),std::fmod(time,100.f));
    for(unsigned i=0;i<bolt_count;++i){
        const auto &bolt=bolts[i];
        const float size=.84f+.46f*bolt.charge;
        float rel[3];
        for(int k=0;k<3;++k)rel[k]=(bolt.center[k]-eye[k])/size;
        const float c[]={dot3(rel,view),dot3(rel,view+3),dot3(rel,view+6)};
        if(c[2]<=-6.f)continue;
        const float n[]={dot3(bolt.axis,view),dot3(bolt.axis,view+3),dot3(bolt.axis,view+6)};
        glUniform3fv(loc("boltAxis"),1,n);
        draw_volume(c,6.f,size);
    }
    glBlendFunc(GL_ONE_MINUS_DST_COLOR,GL_ONE);
}
