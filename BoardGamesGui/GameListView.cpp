#include "GuiApp.h"

#include <cmath>

namespace boardgui {
namespace {
unsigned int fadeColor(unsigned int c,float opacity) {
    return (c&0x00FFFFFFu)|(static_cast<unsigned int>(std::clamp(opacity,0.0f,1.0f)*((c>>24)&255))<<24);
}
}
int GameListView::hitTest(float x,float y,const ShowcaseRect& area,float scroll,int count) const {
    if(!area.contains(x,y))return -1;
    const float spacing=std::clamp(area.h/10.5f,32.0f,70.0f);
    const float center=area.y+area.h*.5f;
    const int row=(int)std::lround(scroll+(y-center)/spacing);
    return row>=0&&row<count?row:-1;
}
void GameListView::draw(Renderer& r,const std::vector<std::unique_ptr<IGameAdapter>>& games,int selected,float scroll,
                        float introTime,float selectionAge,float hoverWave,const ShowcaseRect& area,float hoverX,float hoverY,int hover,unsigned int accent) const {
    if(games.empty())return;
    auto& g=r.graphics();
    const bool dark=Renderer::darkMode();
    const unsigned int quietText=dark?0xFFB7C3D7:0xFF75819A;
    const unsigned int selectedText=dark?0xFFF9FBFF:0xFF263750;
    selected=std::clamp(selected,0,(int)games.size()-1);
    const float spacing=std::clamp(area.h/10.5f,32.0f,70.0f),center=area.y+area.h*.5f;
    const float left=area.x+4.0f;
    const auto saved=g.Save();
    g.SetClip(Gdiplus::RectF(area.x,area.y,area.w,area.h));

    for(int i=0;i<(int)games.size();++i) {
        if(i==selected)continue;
        const float rowY=center+(i-scroll)*spacing;
        if(rowY<area.y-24.0f||rowY>area.y+area.h+24.0f)continue;
        const float distance=std::abs(i-scroll);
        const float show=Animator::ease(std::clamp((introTime-.55f-i*.035f)/.48f,0.0f,1.0f),Ease::OutBack);
        const float edge=std::min(rowY-area.y,area.y+area.h-rowY);
        const float edgeFade=std::clamp(edge/std::max(1.0f,spacing*.85f),0.0f,1.0f);
        const float fade=std::clamp(1.0f-distance/5.0f,0.10f,.66f)*show*edgeFade;
        const float magnetic=(hover==i)?std::clamp((hoverX-left)/std::max(1.0f,area.w),0.0f,.055f)*area.w:0.0f;
        const float wave=(hover==i&&hoverWave<.32f)?std::sin(hoverWave*26.0f)*2.0f:0.0f;
        const float x=left-36.0f*(1.0f-show)+magnetic;
        const std::wstring name=games[i]->info().title;
        const float itemSize=std::min(18.5f,spacing*.46f);
        r.text(name,{x,rowY-14.0f+wave,area.w-12.0f,29.0f},itemSize,fadeColor(quietText,fade),true,0);
    }

    const float selectedY=center+std::sin(introTime*2.0f)*2.5f;
    const float selectedProgress=Animator::ease(std::clamp((introTime-.48f)/.48f,0.0f,1.0f),Ease::OutBack);
    const float emblemSize=std::min(48.0f,area.h*.10f);
    const float emblemX=left+emblemSize*.55f;
    const float titleX=left+emblemSize+16.0f-30.0f*(1.0f-selectedProgress);
    const float titleWidth=std::max(40.0f,area.x+area.w-titleX-4.0f);
    const float markerPulse=3.0f+std::sin(introTime*4.0f)*1.2f;
    r.line(left,selectedY-markerPulse*5.0f,left,selectedY+markerPulse*5.0f,fadeColor(accent,selectedProgress),3.0f);
    EmblemPainter emblem;
    emblem.draw(r,games[selected]->info().emblem,emblemX,selectedY,emblemSize,accent,std::sin(introTime*1.6f)*3.0f);
    const std::wstring name=games[selected]->info().title;
    const float maxTitleSize=std::min(29.0f,area.h*.055f);
    float titleSize=maxTitleSize;
    const float measured=r.measureText(name,titleSize,true).Width;
    if(measured>titleWidth*.94f&&measured>0.0f)titleSize*=titleWidth*.94f/measured;
    const float titleY=selectedY-17.0f;
    if(selectionAge<.22f|| (hover==selected&&hoverWave<.32f&&hoverWave>0.0f)) {
        std::vector<float> advances(name.size());
        float advanceTotal=0.0f;
        for(size_t i=0;i<name.size();++i){advances[i]=r.measureText(std::wstring(1,name[i]),titleSize,true).Width;advanceTotal+=advances[i];}
        float x=titleX;
        if(advanceTotal>titleWidth*.94f&&advanceTotal>0.0f){const float fit=titleWidth*.94f/advanceTotal;titleSize*=fit;advanceTotal=0;for(size_t i=0;i<name.size();++i){advances[i]=r.measureText(std::wstring(1,name[i]),titleSize,true).Width;advanceTotal+=advances[i];}}
        if(advanceTotal<titleWidth)x+=(titleWidth-advanceTotal)*.5f;
        for(size_t i=0;i<name.size();++i) {
            wchar_t shown=name[i];
            float dy=0.0f,dx=0.0f,scale=1.0f;
            if(selectionAge<.22f&&shown!=L' ') {
                const wchar_t glitches[]=L"XO15◇";
                const int tick=(int)(selectionAge*150.0f+i*7.0f);
                shown=glitches[(tick%5+5)%5];
                const float p=std::clamp(selectionAge/.22f,0.0f,1.0f);
                dx=(1.0f-p)*std::sin(selectionAge*180.0f+i*9.0f)*2.0f;
                scale=.94f+.06f*p;
            } else {
                const float p=std::clamp((.32f-hoverWave)/.32f,0.0f,1.0f);
                dy=std::sin(hoverWave*18.0f-i*.38f)*4.0f*(1.0f-p);
            }
            const float adv=advances[i];
            const auto state=g.Save();g.TranslateTransform(x+adv*.5f+dx,titleY+17.0f+dy);g.ScaleTransform(scale,scale);g.TranslateTransform(-(x+adv*.5f+dx),-(titleY+17.0f+dy));
            r.text(std::wstring(1,shown),{x+dx,titleY+dy,adv+1.0f,34.0f},titleSize,fadeColor(selectedText,selectedProgress),true,0);
            g.Restore(state);x+=adv;
        }
    } else {
        r.text(name,{titleX,titleY,titleWidth,34.0f},titleSize,fadeColor(selectedText,selectedProgress),true,0);
    }
    g.Restore(saved);
}
} // namespace boardgui
