#pragma once

#include "GameAdapters.h"
#include <vector>

namespace boardgui {

class Application;
class Renderer;

struct ShowcaseRect {
    float x=0,y=0,w=0,h=0;
    bool contains(float px,float py) const { return px>=x&&py>=y&&px<=x+w&&py<=y+h; }
};
struct MenuLayout {
    ShowcaseRect theme,title,count,gameName,gameTagline,list,demo,demoTitle,hintsLeft,hintsRight;
};

class TitleAssembler {
public:
    void draw(Renderer&,const std::wstring&,float x,float y,float width,float height,float time,unsigned int accent) const;
};

class EmblemPainter {
public:
    void draw(Renderer&,GameEmblem,float x,float y,float size,unsigned int accent,float rotation=0.0f) const;
};

class GameListView {
public:
    int hitTest(float x,float y,const ShowcaseRect&,float scroll,int count) const;
    void draw(Renderer&,const std::vector<std::unique_ptr<IGameAdapter>>&,int selected,float scroll,
              float introTime,float selectionAge,float hoverWave,const ShowcaseRect&,float hoverX,float hoverY,int hover,unsigned int accent) const;
};

class DemoPlayer {
    int selected_=-1;
    int previous_=-1;
    float elapsed_=0.0f;
    float loopTime_=0.0f;
    float previousTime_=0.0f;
    std::vector<DemoFrame> currentFrames_;
    std::vector<DemoFrame> previousFrames_;
public:
    void reset();
    void select(int index,const IGameAdapter* adapter);
    void update(float dt);
    void draw(Renderer&,const std::vector<std::unique_ptr<IGameAdapter>>&,float x,float y,float width,float height,
              unsigned int accent,float transitionScale=0.0f) const;
    int frameIndex() const;
    int frameCount() const { return static_cast<int>(currentFrames_.size()); }
    bool running() const { return currentFrames_.size()>1; }
    float frameProgress() const;
};

class ParallaxBackground {
public:
    void drawBase(Renderer&,float width,float height,bool dark) const;
    void drawGlow(Renderer&,float width,float height,float mouseX,float mouseY,unsigned int accent,bool dark) const;
    void drawShapes(Renderer&,float width,float height,float time,float mouseX,float mouseY,unsigned int accent,bool dark) const;
    void drawThemeReveal(Renderer&,float width,float height,float time,float x,float y,
                         unsigned int accent,bool fromDark) const;
};

class MenuScene {
    int selected_=0;
    int hover_=-1;
    float scroll_=0.0f;
    float scrollFrom_=0.0f;
    float scrollTarget_=0.0f;
    float scrollTime_=1.0f;
    float introTime_=0.0f;
    float selectionAge_=1.0f;
    float mouseX_=0.0f,mouseY_=0.0f;
    float shake_=0.0f;
    float hoverWave_=0.0f;
    float accentR_=0.35f,accentG_=0.58f,accentB_=0.95f;
    unsigned int accent_=0xFF65A9F3;
    bool entering_=false;
    bool clickArmed_=false;
    float enterTime_=0.0f;
    float themeTime_=1.0f;
    float themeX_=0.0f,themeY_=0.0f;
    bool themeFromDark_=false;
    DemoPlayer demo_;
    TitleAssembler title_;
    EmblemPainter emblems_;
    GameListView list_;
    ParallaxBackground background_;

    void select(Application&,int index);
    void startGameTransition(Application&);
    void updateAccent(unsigned int target,float dt);
    MenuLayout computeLayout(float width,float height) const;
    void drawDebug(Application&,Renderer&,const MenuLayout&) const;
public:
    MenuScene()=default;
    void reset(Application&);
    void update(Application&,float dt);
    void draw(Application&,Renderer&) const;
    void mouseMove(Application&,float x,float y);
    void mouseWheel(Application&,int delta);
    void click(Application&,float x,float y);
    void key(Application&,int key);
};

} // namespace boardgui
