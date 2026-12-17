#include "GuiApp.h"

#include <cmath>

namespace boardgui {
void TitleAssembler::draw(Renderer& r,const std::wstring& text,float x,float y,float width,float height,float time,unsigned int accent) const {
    float size=std::min(40.0f,height*.66f);
    const unsigned int titleColor=Renderer::darkMode()?0xFFF5F7FF:0xFF25334A;
    const float naturalWidth=r.measureTypoText(text,size,true).Width;
    const float safeWidth=width*.95f;
    if(naturalWidth>safeWidth&&naturalWidth>0.0f)size*=safeWidth/naturalWidth;

    const float finishTime=.10f+.72f+std::max(0.0f,(float)text.size()-1.0f)*.018f;
    if(time>=finishTime) {
        r.typoText(text,{x,y,width,height},size,titleColor,true,0);
        return;
    }

    std::vector<float> offsets(text.size()+1,0.0f);
    for(size_t i=0;i<text.size();++i)
        offsets[i+1]=r.measureTypoText(text.substr(0,i+1),size,true).Width;
    if(offsets.back()>safeWidth&&offsets.back()>0.0f) {
        size*=safeWidth/offsets.back();
        for(size_t i=0;i<text.size();++i)
            offsets[i+1]=r.measureTypoText(text.substr(0,i+1),size,true).Width;
    }
    for(size_t i=0;i<text.size();++i) {
        const float charX=x+offsets[i];
        const float advance=std::max(0.0f,offsets[i+1]-offsets[i]);
        const float centerX=charX+advance*.5f;
        const float local=time-.08f-(float)i*.018f;
        const float progress=std::clamp(local/.72f,0.0f,1.0f);
        const float yOffset=progress>=1.0f?0.0f:(1.0f-Animator::ease(progress,Ease::OutCubic))*26.0f;
        const float scale=progress>=1.0f?1.0f:.90f+.10f*Animator::ease(progress,Ease::OutBack);
        const float glyphAlpha=std::clamp((progress-.18f)/.48f,0.0f,1.0f);
        if(local>=0.0f&&local<.62f&&text[i]!=L' ') {
            const float fall=std::clamp(local/.62f,0.0f,1.0f);
            const float markY=y-28.0f+(height+32.0f)*Animator::ease(fall,Ease::OutCubic);
            const float markAlpha=std::clamp((.66f-local)/.18f,0.0f,1.0f);
            const unsigned int markColor=(unsigned int)(markAlpha*210.0f)<<24|(accent&0x00FFFFFFu);
            const float markSize=std::max(4.0f,size*.17f*(1.0f-fall*.45f));
            if(i%2==0) {
                r.line(centerX-markSize,markY-markSize,centerX+markSize,markY+markSize,markColor,3.2f);
                r.line(centerX+markSize,markY-markSize,centerX-markSize,markY+markSize,markColor,3.2f);
            } else r.circle(centerX,markY,markSize,0x00000000,markColor,3.0f);
        }
        if(local>0.0f&&glyphAlpha>0.0f&&text[i]!=L' ') {
            const float baseline=y+yOffset;
            const auto saved=r.graphics().Save();
            r.graphics().TranslateTransform(centerX,baseline+height*.5f);
            r.graphics().ScaleTransform(scale,scale);
            r.graphics().TranslateTransform(-centerX,-(baseline+height*.5f));
            r.typoText(std::wstring(1,text[i]),{charX,baseline,std::max(advance+4.0f,size),height},size,
                       (unsigned int)(glyphAlpha*255.0f)<<24|(titleColor&0x00FFFFFFu),true,0);
            r.graphics().Restore(saved);
        }
    }
}
} // namespace boardgui
