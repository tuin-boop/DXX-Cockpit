static void draw_guided_display()
{
    using namespace instrument;
    static GLuint icon;
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_TEXTURE_2D);glDisable(GL_BLEND);glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);glDisable(GL_ALPHA_TEST);
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();glOrtho(0,320,200,0,-1,1);
    glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
    glBegin(GL_QUADS);
    color(0x030f12);rect(203,151,61,43);
    color(0x0d393e);rect(224,154,.25f,36);rect(227,164,32,.25f);
    color(0x84ffcc);hud_text(243,155,33,7,"GUIDED");
    color(0x66c6cd);hud_text(243,165,33,6,"MISSILE");hud_text(243,185,33,5.5f,"7  SWITCH");
    char count[10];
    std::snprintf(count,sizeof(count),"%02d",wire::ammo);
    color(0xffbf55);hud_text(234,174,15,9,count);
    for(int i=0;i<wire::capacity;++i){
        color(i<wire::ammo?0x89ffe6:0x224243);rect(244+(i%5)*3,174+(i/5)*5,2,4);
    }
    glEnd();
    if(!icon || !glIsTexture(icon)){
        static const unsigned char png[]={
#include "guided_png.inc"
        };
        auto *source=IMG_Load_RW(SDL_RWFromConstMem(png,sizeof(png)),1);
        if(source){
            auto *rgba=SDL_ConvertSurfaceFormat(source,SDL_PIXELFORMAT_RGBA32,0);
            SDL_FreeSurface(source);
            if(rgba){
                glGenTextures(1,&icon);glBindTexture(GL_TEXTURE_2D,icon);
                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
                glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
                glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,rgba->w,rgba->h,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba->pixels);
                SDL_FreeSurface(rgba);
            }
        }
    }
    if(icon){
        glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,icon);
        color(0xffffff);glBegin(GL_QUADS);
        glTexCoord2f(0,0);glVertex2f(204,151);glTexCoord2f(1,0);glVertex2f(223,151);
        glTexCoord2f(1,1);glVertex2f(223,193);glTexCoord2f(0,1);glVertex2f(204,193);
        glEnd();
    }
    glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);glPopAttrib();
}
