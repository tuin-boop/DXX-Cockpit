#include "dqgl.cpp"
#include "dqvr.h"
#include "cockpit_feed.h"
namespace {
#include "desktop_glow.inc"
bool world;
float model_alpha;
auto settings=[]{
    dqvr_settings_t v{};
    v.spatial_sound=1; v.units_per_meter=3.6f;
    v.dynamic_light=1; v.object_light=1.5f;
    v.texture_upscale=4; v.anisotropic_filtering=8;
    v.pixel_lighting=v.colored_light=v.surface_motion=1;
    v.corners=v.edges=v.particles=v.door_lights=v.bump=v.shine=1;
    return v;
}();
}
#include "desktop_features.inc"
#include "desktop_beams.inc"
extern "C" {
const dqvr_settings_t *dqvr_settings(){remaster::get(remaster::pixel);return &settings;}
float dqvr_units_per_meter(){return settings.units_per_meter;}
int dqvr_classic(){return 0;}
int dqvr_split_half(){return 0;}
int dqvr_walls_near_first(){return 1;}
int dqvr_probe_no_particles(){return 0;}
float dqvr_ship_shield(){return shield;}
float dqvr_cockpit_nose(){return -1;}
void dqvr_reset_body(){}
void dqvr_set_model_alpha(float a){model_alpha=a;}
float dqvr_model_alpha(){return model_alpha;}
void dqvr_set_pixel_lights(int n,const float *p,int){dqgl_set_pixel_lights(n,p);}
void dqvr_haze_glow(int on){dqgl_set_haze_glow(on);}
#define FX1(name,T) void dqvr_##name(T a){dqgl_##name(a);}
#define FX2(name,T,U) void dqvr_##name(T a,U b){dqgl_##name(a,b);}
FX1(set_emissive,float)
FX1(set_model_textures,int)
FX1(set_seamless,int)
FX1(set_surface,int)
FX1(set_surface_strength,float)
FX1(set_sky,int)
FX1(set_flat_art,int)
FX1(set_feather,float)
FX1(set_pixel_lighting,float)
FX1(keep_frames,int)
FX2(set_sprite,int,float)
FX2(set_texture_material,unsigned,int)
FX2(set_volume,float,int)
FX2(set_corners,int,const float *)
FX2(set_edge_ends,const float *,const float *)
FX2(prepare_frame_motion,unsigned,unsigned)
void dqvr_set_next_frame(unsigned t,float p,int m){dqgl_set_next_frame(t,p,m);}
void dqvr_set_world_up(float x,float y,float z){dqgl_set_world_up(x,y,z);}
void dqvr_set_edge_tint(float r,float g,float b){dqgl_set_edge_tint(r,g,b);}
void dqvr_set_pixel_light_exclusion(float x,float y,float z,float r){dqgl_set_pixel_light_exclusion(x,y,z,r);}
void dqvr_set_edges(int n,const float *p,const float *l,const unsigned *t,float r){dqgl_set_edges(n,p,l,t,r);}
void dqvr_set_seams(int n,const float *p,const float *m,float r,unsigned t){dqgl_set_seams(n,p,m,r,t);}
}
void desktop_prepare()
{
    remaster::get(remaster::pixel);
    dqgl_set_texture_upscale(settings.texture_upscale);
    dqgl_set_bump(settings.bump,settings.shine);
    dqgl_set_corner_strength(settings.corners);
}
void remaster::casters(const float *bodies,int count)
{
    if(!world)return;
    const auto &s=state();
    for(GLuint program:{s.program,s.program_opaque}){
        if(!program)continue;
        glUseProgram(program);
        glUniform1i(glGetUniformLocation(program,"u_bodies"),count);
        if(!bodies)glUniform1f(glGetUniformLocation(program,"u_torch"),0.f);
        if(count){
            glUniform4fv(glGetUniformLocation(program,"u_body"),count,bodies);
            glUniform1f(glGetUniformLocation(program,"u_shadow_gain"),get(shadows)*.2f);
        }
    }
    glUseProgram(0);
}
void desktop_begin(float sx,float sy)
{
    desktop_prepare();
    dqgl_upload_upscaled_within(12,2.f);
    ensure_program();
    world=state().program!=0;
    remaster::begin_beams();
    dqgl_set_mark_emissive(world);
    glGetIntegerv(GL_VIEWPORT,screen);
    glPushAttrib(GL_COLOR_BUFFER_BIT);
    glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_TRUE);
    glClearColor(0,0,0,0);
    glClear(GL_COLOR_BUFFER_BIT);
    glPopAttrib();
    const float color[]={.07f,.072f,.085f};
    dqgl_set_haze(1,color,36,86.4f,settings.haze_strength,1/sx,1/sy);
    dqgl_set_time(SDL_GetTicks()*.001f);
    glGetFloatv(GL_PROJECTION_MATRIX,state().projection.back().data());
}
// Sample the same eye-space sources as dqgl's pixel_light for solid voxel parts.
void desktop_sample_lights(const float point[3], const float ship[3], float rgb[3])
{
    const auto &lights=state().pixel_lights;
    for(size_t i=0;i+8<=lights.size();i+=8){
        const auto l=lights.data()+i;
        const auto distance2=[&](const float *p){
            const float x=l[0]-p[0],y=l[1]-p[1],z=l[2]-p[2];
            return x*x+y*y+z*z;
        };
        // Match the hull's exclusion of its own light.
        if(l[3]<=0 || distance2(ship)<1.f)continue;
        const float d2=distance2(point);
        const bool dim=l[3]<=8.f;
        const float d=dim?d2/16.f:std::sqrt(d2);
        if(d>=l[3])continue;
        const float t=d/l[3];
        const float fade=dim?1-t*t*(3-2*t):std::min(1.f,5*(1-t));
        const float strength=fade/(.5f*(d+4+std::sqrt((d-4)*(d-4)+1)));
        for(int c=0;c<3;++c)rgb[c]+=l[c+4]*strength;
    }
}

