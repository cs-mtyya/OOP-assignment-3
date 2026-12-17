#include "GuiApp.h"

#include <cmath>

namespace boardgui {
namespace {
RectF toRect(const ShowcaseRect& r) { return {r.x,r.y,r.w,r.h}; }
}

void MenuScene::reset(Application& app) {
    selected_=0;hover_=-1;scroll_=scrollFrom_=scrollTarget_=0;scrollTime_=1.0f;
    introTime_=0.0f;selectionAge_=1.0f;mouseX_=app.width_*.5f;mouseY_=app.height_*.5f;
    entering_=false;clickArmed_=false;enterTime_=0.0f;themeTime_=1.0f;shake_=0.0f;
    if(!app.games_.empty()) {
        demo_.reset();demo_.select(0,app.games_[0].get());
        accent_=app.games_[0]->info().accent;
        accentR_=((accent_>>16)&255)/255.0f;accentG_=((accent_>>8)&255)/255.0f;accentB_=(accent_&255)/255.0f;
    }
}
void MenuScene::updateAccent(unsigned int target,float dt) {
    const float rate=std::min(1.0f,dt*3.2f);
    accentR_+=(((target>>16)&255)/255.0f-accentR_)*rate;
    accentG_+=(((target>>8)&255)/255.0f-accentG_)*rate;
    accentB_+=((target&255)/255.0f-accentB_)*rate;
    accent_=0xFF000000u|((unsigned int)(accentR_*255.0f)<<16)|((unsigned int)(accentG_*255.0f)<<8)|(unsigned int)(accentB_*255.0f);
}
MenuLayout MenuScene::computeLayout(float width,float height) const {
    MenuLayout out;
    const float margin=std::clamp(width*.04f,24.0f,52.0f);
    const float themeW=std::clamp(width*.13f,112.0f,150.0f);
    const float themeH=std::clamp(height*.055f,30.0f,38.0f);
    out.theme={width-margin-themeW,12.0f,themeW,themeH};
    out.title={margin,out.theme.y+themeH+6.0f,width-margin*2.0f,std::clamp(height*.078f,42.0f,62.0f)};

    const float infoY=out.title.y+out.title.h+4.0f;
    const float infoW=std::min(width*.52f,width-margin*2.0f);
    out.count={width-margin-infoW,infoY,infoW,18.0f};
    out.gameName={width-margin-infoW,infoY+18.0f,infoW,23.0f};
    out.gameTagline={width-margin-infoW,infoY+41.0f,infoW,17.0f};

    const float contentTop=out.gameTagline.y+out.gameTagline.h+10.0f;
    const float hintH=24.0f;
    const float hintY=height-margin*.48f-hintH;
    const float listW=std::clamp(width*.31f,235.0f,390.0f);
    out.list={margin,contentTop,listW,std::max(120.0f,hintY-contentTop-14.0f)};
    const float gap=std::clamp(width*.025f,18.0f,32.0f);
    const float demoX=out.list.x+out.list.w+gap;
    const float demoRight=width-margin;
    out.demo={demoX,out.list.y+16.0f,std::max(80.0f,demoRight-demoX),std::max(100.0f,out.list.h-20.0f)};
    out.demoTitle={out.demo.x,out.list.y-5.0f,out.demo.w,18.0f};
    out.hintsLeft={margin,hintY,width*.52f,hintH};
    out.hintsRight={width-margin-width*.40f,hintY,width*.40f,hintH};
    return out;
}
void MenuScene::select(Application& app,int index) {
    if(index<0||index>=(int)app.games_.size()||index==selected_)return;
    scrollFrom_=scroll_;scrollTarget_=(float)index;scrollTime_=0.0f;
    selected_=index;
    selectionAge_=0.0f;hover_=-1;hoverWave_=0.0f;clickArmed_=false;
    demo_.select(index,app.games_[index].get());
    shake_=.22f;
    app.particles_.burst(app.width_*.68f,app.height_*.49f,app.games_[index]->info().accent,12);
}
void MenuScene::startGameTransition(Application& app) {
    if(entering_||app.games_.empty())return;
    app.selectedGame_=selected_;
    app.setup_=SetupConfig{};
    app.editingName_=-1;
    entering_=true;enterTime_=0.0f;
    app.particles_.burst(mouseX_,mouseY_,accent_,24);
}
void MenuScene::update(Application& app,float dt) {
    introTime_+=dt;
    selectionAge_=std::min(1.0f,selectionAge_+dt);
    if(hover_>=0)hoverWave_=std::min(.34f,hoverWave_+dt);
    demo_.update(dt);
    themeTime_=std::min(1.0f,themeTime_+dt/.58f);
    shake_=std::max(0.0f,shake_-dt*1.6f);
    if(scrollTime_<.34f) {
        scrollTime_=std::min(.34f,scrollTime_+dt);
        const float t=Animator::ease(scrollTime_/.34f,Ease::OutCubic);
        scroll_=scrollFrom_+(scrollTarget_-scrollFrom_)*t;
    }
    if(selected_>=0&&selected_<(int)app.games_.size())updateAccent(app.games_[selected_]->info().accent,dt);
    if(entering_) {
        enterTime_+=dt;
        if(enterTime_>=.62f) {
            entering_=false;
            app.scene_=Scene::Setup;
            app.transition_=0.0f;
            app.animator_.start("setupIntro",0.0f,1.0f,.65f,Ease::OutCubic);
        }
    }
}
void MenuScene::draw(Application& app,Renderer& r) const {
    auto& g=r.graphics();
    const MenuLayout layout=computeLayout((float)app.width_,(float)app.height_);
    const float shakeX=shake_>0?std::sin(introTime_*62.0f)*shake_*5.0f:0.0f;
    const auto mainState=g.Save();g.TranslateTransform(shakeX,0.0f);
    background_.drawBase(r,(float)app.width_,(float)app.height_,app.darkMode_);
    background_.drawGlow(r,(float)app.width_,(float)app.height_,mouseX_,mouseY_,accent_,app.darkMode_);
    background_.drawShapes(r,(float)app.width_,(float)app.height_,introTime_,mouseX_,mouseY_,accent_,app.darkMode_);
    const float enter=entering_?std::clamp(enterTime_/.62f,0.0f,1.0f):0.0f;
    if(entering_) {
        const float radius=std::hypot((float)app.width_,(float)app.height_)*enter*.82f;
        g.FillEllipse(&Renderer::cachedBrush((accent_&0x00FFFFFFu)|((unsigned int)((1.0f-enter)*38.0f)<<24)),
                      mouseX_-radius,mouseY_-radius,radius*2,radius*2);
    }
    if(themeTime_<1.0f)background_.drawThemeReveal(r,(float)app.width_,(float)app.height_,themeTime_,themeX_,themeY_,accent_,themeFromDark_);
    for(const auto& particle:app.particles_.particles()) {
        const float life=std::max(0.0f,1.0f-particle.life/particle.maxLife);
        g.DrawString(&particle.glyph,1,&Renderer::cachedFont(particle.size,true),Gdiplus::PointF(particle.x,particle.y),
                     &Renderer::cachedBrush(Renderer::themedText((unsigned int)(life*220.0f)<<24|(particle.color&0x00FFFFFFu))));
    }

    const float demoSlide=enter*app.width_*.08f;
    const float demoZoom=enter*.34f;
    demo_.draw(r,app.games_,layout.demo.x+demoSlide,layout.demo.y,layout.demo.w,layout.demo.h,accent_,demoZoom);

    const unsigned int mutedText=app.darkMode_?0xFF9BAAC2:0xFF68758D;
    const unsigned int hintText=app.darkMode_?0xFFA9B6CA:0xFF69758B;
    title_.draw(r,L"Pick your next little adventure",layout.title.x,layout.title.y,layout.title.w,layout.title.h,introTime_,accent_);

    const int total=(int)app.games_.size();
    const int count=(int)std::floor(total*Animator::ease(std::clamp((introTime_-.45f)/1.35f,0.0f,1.0f),Ease::OutCubic));
    const std::wstring countLabel=(count<10?L"0":L"")+std::to_wstring(count)+L" / "+(total<10?L"0":L"")+std::to_wstring(total)+L" GAMES";
    const std::wstring gameLabel=selected_>=0&&selected_<total?
        (selected_+1<10?L"0":L"")+std::to_wstring(selected_+1)+L" / "+(total<10?L"0":L"")+std::to_wstring(total)+L"   "+app.games_[selected_]->info().title:L"";
    const std::wstring tagline=selected_>=0&&selected_<total?app.games_[selected_]->info().subtitle:L"";
    RectF countRect=toRect(layout.count);
    countRect.h=r.measureText(countLabel,12,true).Height+4.0f;
    r.text(countLabel,countRect,12,app.darkMode_?0xFFB6C2D5:0xFF69758B,true,2);
    float gameNameSize=std::min(19.0f,layout.gameName.h*.82f);
    const float gameNameWidth=r.measureText(gameLabel,gameNameSize,true).Width;
    if(gameNameWidth>layout.gameName.w*.95f&&gameNameWidth>0.0f)gameNameSize*=layout.gameName.w*.95f/gameNameWidth;
    RectF gameNameRect=toRect(layout.gameName);
    gameNameRect.y=countRect.y+countRect.h+2.0f;
    gameNameRect.h=r.measureText(gameLabel,gameNameSize,true).Height+4.0f;
    r.text(gameLabel,gameNameRect,gameNameSize,accent_,true,2);
    float taglineSize=12.0f;
    const float measuredTagline=r.measureText(tagline,taglineSize,false).Width;
    if(measuredTagline>layout.gameTagline.w*.95f&&measuredTagline>0.0f)taglineSize*=layout.gameTagline.w*.95f/measuredTagline;
    RectF taglineRect=toRect(layout.gameTagline);
    taglineRect.y=gameNameRect.y+gameNameRect.h+1.0f;
    taglineRect.h=r.measureText(tagline,taglineSize,false).Height+4.0f;
    r.text(tagline,taglineRect,taglineSize,mutedText,false,2);

    if(selected_>=0&&selected_<(int)app.games_.size())
        r.staticText(L"LIVE DEMO",toRect(layout.demoTitle),12,mutedText,true,0);

    const auto listState=g.Save();
    if(entering_)g.TranslateTransform(-app.width_*.48f*enter,0.0f);
    list_.draw(r,app.games_,selected_,scroll_,introTime_,selectionAge_,hoverWave_,layout.list,mouseX_,mouseY_,hover_,accent_);
    g.Restore(listState);

    // Theme controls and keyboard hints are the final ordinary UI layer.
    const RectF theme=toRect(layout.theme);
    const bool themeHover=theme.contains(mouseX_,mouseY_);
    r.rounded(theme,14,themeHover?(app.darkMode_?0xFF33435C:0xFFDCE6F7):(app.darkMode_?0xFF29364B:0xFFEAF0FA),
              themeHover?accent_:(app.darkMode_?0xFF54627A:0xFFD4DDEC),0x26061022);
    r.text(app.darkMode_?L"☀  LIGHT":L"☾  DARK",theme,13,app.darkMode_?0xFFF3F6FB:0xFF41546F,true,1);

    const float hintAlpha=.55f+.45f*(.5f+.5f*std::sin(introTime_*1.7f));
    r.text(L"↑  ↓   SELECT     ENTER   PLAY     WHEEL   BROWSE",
           toRect(layout.hintsLeft),12,
           (unsigned int)(hintAlpha*255.0f)<<24|(hintText&0x00FFFFFFu),true,0);
    r.text(L"HOVER TO PREVIEW  ·  CLICK AGAIN TO PLAY",
           toRect(layout.hintsRight),11,
           (unsigned int)(hintAlpha*255.0f)<<24|(hintText&0x00FFFFFFu),true,2);

    if(app.debugOverlay_)drawDebug(app,r,layout);
    g.Restore(mainState);
}
void MenuScene::drawDebug(Application& app,Renderer& r,const MenuLayout& layout) const {
    auto& g=r.graphics();
    const RectF panel{14.0f,14.0f,300.0f,160.0f};
    r.rounded(panel,10,0xE8172030,0xFF55D8E8,0x50000000);
    r.text(L"MENU DEBUG  ·  F1",{panel.x+12,panel.y+7,panel.w-24,20},12,0xFF78E7F2,true,0);
    const std::wstring demoState=demo_.running()?L"running":L"stopped / emblem fallback";
    const std::wstring lines[]={
        L"FPS: "+std::to_wstring((int)std::round(app.fps_)),
        L"Selected: "+std::to_wstring(selected_+1)+L" / "+std::to_wstring(app.games_.size()),
        L"Demo: "+demoState+L"  frame "+std::to_wstring(demo_.frameIndex()+1)+L" / "+std::to_wstring(demo_.frameCount()),
        L"Intro/title: "+std::to_wstring(std::clamp(introTime_/1.6f,0.0f,1.0f)).substr(0,4)+L"  select: "+std::to_wstring(selectionAge_).substr(0,4),
        L"Scroll: "+std::to_wstring(std::clamp(scrollTime_/.34f,0.0f,1.0f)).substr(0,4)+L"  demo frame: "+std::to_wstring(demo_.frameProgress()).substr(0,4),
        L"Theme: "+std::to_wstring(themeTime_).substr(0,4)+L"  enter: "+std::to_wstring(entering_?std::clamp(enterTime_/.62f,0.0f,1.0f):0.0f).substr(0,4)
    };
    for(size_t i=0;i<std::size(lines);++i)
        r.text(lines[i],{panel.x+12,panel.y+30.0f+i*20.0f,panel.w-24,19},10,0xFFE0E7F1,false,0);

    auto outline=[&](const ShowcaseRect& rect,unsigned int color) {
        r.line(rect.x,rect.y,rect.x+rect.w,rect.y,color,1.2f);
        r.line(rect.x+rect.w,rect.y,rect.x+rect.w,rect.y+rect.h,color,1.2f);
        r.line(rect.x+rect.w,rect.y+rect.h,rect.x,rect.y+rect.h,color,1.2f);
        r.line(rect.x,rect.y+rect.h,rect.x,rect.y,color,1.2f);
    };
    outline(layout.theme,0xFFFFB84D);outline(layout.title,0xFFEF76B8);
    outline(layout.count,0xFF65A9F3);outline(layout.gameName,0xFF55C9A6);outline(layout.gameTagline,0xFFAA88DD);
    outline(layout.list,0xFFAD83FF);outline(layout.demo,0xFF47B7E8);
    outline(layout.demoTitle,0xFFE87373);outline(layout.hintsLeft,0xFFB6C2D5);outline(layout.hintsRight,0xFFB6C2D5);
}
void MenuScene::mouseMove(Application& app,float x,float y) {
    mouseX_=x;mouseY_=y;
    if(entering_)return;
    const MenuLayout layout=computeLayout((float)app.width_,(float)app.height_);
    const int hit=list_.hitTest(x,y,layout.list,scroll_,(int)app.games_.size());
    if(hit!=hover_)hoverWave_=0.0f;
    hover_=hit;
    const bool pointer=(hit>=0||layout.theme.contains(x,y)||layout.demo.contains(x,y));
    SetCursor(LoadCursor(nullptr,pointer?IDC_HAND:IDC_ARROW));
}
void MenuScene::mouseWheel(Application& app,int delta) {
    if(entering_||app.games_.empty())return;
    const int step=delta>0?-1:1;
    const int next=std::clamp(selected_+step,0,(int)app.games_.size()-1);
    select(app,next);
}
void MenuScene::click(Application& app,float x,float y) {
    mouseX_=x;mouseY_=y;
    if(entering_)return;
    const MenuLayout layout=computeLayout((float)app.width_,(float)app.height_);
    if(layout.theme.contains(x,y)) {
        themeFromDark_=app.darkMode_;app.darkMode_=!app.darkMode_;Renderer::setDarkMode(app.darkMode_);
        themeX_=x;themeY_=y;themeTime_=0.0f;return;
    }
    const int hit=list_.hitTest(x,y,layout.list,scroll_,(int)app.games_.size());
    if(hit>=0) {
        if(hit!=selected_) {
            select(app,hit);
            clickArmed_=true;
        } else if(!clickArmed_)clickArmed_=true;
        else startGameTransition(app);
        return;
    }
    if(layout.demo.contains(x,y)) {
        if(!clickArmed_)clickArmed_=true;
        else startGameTransition(app);
    }
}
void MenuScene::key(Application& app,int key) {
    if(entering_)return;
    if(key==VK_UP)select(app,std::max(0,selected_-1));
    else if(key==VK_DOWN)select(app,std::min((int)app.games_.size()-1,selected_+1));
    else if(key==VK_RETURN)startGameTransition(app);
    else if(key=='D') {
        themeFromDark_=app.darkMode_;app.darkMode_=!app.darkMode_;Renderer::setDarkMode(app.darkMode_);
        themeX_=mouseX_;themeY_=mouseY_;themeTime_=0.0f;
    }
}
} // namespace boardgui
