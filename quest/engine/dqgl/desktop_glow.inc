// Glow shader pair from dqvr.cpp, targeting desktop GLSL.
const char *const glow_vs = R"(#version 330 compatibility
layout(location = 0) in vec2 a_pos;
out vec2 v_uv;
void main()
{
	v_uv = a_pos * 0.5 + 0.5;
	gl_Position = vec4(a_pos, 0.0, 1.0);
}
)";

const char *const glow_fs = R"(#version 330 compatibility
precision mediump float;
in vec2 v_uv;
uniform int u_mode;	// 0 gather the bright pixels, 1 blur along u_texel, 2 shrink, 3 add to the view
uniform mat3 u_view;	// mode 3: where the view's directions were when the halos were made
uniform vec4 u_tan;	// mode 3: the eye's view, as tangents: left, right, down, up (left = right: as it is)
uniform sampler2D u_src;
uniform sampler2D u_src2;	// modes 0 and 3: the tight halo (added this frame, or to add)
uniform sampler2D u_src3;	// modes 0 and 3: the wide halo
uniform bool u_undo;	// mode 0: take this frame's halos back out of the eye image
uniform float u_split;	// mode 0: they were added left of this (the image's width as 1)
uniform float u_glass;	// mode 0: how much the cockpit's glass lets through (1: none)
uniform vec3 u_milk;	// mode 0: what the glass adds (its haze; 0: none)
uniform vec2 u_texel;	// modes 0, 2: a texel of the source; mode 1: the blur's step
uniform vec4 u_weights;	// mode 3: the tight halo, the wide one, overall, the soft cap
uniform vec2 u_threshold;	// brightness where what gives off light starts to glow, and glows fully
uniform int u_space;	// mode 0, the eye image: 0 linear as stored (blended as stored), 1 sRGB read as linear, 2 sRGB read as stored
out vec4 o_color;
// The halos as added at this point of the view (mode 3's colour): from the
// frame before, where this direction was then. (The gathering works them
// out once a pixel: worked out in each of its four reads, Mesa found no
// halos at all; two reads worked. Cause not found; t17 checks it.)
vec3 halo(vec2 at, mat3 view, vec4 tangents, vec4 weights)
{
	vec2 uv = at;
	if (tangents.y > tangents.x)
	{
		vec3 p = view * vec3(mix(tangents.x, tangents.y, at.x), mix(tangents.z, tangents.w, at.y), 1.0);
		if (p.z <= 0.0)
			return vec3(0.0);
		uv = (p.xy / p.z - tangents.xz) / (tangents.yw - tangents.xz);
	}
	// Capped softly (the halos rise as before when faint, and level off
	// towards the cap). Read at level 0 (the halos have no other): this
	// runs inside branches that differ between neighbouring pixels, where
	// texture()'s level isn't defined.
	vec3 g = (textureLod(u_src2, uv, 0.0).rgb * weights.x + textureLod(u_src3, uv, 0.0).rgb * weights.y) * (2.0 * weights.z);
	return weights.w * (1.0 - exp(-g / weights.w));
}
vec3 to_linear(vec3 c)
{
	return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), step(0.04045, c));
}
vec3 to_stored(vec3 c)
{
	return mix(c * 12.92, 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055, step(0.0031308, c));
}
vec3 bright(vec4 c, vec3 h)
{
	// The world as it was under the glass and the halos: in the space the
	// eye is blended in (linear for an sRGB image), the glass's haze and
	// tint taken off, then the halo h (added as a screen: x = w + h (1 - w)).
	vec3 world = u_space == 2 ? to_linear(c.rgb) : c.rgb;
	world = clamp((max(world - u_milk, 0.0) / u_glass - h) / (1.0 - h), 0.0, 1.0);
	vec3 rgb = u_space == 1 ? pow(world, vec3(1.0 / 2.2)) : u_space == 2 ? to_stored(world) : world;
	// Brightness: between luminance (white and yellow lights) and the
	// strongest channel (so red and blue lights count too).
	float b = 0.5 * (dot(rgb, vec3(0.299, 0.587, 0.114)) + max(rgb.r, max(rgb.g, rgb.b)));
	// Only what gives off light glows (alpha: how strongly; walls up to 0.8
	// for full strength, sprites up to 1 for twice that, see dqgl).
	float strength = mix(c.a * 1.25, 2.0, smoothstep(0.82, 0.92, c.a));
	return rgb * (strength * smoothstep(u_threshold.x, u_threshold.y, b));
}
vec3 four(vec2 o)
{
	// Four filtered reads cover the 4x4 texels under this pixel.
	return texture(u_src, v_uv + vec2(-o.x, -o.y)).rgb + texture(u_src, v_uv + vec2(o.x, -o.y)).rgb +
		texture(u_src, v_uv + vec2(-o.x, o.y)).rgb + texture(u_src, v_uv + vec2(o.x, o.y)).rgb;
}
void main()
{
	if (u_mode == 0)
	{
		vec2 o = u_texel;
		// This frame's halos, taken back out: as added at this pixel's
		// middle (they change little over its four reads: a quarter of a
		// pixel of theirs).
		vec3 h = u_undo && v_uv.x < u_split ? halo(v_uv, u_view, u_tan, u_weights) : vec3(0.0);
		vec3 s = bright(texture(u_src, v_uv + vec2(-o.x, -o.y)), h) + bright(texture(u_src, v_uv + vec2(o.x, -o.y)), h) +
			bright(texture(u_src, v_uv + vec2(-o.x, o.y)), h) + bright(texture(u_src, v_uv + vec2(o.x, o.y)), h);
		// At half scale: sprites can reach 2, and the images hold up to 1.
		o_color = vec4(s * 0.125, 1.0);
	}
	else if (u_mode == 1)
	{
		// Nine-tap Gaussian, in five filtered reads.
		vec3 s = texture(u_src, v_uv).rgb * 0.2270270;
		s += (texture(u_src, v_uv + u_texel * 1.3846154).rgb + texture(u_src, v_uv - u_texel * 1.3846154).rgb) * 0.3162162;
		s += (texture(u_src, v_uv + u_texel * 3.2307692).rgb + texture(u_src, v_uv - u_texel * 3.2307692).rgb) * 0.0702703;
		o_color = vec4(s, 1.0);
	}
	else if (u_mode == 2)
		o_color = vec4(four(u_texel) * 0.25, 1.0);
	else
		// Added as a screen (glow_add's blending).
		o_color = vec4(halo(v_uv, u_view, u_tan, u_weights), 0.0);
}
)";


