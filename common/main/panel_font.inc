// Shared by cockpit instruments and the robot archive.
namespace instrument {
    auto color=[](unsigned rgb){glColor3ub(rgb>>16,rgb>>8,rgb);};
    auto rect=[](float x,float y,float w,float h){
        glVertex2f(x,y);glVertex2f(x+w,y);glVertex2f(x+w,y+h);glVertex2f(x,y+h);
    };
    // Render the live HUD font in panel coordinates inside the current quad batch.
    static void hud_text(float cx,float y,float max_width,float height,const char *text,float align=.5f)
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
        float x=cx-total*sx*align;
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
