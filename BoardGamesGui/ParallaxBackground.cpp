#include "GuiApp.h"

#include <cmath>

namespace boardgui {
namespace { unsigned int withAlpha(unsigned int c,unsigned char a) { return (c&0x00FFFFFFu)|(static_cast<unsigned int>(a)<<24); } }
void ParallaxBackground::drawBase(Renderer& r,float width,float height,bool dark) const {
    auto& g=r.graphics();
    g.FillRectangle(&Renderer::cachedBrush(dark?0xFF101725:0xFFF4F7FF),0.0f,0.0f,width,height);
}
void ParallaxBackground::drawGlow(Renderer& r,float width,float height,float mouseX,float mouseY,unsigned int accent,bool dark) const {
    auto& g=r.graphics();
    const float px=(mouseX-width*.5f)/std::max(1.0f,width),py=(mouseY-height*.5f)/std::max(1.0f,height);
    const float glowX=width*.70f+px*42.0f,glowY=height*.48f+py*36.0f;
    // Thin alpha steps approximate a radial gradient without a hard ellipse edge.
    for(int ring=23;ring>=0;--ring) {
        const float radius=height*(.055f+ring*.021f);
        const unsigned char opacity=(unsigned char)(dark?2:2);
        g.FillEllipse(&Renderer::cachedBrush(withAlpha(accent,opacity)),glowX-radius,glowY-radius,radius*2,radius*2);
    }
    const float spotlight=std::max(0.0f,1.0f-std::hypot(mouseX-width*.5f,mouseY-height*.5f)/std::max(width,height));
    if(spotlight>.02f) {
        const float radius=height*(.10f+spotlight*.13f);
        for(int i=14;i>=0;--i) {
            const float r0=radius*(.12f+i*.061f);
            const unsigned char a=(unsigned char)(dark?1:1);
            g.FillEllipse(&Renderer::cachedBrush(withAlpha(dark?0xFFAAC5F2:0xFF5376AF,a)),mouseX-r0,mouseY-r0,r0*2,r0*2);
        }
    }
}
void ParallaxBackground::drawShapes(Renderer& r,float width,float height,float time,float mouseX,float mouseY,unsigned int accent,bool dark) const {

    auto& g=r.graphics();
    const float px=(mouseX-width*.5f)/std::max(1.0f,width),py=(mouseY-height*.5f)/std::max(1.0f,height);

    // Three independently drifting shape layers create depth without image assets.
    for(int i=0;i<20;++i) {
        const int layer=i%3;
        const float depth=(float)(layer+1);
        const float x=std::fmod(i*173.0f+std::sin(time*.35f+i*1.7f)*24.0f+px*depth*28.0f,width+80.0f)-40.0f;
        const float y=std::fmod(i*97.0f+time*(7.0f+layer*4.0f)+py*depth*23.0f,height+80.0f)-40.0f;
        const float size=5.0f+layer*3.0f+(i%4)*2.0f;
        const unsigned char a=(unsigned char)(dark?18+layer*5:15+layer*4);
        const unsigned int c=withAlpha(accent,a);
        if(i%4==0)r.circle(x,y,size,0x00000000,c,1.3f);
        else if(i%4==1) {
            r.line(x-size,y,x+size,y,c,1.5f);
            r.line(x,y-size,x,y+size,c,1.5f);
        } else r.circle(x,y,size*.28f,c);
    }

}
void ParallaxBackground::drawThemeReveal(Renderer& r,float width,float height,float time,float x,float y,
                                         unsigned int accent,bool fromDark) const {
    const float progress=std::clamp(time/.58f,0.0f,1.0f);
    if(progress>=1.0f)return;
    const float maxRadius=std::hypot(width,height)*.58f;
    const float radius=maxRadius*progress;
    const unsigned int ripple=withAlpha(fromDark?0xFFB7D1FF:accent,(unsigned char)((1.0f-progress)*150.0f));
    r.circle(x,y,radius,0x00000000,ripple,2.4f);
    r.circle(x,y,radius*.84f,0x00000000,withAlpha(ripple,100),1.0f);
}
} // namespace boardgui