void desktop_end()
{
    if(world && state().mark_emissive){
        dqgl_set_mark_emissive(0);
        if(settings.glow>0)glow_pass(settings.glow);
    }
    remaster::casters(nullptr,0);
    remaster::lamps.clear();
    world=false;
    glUseProgram(0);
    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    glDisableVertexAttribArray(2);
}
void desktop_draw(GLenum mode,GLint first,GLsizei count)
{
    if(!world){glDrawArrays(mode,first,count);return;}
    auto &s=state();
    glGetFloatv(GL_MODELVIEW_MATRIX,s.modelview.back().data());
    glGetFloatv(GL_TEXTURE_MATRIX,s.texture.back().data());
    glGetFloatv(GL_CURRENT_COLOR,s.current_color.data());
    auto array=[](ClientArray &a, GLenum enable,GLenum ptr, GLenum size, GLenum type, GLenum stride){
        a.enabled=glIsEnabled(enable);
        if (!a.enabled) return;
        void *data{};
        glGetPointerv(ptr,&data);
        a.pointer=data;
        glGetIntegerv(size,&a.size);
        GLint t{}; glGetIntegerv(type,&t); a.type=t;
        glGetIntegerv(stride,&a.stride);
    };
    array(s.vertex,GL_VERTEX_ARRAY,GL_VERTEX_ARRAY_POINTER,GL_VERTEX_ARRAY_SIZE,GL_VERTEX_ARRAY_TYPE,GL_VERTEX_ARRAY_STRIDE);
    array(s.color,GL_COLOR_ARRAY,GL_COLOR_ARRAY_POINTER,GL_COLOR_ARRAY_SIZE,GL_COLOR_ARRAY_TYPE,GL_COLOR_ARRAY_STRIDE);
    array(s.texcoord,GL_TEXTURE_COORD_ARRAY,GL_TEXTURE_COORD_ARRAY_POINTER,GL_TEXTURE_COORD_ARRAY_SIZE,GL_TEXTURE_COORD_ARRAY_TYPE,GL_TEXTURE_COORD_ARRAY_STRIDE);
    s.texture_2d=glIsEnabled(GL_TEXTURE_2D);
    s.alpha_test=glIsEnabled(GL_ALPHA_TEST);
    s.blend=glIsEnabled(GL_BLEND);
    GLint v{};
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&v);s.bound_texture=v;
    glGetIntegerv(GL_BLEND_SRC,&v);s.blend_src=v;
    glGetIntegerv(GL_BLEND_DST,&v);s.blend_dst=v;
    glGetIntegerv(GL_ALPHA_TEST_FUNC,&v);s.alpha_func=v;
    glGetFloatv(GL_ALPHA_TEST_REF,&s.alpha_ref);
    // Native Rebirth may have changed the blend function between draws.
    s.emissive_applied=false;
    glPushAttrib(GL_COLOR_BUFFER_BIT);
    dqgl_DrawArrays(mode,first,count);
    glPopAttrib();
}

