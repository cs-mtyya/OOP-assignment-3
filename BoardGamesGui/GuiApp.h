#pragma once

#include "GameAdapters.h"
#include "MenuShowcase.h"
#include <gdiplus.h>
#include <windows.h>
#include <chrono>
#include <map>
#include <string>
#include <vector>

namespace boardgui {

struct RectF { float x=0, y=0, w=0, h=0; bool contains(float px,float py) const { return px>=x&&py>=y&&px<=x+w&&py<=y+h; } };

enum class Ease { Linear, OutCubic, OutBack, InOutSine, OutElastic };
struct Tween { float from=0,to=0,duration=0,elapsed=0; Ease ease=Ease::OutCubic; };
class Animator {
    std::map<std::string,Tween> tweens_;
public:
    void start(const std::string&,float from,float to,float duration,Ease ease=Ease::OutCubic);
    float value(const std::string&,float fallback=0) const;
    void update(float dt);
    static float ease(float t,Ease kind);
};

struct Particle { float x=0,y=0,vx=0,vy=0,life=0,maxLife=0,size=0; wchar_t glyph=L'✦'; unsigned int color=0; };
class ParticleSystem {
    std::vector<Particle> particles_;
public:
    void burst(float x,float y,unsigned int color,int count=14);
    void update(float dt);
    const std::vector<Particle>& particles() const { return particles_; }
};

class Button {
public:
    RectF rect; std::wstring label; unsigned int color=0xFF5676E8; float hover=0;
    bool hit(float x,float y) const { return rect.contains(x,y); }
    void update(float dt,bool over);
    void draw(Gdiplus::Graphics&,const std::wstring& font=L"Segoe UI",float scale=1) const;
};

class Renderer {
    Gdiplus::Graphics* graphics_;
    static bool darkMode_;
public:
    explicit Renderer(Gdiplus::Graphics* g):graphics_(g){}
    Gdiplus::Graphics& graphics() { return *graphics_; }
    void rounded(const RectF&,float radius,unsigned int fill,unsigned int outline=0,unsigned int shadow=0);
    void text(const std::wstring&,const RectF&,float size,unsigned int color,bool bold=false,int alignment=1);
    void typoText(const std::wstring&,const RectF&,float size,unsigned int color,bool bold=false,int alignment=1);
    void staticText(const std::wstring&,const RectF&,float size,unsigned int color,bool bold=false,int alignment=1);
    Gdiplus::SizeF measureText(const std::wstring&,float size,bool bold=false);
    Gdiplus::SizeF measureTypoText(const std::wstring&,float size,bool bold=false);
    void line(float x1,float y1,float x2,float y2,unsigned int color,float width=2);
    void circle(float x,float y,float radius,unsigned int fill,unsigned int outline=0,float outlineWidth=1);
    static void setDarkMode(bool enabled) { darkMode_=enabled; }
    static bool darkMode() { return darkMode_; }
    static unsigned int themedText(unsigned int color);
    static Gdiplus::SolidBrush& cachedBrush(unsigned int color);
    static Gdiplus::Pen& cachedPen(unsigned int color,float width);
    static Gdiplus::Font& cachedFont(float size,bool bold);
    static Gdiplus::StringFormat& cachedFormat(int alignment);
    static Gdiplus::StringFormat& cachedTypoFormat(int alignment);
    static void releaseCachedResources();
};

enum class Scene { Menu, Setup, Game };
enum class GameEndState { Playing, WinLine, Hold, ResultPopup };
class Application;
struct SetupLayout {
    RectF back,title,subtitle;
    RectF playerCards[2],playerBadges[2],playerHeaders[2],playerSubheaders[2],turnPills[2];
    RectF nameLabels[2],nameFields[2];
    RectF typeLabels[2],typeOptions[2][3];
    RectF modeNotes[2];
    RectF start,hint;
};
class SetupScene {
public:
    SetupLayout layout(float width,float height) const;
    void draw(Application&,Renderer&) const;
};
class GameScene {
    friend class Application;
    GameEndState endState_=GameEndState::Playing;
    float stateTime_=0.0f;
    std::vector<WinningLine> winningLines_;
    int lineSymbol_=0;
    unsigned int lineColor_=0xFF65A9F3;
    bool drawResult_=false;
    bool confettiFired_=false;
    bool buttonsStarted_=false;
    float boardWobble_=0.0f;
    bool started_=false;
public:
    void reset();
    void advance(Application&,float dt);
    void draw(Application&,Renderer&) const;
    bool inputLocked() const { return endState_!=GameEndState::Playing; }
    bool popupVisible() const { return endState_==GameEndState::ResultPopup; }
    bool acceptsPopupInput() const { return endState_==GameEndState::ResultPopup&&stateTime_>=0.95f; }
    GameEndState state() const { return endState_; }
    float stateTime() const { return stateTime_; }
};
class ResultOverlay { public: void draw(Application&,Renderer&) const; };

class Application {
    friend class MenuScene;
    friend class SetupScene;
    friend class GameScene;
    friend class ResultOverlay;
    HWND hwnd_=nullptr;
    ULONG_PTR gdiplusToken_=0;
    std::unique_ptr<Gdiplus::Bitmap> backBuffer_;
    int width_=1280,height_=800,dpi_=96;
    Scene scene_=Scene::Menu;
    MenuScene menuScene_;
    SetupScene setupScene_;
    GameScene gameScene_;
    ResultOverlay resultOverlay_;
    std::vector<std::unique_ptr<IGameAdapter>> games_;
    int selectedGame_=-1;
    SetupConfig setup_;
    int editingName_=-1;
    int selectedChoice_=0;
    int hoverChoice_=-1;
    int hoverSetupChoice_=-1;
    int hoverSetupName_=-1;
    bool hoverSetupStart_=false;
    bool hoverSetupBack_=false;
    bool hoverGameBack_=false;
    int hoverResultBtn_=-1;
    float setupHoverAmount_=0.0f;
    float setupStartHover_=0.0f;
    float caretBlink_=0.0f;
    bool mouseDown_=false;
    bool darkMode_=true;
    bool debugOverlay_=false;
    float clock_=0,aiDelay_=0,invalidShake_=0,transition_=0;
    float fps_=0.0f,fpsWindow_=0.0f;
    int fpsFrames_=0;
    float fpsDelta_=0;
    LARGE_INTEGER qpcFrequency_{};
    LARGE_INTEGER qpcLast_{};
    std::chrono::steady_clock::time_point lastFrame_{};
    Animator animator_;
    ParticleSystem particles_;
    std::vector<float> cellAge_;
    std::vector<int> previousCells_;
    std::vector<std::pair<std::pair<int,int>,float>> popups_;
    int oldScores_[2]{-1,-1};
    std::wstring banner_;
    std::wstring endMessage_;
    int loserSymbol_=0;

    void resizeBuffer();
    void tick();
    void paint(HDC);
    void drawSetup(Renderer&);
    void drawGame(Renderer&);
    void drawAtmosphere(Renderer&);
    void drawResult(Renderer&);
    void drawWinningLines(Renderer&,const RectF&,const IGameAdapter&,const std::vector<WinningLine>&,float,int,unsigned int) const;
    void beginEndSequence();
    void beginGame();
    void backToMenu();
    void updateBoardAnimations();
    RectF boardRect() const;
    RectF gameBackRect() const;
    RectF resultBoxRect() const;
    RectF trayButtonRect(int index,int count,int perRow) const;
    bool boardPoint(float x,float y,int& row,int& col) const;
    void onMouseMove(float x,float y);
    void onClick(float x,float y);
    void onCharacter(wchar_t ch);
    void onKey(WPARAM key);
    static LRESULT CALLBACK WindowProc(HWND,UINT,WPARAM,LPARAM);
    LRESULT handleMessage(UINT,WPARAM,LPARAM);
public:
    Application();
    ~Application();
    bool create(HINSTANCE);
    int run();
};

} // namespace boardgui
