#include "GuiApp.h"

#include <cmath>

namespace boardgui {
void TitleAssembler::draw(Renderer& r,const std::wstring& text,float x,float y,float width,float height,float time,unsigned int accent) const {
    float size=std::min(40.0f,height*.66f);
    const unsigned int titleColor=Renderer::darkMode()?0xFFF5F7FF:0xFF25334A;
    const float naturalWidth=r.measureText(text,size,true).Width;
    const float safeWidth=width*.95f;
    if(naturalWidth>safeWidth&&naturalWidth>0.0f)size*=safeWidth/naturalWidth;

    const float finishTime=.10f+.72f+std::max(0.0f,(float)text.size()-1.0f)*.018f;
    if(time>=finishTime) {
        r.text(text,{x,y,width,height},size,titleColor,true,0);
        return;
    }

    std::vector<float> advances(text.size());
    float measuredWidth=0.0f;
    for(size_t i=0;i<text.size();++i) {
        advances[i]=r.measureText(std::wstring(1,text[i]),size,true).Width;
        measuredWidth+=advances[i];
    }
    if(measuredWidth>safeWidth&&measuredWidth>0.0f) {
        const float fit=safeWidth/measuredWidth;
        size*=fit;
        measuredWidth=0.0f;
        for(size_t i=0;i<text.size();++i) {
            advances[i]=r.measureText(std::wstring(1,text[i]),size,true).Width;
            measuredWidth+=advances[i];
        }
    }
    float cursorX=x;
    for(size_t i=0;i<text.size();++i) {
        const float advance=advances[i];
        const float centerX=cursorX+advance*.5f;
        const float local=time-.08f-(float)i*.018f;
        const float progress=std::clamp(local/.72f,0.0f,1.0f);
        const float eased=Animator::ease(progress,Ease::OutBack);
        const float yOffset=progress>=1.0f?0.0f:(1.0f-eased)*42.0f;
        const float scale=progress>=1.0f?1.0f:.88f+.12f*eased;
        const float glyphAlpha=std::clamp((progress-.38f)/.42f,0.0f,1.0f);
        if(local>=0.0f&&local<.62f&&text[i]!=L' ') {
            const float fall=std::clamp(local/.62f,0.0f,1.0f);
            const float markY=y-32.0f+(height+38.0f)*Animator::ease(fall,Ease::OutCubic);
            const float markAlpha=std::clamp((.66f-local)/.16f,0.0f,1.0f);
            const unsigned int markColor=(unsigned int)(markAlpha*220.0f)<<24|(accent&0x00FFFFFFu);
            const float markSize=std::max(4.0f,size*.18f*(1.0f-fall*.45f));
            if(i%2==0) {
                r.line(centerX-markSize,markY-markSize,centerX+markSize,markY+markSize,markColor,3.2f);
                r.line(centerX+markSize,markY-markSize,centerX-markSize,markY+markSize,markColor,3.2f);
            } else r.circle(centerX,markY,markSize,0x00000000,markColor,3.0f);
        }
        if(local>0.0f&&glyphAlpha>0.0f) {
            const float baseline=y+yOffset;
            const auto saved=r.graphics().Save();
            r.graphics().TranslateTransform(centerX,baseline+height*.5f);
            r.graphics().ScaleTransform(scale,scale);
            r.graphics().TranslateTransform(-centerX,-(baseline+height*.5f));
            r.text(std::wstring(1,text[i]),{cursorX,baseline,advance+1.0f,height},size,(unsigned int)(glyphAlpha*255.0f)<<24|(titleColor&0x00FFFFFFu),true,0);
            r.graphics().Restore(saved);
        }
        cursorX+=advance;
    }
}
} // namespace boardgui