// Desktop: the single back buffer replaces the pair of OpenXR eye images.
// Produce both halo sizes from this frame, before drawing the cabin or UI.
GLint screen[4]{};
void glow_pass(float gain)
{
    static GLuint shader, fbo, tex[5];
    static int w,h;
    const int width=screen[2],height=screen[3];
    if(width<16 || height<16) return;
    if(!shader || !glIsTexture(tex[0])){
        const auto v=compile(GL_VERTEX_SHADER,glow_vs), f=compile(GL_FRAGMENT_SHADER,glow_fs);
        shader=link(v,f);
        glDeleteShader(v);glDeleteShader(f);
        if(!shader)return;
        glGenFramebuffers(1,&fbo);
        glGenTextures(5,tex);
        w=h=0;
    }
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    glActiveTexture(GL_TEXTURE0);
    if(w!=width || h!=height){
        w=width; h=height;
        for(int i=0;i<5;++i){
            const int d=i==0?1:i<3?4:16;
            glBindTexture(GL_TEXTURE_2D,tex[i]);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w/d,h/d,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        }
    }
    glBindTexture(GL_TEXTURE_2D,tex[0]);
    glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,screen[0],screen[1],w,h);
    glUseProgram(shader);
    glDisableVertexAttribArray(1);glDisableVertexAttribArray(2);
    static constexpr float quad[]={-1,-1,1,-1,-1,1,1,1};
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,quad);
    auto loc=[](const char *n){return glGetUniformLocation(shader,n);};
    glUniform1i(loc("u_src"),0);
    glUniform1i(loc("u_src2"),1);
    glUniform1i(loc("u_src3"),2);
    glUniform1f(loc("u_glass"),1.f);
    glUniform2f(loc("u_threshold"),.45f,.8f);
    glUniform4f(loc("u_weights"),.22f,2.1f,gain,.5f);
    glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    auto pass=[&](int mode,int from,int to,float dx,float dy){
        const int d=to<3?4:16;
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex[to],0);
        glViewport(0,0,w/d,h/d);
        glBindTexture(GL_TEXTURE_2D,tex[from]);
        glUniform1i(loc("u_mode"),mode);
        glUniform2f(loc("u_texel"),dx,dy);
        glDrawArrays(GL_TRIANGLE_STRIP,0,4);
    };
    pass(0,0,1,1.f/w,1.f/h);
    pass(1,1,2,4.f/w,0);
    pass(1,2,1,0,4.f/h);
    pass(2,1,3,4.f/w,4.f/h);
    pass(1,3,4,16.f/w,0);
    pass(1,4,3,0,16.f/h);
    glBindFramebuffer(GL_FRAMEBUFFER,0);
    glViewport(screen[0],screen[1],w,h);
    glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,tex[1]);
    glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_2D,tex[3]);
    glActiveTexture(GL_TEXTURE0);
    glUniform1i(loc("u_mode"),3);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE_MINUS_DST_COLOR,GL_ONE);
    glDrawArrays(GL_TRIANGLE_STRIP,0,4);
    glPopAttrib();
}