// Cockpit illumination and pane shading adapted from dqvr.cpp and
// dqcockpit3d.inc. Fixed-function matrices already include the head turn.
float desktop_opacity();
float desktop_field();
float desktop_opacity(){return opacity;}
float desktop_field(){return shield;}
static void draw_field(bool glass){
    static GLuint program;
    if(!program){
        GLuint v=compile(GL_VERTEX_SHADER,R"(#version 330 compatibility
out vec3 v_pos,v_seat,v_normal;
out float v_kind,v_edge;
uniform float kind;
void main(){
    gl_Position=gl_ModelViewProjectionMatrix*gl_Vertex;
    v_pos=v_seat=gl_Vertex.xyz*vec3(1,1,-1);
    v_normal=gl_Normal*vec3(1,1,-1);
    v_kind=kind;v_edge=1.;
})");
        GLuint f=compile(GL_FRAGMENT_SHADER,R"(#version 330 compatibility

in vec3 v_pos;
in vec3 v_seat;
in vec3 v_normal;
in float v_kind;
in float v_edge;
uniform vec3 u_eye;
uniform float u_time;	// the game's seconds (wrapped)
uniform float u_strength;
uniform float u_since_on;	// seconds since it came together (its flare)
uniform float u_ending;	// 0, or how far through its ending (0..1); coming together, 1 to 0
out vec4 o_color;
float hash(vec3 p)
{
	p = fract(p * 0.3183099 + 0.1);
	p *= 17.0;
	return fract(p.x * p.y * p.z * (p.x + p.y + p.z));
}
float noise(vec3 x)
{
	vec3 i = floor(x);
	vec3 f = fract(x);
	f = f * f * (3.0 - 2.0 * f);
	return mix(mix(mix(hash(i), hash(i + vec3(1.0, 0.0, 0.0)), f.x), mix(hash(i + vec3(0.0, 1.0, 0.0)), hash(i + vec3(1.0, 1.0, 0.0)), f.x), f.y),
		mix(mix(hash(i + vec3(0.0, 0.0, 1.0)), hash(i + vec3(1.0, 0.0, 1.0)), f.x), mix(hash(i + vec3(0.0, 1.0, 1.0)), hash(i + vec3(1.0, 1.0, 1.0)), f.x), f.y), f.z);
}
void main()
{
	vec3 n = normalize(v_normal);
	vec3 v = normalize(v_pos - u_eye);
	float rim = 1.0 - abs(dot(n, v));
	float fres = rim * rim;
	// Veins of energy flowing through it, and slower swells over it.
	vec3 q = v_seat * 7.0;
	float f = sin(q.x * 1.3 + q.z * 0.5 + u_time * 1.9) + sin(q.y * 1.7 - q.x * 0.6 - u_time * 1.4) + sin(q.z * 1.1 + q.y * 0.7 + u_time * 2.3);
	float vein = 1.0 - smoothstep(0.0, 0.35, abs(f));
	float swell = 0.5 + 0.5 * sin(dot(v_seat, vec3(3.1, 4.3, 2.2)) - u_time * 2.6);
	// (Build 125; playtest: the skin "immediately starts blinking", as if
	// running out: its pulse dipped to a tenth.) A gentle breathing now,
	// so only the last 4 s blink (u_strength).
	float pulse = 0.88 + 0.12 * sin(u_time * 5.236);
	bool glass = v_kind > 0.5 && v_kind < 1.5;
	float level = glass ? 0.06 + 0.32 * fres + 0.22 * vein * (0.35 + 0.65 * swell)
		: 0.12 + 0.75 * fres + 0.32 * vein * (0.35 + 0.65 * swell);
	level *= pulse;
	// Come together: a flare.
	level *= 1.0 + 1.3 * exp(-u_since_on * 3.5);
	vec3 colour = mix(vec3(0.30, 0.55, 1.0), vec3(0.85, 0.95, 1.0), clamp(fres * 0.8 + vein * 0.5, 0.0, 1.0));
	// Ending: it breaks up, its edges burning (coming on, the same backwards).
	if (u_ending > 0.0)
	{
		float d = 0.65 * noise(v_seat * 16.0 + vec3(0.0, u_time * 0.5, 0.0)) + 0.35 * noise(v_seat * 47.0);
		float cut = u_ending * 1.1;
		if (d < cut)
			discard;
		float edge = 1.0 - smoothstep(0.0, 0.08, d - cut);
		level = level * (1.0 - 0.5 * u_ending) + 1.5 * edge;
		colour = mix(colour, vec3(1.0), edge);
	}
	// Twinkling points locked to the moving field, with a bright core.
    vec3 cells=v_seat*24.;
    vec3 id=floor(cells);
    float seed=hash(id);
    vec3 centre=.25+.5*vec3(seed,hash(id+11.),hash(id+27.));
    float radius=length(fract(cells)-centre);
    float flicker=pow(max(0.,sin(6.283*seed+u_time*(4.+4.*seed))),5.);
    float sparkle=flicker*(1.-smoothstep(.035,.145,radius));
    sparkle*=1.-smoothstep(.15,.55,u_ending);
    o_color = vec4((colour * clamp(level * u_strength,0.,1.)+
        vec3(.74,.92,1.)*sparkle*u_strength)*v_edge,0.);
}
)");
        program=link(v,f);glDeleteShader(v);glDeleteShader(f);
    }
    glUseProgram(program);
    glUniform1f(glGetUniformLocation(program,"kind"),glass?1:2);
    glUniform1f(glGetUniformLocation(program,"u_time"),field_time);
    glUniform1f(glGetUniformLocation(program,"u_since_on"),field_age);
    glUniform1f(glGetUniformLocation(program,"u_strength"),shield);
    glUniform1f(glGetUniformLocation(program,"u_ending"),field_end);
}
void desktop_cabin(int material,const float *light);
void desktop_cabin(int material,const float *light)
{
    static GLuint prog;
    static float average[]={1.5f,1.5f,1.5f};
    static float inside[3],outside[3];
    if(material<0){glUseProgram(0);return;}
    if(material>=11){draw_field(material==11);return;}
    if(material==0){
        for(int i=0;i<3;++i) average[i]+=(light[i]-average[i])*.01f;
        const float level=std::clamp((average[0]+average[1]+average[2])/3.6f,.35f,1.f);
        for(int i=0;i<3;++i){
            float flash=std::clamp(light[i]/std::max(.3f,average[i]),.7f,1.6f);
            inside[i]=1+(level*flash-1)*.4f;
            outside[i]=std::clamp(light[i]/1.2f,.1f,1.2f);
        }
    }
    if(!prog){
        GLuint v=compile(GL_VERTEX_SHADER,R"(#version 330 compatibility
out vec3 pos,n,c;
flat out vec3 seatEye;
out vec2 uv;
void main(){
    gl_Position=gl_ModelViewProjectionMatrix*gl_Vertex;
    seatEye=gl_ModelViewMatrixInverse[3].xyz*vec3(1,1,-1);
    pos=gl_Vertex.xyz*vec3(1,1,-1);
    n=gl_Normal*vec3(1,1,-1);
    uv=gl_MultiTexCoord0.xy;
    c=gl_Color.rgb;
})");
        GLuint f=compile(GL_FRAGMENT_SHADER,R"(#version 330 compatibility
in vec3 pos,n,c;
flat in vec3 seatEye;
uniform vec4 glassFx; // independent glare, live reflection, wear, time
uniform vec3 events;  // lock lamp, electrical discharge, blast exposure
in vec2 uv;
uniform int mat;
uniform sampler2D albedo;
uniform vec3 light;
uniform float alpha,tint;
uniform vec3 u_light_outside;
const vec3 u_glass_colour=vec3(.46,.55,.64);
#define u_eye seatEye
const float u_scale=1.;
uniform vec3 u_ambient[6];
uniform int u_lights;
uniform vec4 u_light_pos[4];
uniform vec4 u_light_colour[4];
uniform float u_units_per_metre;
uniform float u_shine;
// (Build 110) The dashboard's screens: where they are in the picture (art
// pixels: rectangles, x0 y0 x1 y1, each with how much of the glass it takes
// and over how many pixels its edge fades in; build 113: nine, from four,
// with the shield's ellipse, centre and radii, apart), how strongly their
// glass catches the light (0: not at all), and how bright. The LOCK's face
// (build 113) takes it too, over its place in the atlas (u0 v0 u1 v1).
const int SCREEN_RECTS = 9;
uniform vec4 u_screens[SCREEN_RECTS];
uniform vec2 u_screen_style[SCREEN_RECTS];
uniform vec4 u_screen_oval;
uniform vec4 u_lock_box;
uniform vec2 u_screen_glass;	// the sheen, the glare's streaks

vec3 around(vec3 d)
{
	vec3 d2 = d * d;
	return d2.x * (d.x > 0.0 ? u_ambient[0] : u_ambient[1]) + d2.y * (d.y > 0.0 ? u_ambient[2] : u_ambient[3]) +
		d2.z * (d.z > 0.0 ? u_ambient[4] : u_ambient[5]);
}
// (Build 107; playtest: "the nose of the ship is important visually for
// realism ... metal shine, colored and specular lighting"): the ship's
// outside as plated metal. Lit by the light around it from each side (the
// level's own colours and where they come from), and by the nearby lights
// by Descent's rule (as the walls: colour over distance), each with a
// highlight; and the light around seen in it, more at a slant (Fresnel).
// Build 108 (playtest: "a little too bright and perfectly shiny, can you make
// it a little darker and a tad more gritty/worn, while still responding
// well to lights"; and "the keyed door lights ... does not cause any color
// response on the ship nose"): darker (METAL_DARK); worn: patches about
// 10 cm across duller and a little darker, and a grit about 1 cm across in
// its colour and shine (value noise on the hull's own space, so it stays
// on the hull); broader, weaker highlights and less of the light around
// seen in it; and a keyed door's coloured light (w 8 + how much) turns the
// light around towards its colour, as the walls' (dqgl's pixel_light).
// Build 110 (playtest: "the nose of the ship has good lighting but is too
// gritty and the texture 'swims' a lot as I move. Soften it down quite a
// bit. i don't want to see any swimming ... just do gentle flat texture in
// addition to the specular shine"): the grit is gone. At about a centimetre
// it was finer than a pixel where the nose is seen at a slant, and shader
// noise has no mipmaps: it shimmered with every movement of the head, in
// the colour and, worse, in the highlights' strength. The ship's own
// texture (mipmapped) is its surface now, with only a broad, faint wear
// (patches about half a metre across, WEAR_SIZE) in its gloss; the
// highlights a little broader (a smooth surface's), so they glide.
const float METAL_DARK = 0.8;
const float WEAR_SIZE = 2.0;	// (in the hull's space: 1 / metres)
// Build 111 (playtest: "now the ship nose looks good in terms of surface and
// lighting but it lacks texture, can you put some very gentle
// speckled/gritty texture - just a tiny bit ... But the lighting response is
// very cool so keep it"): a gentle speckle in the colour only (the gloss and
// highlights as they are: their grit was what shimmered), at two sizes
// (SPECKLE_FINE and SPECKLE_COARSE cells a metre: about 7 mm and 2.5 cm),
// each faded out where its cells come to under a few pixels (from the
// pixel's own footprint, fwidth: shader noise has no mipmaps), so it never
// swims: closer, and seen face on, it shows; at a slant it gives way to the
// ship's own (mipmapped) texture.
// Build 113 (playtest: "a tiny bit more texture on the nose of the ship as
// it still looks a tad too clean"): a little stronger (0.075 and 0.055,
// from 0.06 and 0.04), and a third size between them (SPECKLE_MEDIUM, about
// 1.1 cm), which still shows a little farther off than the fine one does.
// Build 115 (playtest: "even a bit more texture to the nose"): stronger
// again (0.1, 0.075, 0.075), the broad wear's mottling 0.1 (from 0.06), and
// the speckle in the shine too (SPECKLE_GLOSS: its highlight a little
// broken up, as on a worn painted surface).
const float SPECKLE_FINE = 150.0, SPECKLE_MEDIUM = 90.0, SPECKLE_COARSE = 40.0;
const float SPECKLE_FINE_AMOUNT = 0.1, SPECKLE_MEDIUM_AMOUNT = 0.075, SPECKLE_COARSE_AMOUNT = 0.075;
const float WEAR_MOTTLE = 0.1, SPECKLE_GLOSS = 1.5;
float grit_hash(vec3 p)
{
	p = fract(p * 0.3183099 + 0.1);
	p *= 17.0;
	return fract(p.x * p.y * p.z * (p.x + p.y + p.z));
}
float grit_noise(vec3 x)
{
	vec3 i = floor(x), f = fract(x);
	f = f * f * (3.0 - 2.0 * f);
	return mix(mix(mix(grit_hash(i), grit_hash(i + vec3(1.0, 0.0, 0.0)), f.x),
			mix(grit_hash(i + vec3(0.0, 1.0, 0.0)), grit_hash(i + vec3(1.0, 1.0, 0.0)), f.x), f.y),
		mix(mix(grit_hash(i + vec3(0.0, 0.0, 1.0)), grit_hash(i + vec3(1.0, 0.0, 1.0)), f.x),
			mix(grit_hash(i + vec3(0.0, 1.0, 1.0)), grit_hash(i + vec3(1.0, 1.0, 1.0)), f.x), f.y), f.z);
}
vec3 metal(vec3 n, vec3 base)
{
	vec3 view = normalize(u_eye - pos);
	vec3 q = pos / max(u_scale, 1e-3);
	float worn = smoothstep(0.3, 0.9, grit_noise(q * WEAR_SIZE));
	vec3 albedo = base * METAL_DARK * (1.0 - WEAR_MOTTLE * worn);
	// (Build 111) The speckle, each size faded as its cells near a pixel.
	vec3 fw = fwidth(q);
	float pixel = max(max(fw.x, fw.y), fw.z);	// (metres a pixel spans here)
	float fine = 1.0 - smoothstep(0.15, 0.4, pixel * SPECKLE_FINE);
	float medium = 1.0 - smoothstep(0.15, 0.4, pixel * SPECKLE_MEDIUM);
	float coarse = 1.0 - smoothstep(0.15, 0.4, pixel * SPECKLE_COARSE);
	float speckle = 0.0;
	if (fine > 0.0)
		speckle += SPECKLE_FINE_AMOUNT * fine * (2.0 * grit_noise(q * SPECKLE_FINE + vec3(3.1, 7.7, 1.3)) - 1.0);
	if (medium > 0.0)
		speckle += SPECKLE_MEDIUM_AMOUNT * medium * (2.0 * grit_noise(q * SPECKLE_MEDIUM + vec3(8.3, 4.6, 2.9)) - 1.0);
	if (coarse > 0.0)
		speckle += SPECKLE_COARSE_AMOUNT * coarse * (2.0 * grit_noise(q * SPECKLE_COARSE + vec3(5.9, 2.2, 8.4)) - 1.0);
	albedo *= 1.0 + speckle;
	float gloss = mix(0.95, 0.65, worn) * clamp(1.0 + SPECKLE_GLOSS * speckle, 0.5, 1.5);
	float power = mix(20.0, 14.0, worn);
	vec3 tint = vec3(1.0);
	vec3 lit_sum = vec3(0.0);
	vec3 shine = vec3(0.0);
	for (int i = 0; i < 4; ++i)
	{
		if (i >= u_lights)
			break;
		vec3 to = u_light_pos[i].xyz - pos;
		float dm = max(length(to), 1e-4);
		vec3 l = to / dm;
		float d = dm * u_units_per_metre, reach = u_light_pos[i].w, fade;
		float w = u_light_colour[i].w, amount = 0.0;
		if (w > 7.5)
		{
			amount = w - 8.0;
			w = 0.0;
		}
		if (w > 1.5)
		{
			d = (0.25 * d) * (0.25 * d);
			fade = 1.0 - smoothstep(0.0, reach, d);
		}
		else
			fade = clamp((reach - d) / (0.2 * reach), 0.0, 1.0);
		float near = 0.5 * (d + 4.0 + sqrt((d - 4.0) * (d - 4.0) + 1.0));
		vec3 lit = u_light_colour[i].rgb * (fade / near);
		if (amount > 0.0)
		{
			vec3 c = u_light_colour[i].rgb;
			c /= max(max(c.r, c.g), max(c.b, 1e-3));
			tint *= mix(vec3(1.0), c, min(amount * 4.0 * fade / near, 0.6));
		}
		float c = dot(n, l);
		lit_sum += lit * max(0.25 + 0.75 * c, 0.0);
		shine += lit * pow(max(dot(n, normalize(l + view)), 0.0), power) * step(0.0, c);
	}
	float facing = max(dot(n, view), 0.0);
	float fresnel = 0.04 + 0.96 * pow(1.0 - facing, 5.0);
	vec3 seen = around(reflect(-view, n)) * tint;
	vec3 diffuse = 0.75 * around(n) * tint + lit_sum;
	vec3 tinted = mix(vec3(1.0), albedo * 1.6, 0.55);	// metal: its highlights take some of its colour
	return albedo * diffuse + u_shine * gloss * tinted * (1.0 * shine + 0.22 * fresnel * seen);
}
// (Build 110; playtest: "is there a light graphical effect we can add for
// further realism, such as glare off of the two screens, middle screen and
// the energy indicators? Not too crazy but just subtle effect that makes it
// feel more like a screen vs the dashboard") Their glass: a faint sheen of
// the canopy above, stronger at a slant (Fresnel), and two soft streaks of
// light reflected in it that slide across as the head moves (where the eye's
// ray, mirrored by the glass, points: the canopy's bright panes between its
// struts); in the windshield's colour, as bright as the light outside.
// Build 111 (playtest: "i basically don't see much glare on the dashboard
// screens. Make it significantly stronger, especially on the main screens
// and center screen"): about three times as strong; the streaks a repeating
// pattern across the mirrored ray's direction (build 110's two fell on a
// screen only from some places of the head), so each screen shows one or
// two wherever the head is; the energy bars at 0.55 of the others;
// lighter (half way to white) and never under SCREEN_FLOOR of full light
// (the cabin's own light in the glass when the mine outside is dark).
// Build 113 (playtest: the energy and shield numbers, the LOCK and the key
// lights had none): those too, each rectangle with its own share and edge.
const float SCREEN_FLOOR = 0.4;
float screen_mask(vec2 a)
{
	float m = 0.0;
	for (int i = 0; i < SCREEN_RECTS; ++i)
	{
		vec2 inside = min(a - u_screens[i].xy, u_screens[i].zw - a);
		m = max(m, smoothstep(0.0, u_screen_style[i].y, min(inside.x, inside.y)) * u_screen_style[i].x);
	}
	m = max(m, 1.0 - smoothstep(0.85, 1.0, length((a - u_screen_oval.xy) / u_screen_oval.zw)));
	return m;
}
float lock_mask()
{
	vec2 q = (uv - u_lock_box.xy) / max(u_lock_box.zw - u_lock_box.xy, vec2(1e-4));
	vec2 e = min(q, 1.0 - q);
	return smoothstep(0.0, 0.06, min(e.x, e.y));
}
// (Build 117; playtest: the LOCK screen "does not seem to have glare") The
// glass is strongest where its reflection looks up at the canopy (up): the
// dashboard's screens face up and back, so they do; the LOCK's face stands
// on the left wall facing right, below the eye, so its reflection looks
// down and it had about a third as much (too little to see). up_least: the
// LOCK's taken as if its reflection looked up (1), the others' as before (0).
// (Build 118) And the LOCK's glass LOCK_GLASS times as strong as the
// others' (playtest: "add even more glare on the lock screen specifically").
// Only on its face (mode 8): build 118 also put glass on the projected art
// round it (CP_Live_Lock's other part, the panel above and around the
// face), which washed that panel out (playtest: "the texture on the panel
// above and around it got messed up"); build 119 leaves the panel as it was.
const float LOCK_GLASS = 1.8;
vec3 screen_glass(vec3 n, float m, float up_least)
{
	vec3 v = normalize(pos - u_eye);
	vec3 r = reflect(v, n);
	float slant = pow(1.0 - abs(dot(n, v)), 2.0);
	float up = max(smoothstep(-0.2, 0.6, r.y), up_least);
	float streaks = pow(0.5 + 0.5 * sin(r.x * 16.0 + r.y * 5.0 + 1.3), 8.0)
		+ 0.5 * pow(0.5 + 0.5 * sin(r.x * 9.0 - r.y * 4.0 + 0.4), 12.0);
	float a = m * (u_screen_glass.x * (0.4 + 0.6 * slant) * (0.4 + 0.6 * up) + u_screen_glass.y * streaks * (0.3 + 0.7 * up));
	return mix(u_glass_colour, vec3(1.0), 0.5) * max(u_light_outside, vec3(SCREEN_FLOOR)) * min(a, 0.35);
}

float paneHash(vec2 p){
    vec3 p3=fract(p.xyx*vec3(.1031,.1030,.0973));
    p3+=dot(p3,p3.yzx+33.33);
    return fract((p3.x+p3.y)*p3.z);
}
// Intersect the reflected eye ray with the sloped dashboard, then project
// the intersection into the live 320x200 gauge artwork.
vec3 dashboard(vec3 ray){
    float slope=ray.z-.4*ray.y;
    if(slope<.04)return vec3(0);
    float t=(.73-pos.z+.4*pos.y)/slope;
    vec3 q=pos+ray*t;
    vec2 st=vec2(.5,1.-66.5625/200.)+vec2(142./320.,142./240.)*(q.xy-vec2(0,.025))/max(.15,q.z+.075);
    vec2 art=vec2(st.x*320.,(1.-st.y)*200.);
    if(t<=0.||t>1.6||art.y<126.||art.y>198.||abs(st.x-.5)>.39)return vec3(0);
    vec2 b=vec2(.0013,.0019);
    vec3 tex=(texture(albedo,st+b).rgb+texture(albedo,st-b).rgb+
        texture(albedo,st+b*vec2(1,-1)).rgb+texture(albedo,st+b*vec2(-1,1)).rgb)*.25;
    return tex*(.16+.84*screen_mask(art))*(1.-smoothstep(.7,1.6,t));
}
float wearMask(vec2 p){
    vec2 cell=p*115.,id=floor(cell);
    float h=paneHash(id);
    vec2 dotpos=fract(cell)-(.18+.64*vec2(h,paneHash(id+5.)));
    float dust=step(.93,h)*(1.-smoothstep(.025,.11,length(dotpos)));
    vec2 grid=p*9.;
    float k=paneHash(floor(grid)+7.);
    vec2 local=fract(grid)-.5;
    float angle=k*35.;
    vec2 tangent=vec2(cos(angle),sin(angle));
    float along=dot(local,tangent);
    float across=dot(local,vec2(-tangent.y,tangent.x))+.23*along*along;
    float line=(1.-smoothstep(.001,.008,abs(across)))*(1.-smoothstep(.06,.32,abs(along)));
    return dust+.62*step(.81,k)*line;
}
float boltNoise(float s,float seed){
    return mix(paneHash(vec2(floor(s),seed)),paneHash(vec2(floor(s)+1.,seed)),fract(s))-.5;
}
float arc(vec2 p,float seed){
    float x=p.x;
    float path=.095*boltNoise(x*17.,seed)+.036*boltNoise(x*58.,seed)+.012*boltNoise(x*140.,seed);
    float dist=abs(p.y-path);
    float branch=abs(p.y-path*.65-(x-.10)*.47-.018*boltNoise(x*70.,seed+1.));
    if(x>.1 && x<.235)dist=min(dist,branch*1.6);
    return (1.-smoothstep(.18,.37,x))*smoothstep(-.02,.04,x)*
        (.8*(1.-smoothstep(.0008,.003,dist))+.26*(1.-smoothstep(.001,.016,dist)));
}
out vec4 result;
void main(){
    if(mat<5||mat>=8){
        vec3 base=(mat==0||mat==10) ? c : c*texture(albedo,uv).rgb;
        vec3 face=normalize(n);
        if(dot(face,pos)>0.) face=-face;
        vec3 rgb=base*light;
        if(mat==4||mat>=8) rgb=metal(face,base);
        if(mat==1){
            vec2 art=vec2(uv.x*320.,(1.-uv.y)*200.);
            // As in the Quest clean_bays pass, cover painted hardware beneath
            // the modeled LOCK, slider and canopy handle. Keep live lamps clear.
            float edge=min(art.x,320.-art.x);
            float bay=(1.-smoothstep(36.,43.,edge))*smoothstep(126.,131.,art.y);
            float brow=smoothstep(-.385,-.330,pos.y);
            float lip=(1.-smoothstep(.397,.482,pos.z))*exp(-.5*pow(abs(pos.y+.407)/.012,2.));
            vec3 paint=mix(vec3(43,46,51)+25.*lip,vec3(25,29,33),brow);
            paint+=3.8*(paneHash(floor(art))-.5);
            rgb=mix(rgb,light*paint/255.,bay);
            rgb+=screen_glass(face,screen_mask(art),0.);
        }
        if(mat==2 && pos.x<-.47 && pos.y<-.42 && pos.z>.33 && pos.z<.44){
            float mask=lock_mask();
            rgb+=screen_glass(face,mask,1.)*LOCK_GLASS;
            float glyph=smoothstep(.08,.22,texture(albedo,uv).r);
            rgb=mix(rgb,vec3(1.,.18,.025),events.x*mask*glyph);
            rgb+=events.x*mask*vec3(.26,.021,.004);
        }
        // Warm reflected flash on the trim and padding. Keep gauges legible.
        rgb+=events.z*vec3(1.,.48,.16)*(.12+base)*(.35+.65*abs(face.z))*(mat==1?.24:1.);
        result=vec4(rgb,alpha);return;
    }
    vec3 normal=normalize(n);
    float grazing=pow(max(0.,1.-abs(dot(normal,normalize(pos)))),3.);
    if(mat==6){
        result=vec4(mix(vec3(1),vec3(.55,.523,.82)*(1.-.3*grazing),alpha*min(tint,1.)),1);return;
    }
    float side=smoothstep(.55,.85,abs(normal.x));
    float d=pos.y+.55*mix(pos.x,.10-pos.z,side);
    bool rear=mat==7;
    vec2 k=rear ? (d-vec2(.02,-.09))/vec2(.05,.025) : (d-vec2(.03,-.14))/vec2(.07,.035);
    float sheen=dot(exp(-k*k),vec2(1,.5));
    float a=(rear?.0135:.0399)*(1.+.94*grazing)*tint+.0314*sheen*(rear?1.6:1.)*glassFx.x;
    vec3 colour=(rear?vec3(.60,.58,.90):u_glass_colour)*light*a;
    vec3 viewRay=normalize(pos-seatEye);
    vec3 reflected=reflect(viewRay,normal);
    if(glassFx.y>0. && !rear)
        colour+=dashboard(reflected)*glassFx.y*(.23+.14*grazing)*vec3(.80,.94,1.);
    vec2 pane=vec2(mix(pos.x,pos.z,side),pos.y);
    float glint=events.z;
    for(int j=0;j<u_lights;++j){
        vec3 delta=u_light_pos[j].xyz-pos;
        float reach=1./(1.+.12*dot(delta,delta));
        glint+=reach*max(0.,dot(normalize(delta),viewRay))*.45;
    }
    float ambientLight=dot(u_light_outside,vec3(.30,.59,.11));
    if(glassFx.z>0.)colour+=vec3(.78,.89,1.)*wearMask(pane)*glassFx.z*
        min(.5,.024+ambientLight*.10+glint*.34+.07*sheen);
    colour+=vec3(.15,.068,.018)*events.z*(.25+sheen+grazing);
    if(events.y>.002 && !rear){
        float seed=floor(glassFx.w*19.);
        vec2 p=vec2(.39-abs(pos.x),pos.y-.12*(paneHash(vec2(seed,1.))-.5));
        float lines=arc(p,seed+sign(pos.x)*34.)+.72*arc(vec2(pos.y+.31,pos.x-.18),seed+3.);
        colour+=vec3(.26,.72,1.)*events.y*lines;
    }
    result=vec4(colour*alpha,a*alpha);
})");
        prog=link(v,f);glDeleteShader(v);glDeleteShader(f);
    }
    glUseProgram(prog);
    auto loc=[&](const char *name){return glGetUniformLocation(prog,name);};
    glUniform1i(loc("mat"),material);
    if(material==0){
        static constexpr float SCREENS[9][4] = {
			{70, 131, 134, 139}, {190, 131, 254, 139},	// the energy bars
			{63, 151, 120, 194}, {203, 151, 264, 194},	// the weapon screens
			{155, 131, 172, 139}, {155, 144, 172, 151},	// the energy and shield numbers
			{45, 152, 56, 159}, {44, 162, 55, 169}, {43, 172, 54, 179},	// the blue, gold and red keys
		};
		static constexpr float STYLE[9][2] = {	// how much of the glass, its edge (pixels)
			{0.55f, 2}, {0.55f, 2}, {1, 2}, {1, 2}, {1, 1}, {1, 1}, {0.8f, 1}, {0.8f, 1}, {0.8f, 1},
		};
		
        glUniform4fv(loc("u_screens"),9,&SCREENS[0][0]);
        glUniform2fv(loc("u_screen_style"),9,&STYLE[0][0]);
        glUniform4f(loc("u_screen_oval"),163,178,25,13);
        glUniform2f(loc("u_screen_glass"),.08778f*settings.screen_glare,.157f*settings.screen_glare);
        glUniform3fv(loc("u_light_outside"),1,outside);
        glUniform4f(loc("u_lock_box"),.7597656f,.8183594f,.9902344f,.9316406f);
        glUniform4f(loc("glassFx"),remaster::get(remaster::glare)*.2f,
            remaster::get(remaster::reflections)*.2f,remaster::get(remaster::wear)*.2f,field_time);
        const float events[]={cockpit_feed::lock_lamp,cockpit_feed::discharge*remaster::get(remaster::arcs)*.2f,
            cockpit_feed::illumination*remaster::get(remaster::flashes)*.2f};
        glUniform3fv(loc("events"),1,events);
        glUniform1f(loc("alpha"),opacity);
        glUniform1f(loc("tint"),settings.glass_tint/.0399f);
        glUniform1f(loc("u_shine"),settings.shine);
        glUniform1f(loc("u_units_per_metre"),settings.units_per_meter);
        float cube[18];
        for(int i=0;i<18;++i)cube[i]=amb[i]*outside[i%3];
        glUniform3fv(loc("u_ambient"),6,cube);
        float rank[4]{},positions[16]{},colours[16]{};
        int count=0;
        const auto &lights=state().pixel_lights;
        for(size_t i=0;i+8<=lights.size();i+=8){
            const auto l=lights.data()+i;
            const float score=(l[4]+l[5]+l[6])/(1+l[0]*l[0]+l[1]*l[1]+l[2]*l[2]);
            const int slot=std::min_element(rank,rank+4)-rank;
            if(score<=rank[slot]) continue;
            if(!rank[slot])++count;
            rank[slot]=score;
            float w[3];
            for(int j=0;j<3;++j)w[j]=l[0]*head_rows[j]+l[1]*head_rows[j+3]-l[2]*head_rows[j+6];
            for(int j=0;j<3;++j){
                const auto a=ship_matrix+j*3;
                positions[4*slot+j]=(a[0]*w[0]+a[1]*w[1]+a[2]*w[2])/settings.units_per_meter;
            }
            positions[4*slot+3]=l[3];
            std::copy_n(l+4,4,colours+4*slot);
        }
        glUniform1i(loc("u_lights"),count);
        glUniform4fv(loc("u_light_pos"),4,positions);
        glUniform4fv(loc("u_light_colour"),4,colours);
    }
    glUniform3fv(glGetUniformLocation(prog,"light"),1,material==4?outside:inside);
}

extern "C" {
void dqvr_model_picture_begin(float scale_x, float scale_y, float distance)
{
	static constexpr GLfloat none[3] = {0, 0, 0};
	dqgl_set_haze(0, none, 0, 0, 0, scale_x, scale_y);	// (no haze; the view's scale, for the lights)
	desktop_prepare(); ensure_program(); world=state().program!=0; glGetFloatv(GL_PROJECTION_MATRIX,state().projection.back().data());
    const float d = std::max(distance, 0.1f);
	// GL's eye space (z backwards), the model's middle at (0, 0, -d): each
	// light's place, reach, colour and how much it shows relief (as
	// lighting.cpp's add()). Reaching eight times as far as the model is: no
	// falloff to speak of across it.
	const GLfloat lights[2 * 8] = {
		-0.9f * d, 0.8f * d, -0.35f * d, 8 * d, 0.80f, 0.76f, 0.70f, 1,	// key: warm white
		0.8f * d, 0.3f * d, -1.8f * d, 8 * d, 0.30f, 0.36f, 0.48f, 1,	// rim: cool
	};
	dqgl_set_pixel_lights(2, lights);
	dqgl_set_pixel_light_exclusion(0, 0, 0, 0);
	dqgl_set_pixel_lighting(1);
}

void dqvr_model_picture_end(void)
{
	static constexpr GLfloat none[3] = {0, 0, 0};
	desktop_end();dqgl_set_pixel_lighting(0);
	dqgl_set_pixel_lights(0, nullptr);
	dqgl_set_haze(0, none, 0, 0, 0, 1, 1);
}


}

