#include "GuiApp.h"
#include "resource.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <memory>
#include <sstream>
#include <unordered_map>
#include <windowsx.h>

#pragma comment(lib, "gdiplus.lib")

namespace boardgui {
namespace {
constexpr float PI = 3.1415926535f;
Gdiplus::Color color(unsigned int c) { return Gdiplus::Color(c); }
Gdiplus::SolidBrush brush(unsigned int c) { return Gdiplus::SolidBrush(color(c)); }
std::wstring playerTypeName(PlayerChoice t) {
    switch(t) { case PlayerChoice::Random:return L"Random"; case PlayerChoice::Smart:return L"Smart AI"; default:return L"Human"; }
}
unsigned int alpha(unsigned int c, unsigned char a) { return (c & 0x00FFFFFFu) | (static_cast<unsigned int>(a)<<24); }
void roundedPath(Gdiplus::GraphicsPath& p,const RectF& r,float radius) {
    const float w=std::max(0.0f,r.w),h=std::max(0.0f,r.h);
    const float d=std::clamp(radius*2.0f,0.0f,std::min(w,h));
    if(d<=0.5f) { p.AddRectangle(Gdiplus::RectF(r.x,r.y,w,h)); return; }
    p.AddArc(r.x,r.y,d,d,180,90);
    p.AddArc(r.x+w-d,r.y,d,d,270,90);
    p.AddArc(r.x+w-d,r.y+h-d,d,d,0,90);
    p.AddArc(r.x,r.y+h-d,d,d,90,90);
    p.CloseFigure();
}
using StaticTextKey=std::tuple<std::wstring,int,unsigned int,int,int,int,bool>;
std::unordered_map<unsigned int,Gdiplus::SolidBrush*>& brushCache(){static auto* p=new std::unordered_map<unsigned int,Gdiplus::SolidBrush*>();return *p;}
std::unordered_map<unsigned long long,Gdiplus::Pen*>& penCache(){static auto* p=new std::unordered_map<unsigned long long,Gdiplus::Pen*>();return *p;}
std::unordered_map<int,Gdiplus::Font*>& fontCache(){static auto* p=new std::unordered_map<int,Gdiplus::Font*>();return *p;}
std::map<StaticTextKey,Gdiplus::Bitmap*>& staticTextCache(){static auto* p=new std::map<StaticTextKey,Gdiplus::Bitmap*>();return *p;}
Gdiplus::FontFamily*& cachedFontFamily(){static Gdiplus::FontFamily* p=nullptr;return p;}
std::array<Gdiplus::StringFormat*,3>& formatCache(){static std::array<Gdiplus::StringFormat*,3> formats{};return formats;}
std::array<Gdiplus::StringFormat*,3>& typoFormatCache(){static std::array<Gdiplus::StringFormat*,3> formats{};return formats;}
unsigned int themeSurface(unsigned int c) {
    if(!Renderer::darkMode())return c;
    const unsigned int a=c>>24,r=(c>>16)&255,g=(c>>8)&255,b=c&255;
    const unsigned int high=std::max(r,std::max(g,b)),low=std::min(r,std::min(g,b));
    const float y=(.2126f*r+.7152f*g+.0722f*b)/255.0f;
    if(high-low<55&&y>.66f) {
        const unsigned int shade=y>.94f?0xFF202A3Cu:y>.82f?0xFF2A3549u:0xFF354158u;
        return (a<<24)|(shade&0x00FFFFFFu);
    }
    return c;
}
unsigned int themeOutline(unsigned int c) {
    if(!Renderer::darkMode())return c;
    const unsigned int a=c>>24,r=(c>>16)&255,g=(c>>8)&255,b=c&255;
    const unsigned int high=std::max(r,std::max(g,b)),low=std::min(r,std::min(g,b));
    if(high-low<55) return (a<<24)|0x00515E75u;
    return c;
}
}

bool Renderer::darkMode_=true;
Gdiplus::SolidBrush& Renderer::cachedBrush(unsigned int argb) {
    const unsigned int a=argb>>24;
    const unsigned int cachedAlpha=a<32?a:(a>=250?255u:(a/8u)*8u);
    argb=(cachedAlpha<<24)|(((argb>>16)&255u)&0xF8u)<<16|(((argb>>8)&255u)&0xF8u)<<8|(argb&255u)&0xF8u;
    auto& brushes=brushCache();
    auto it=brushes.find(argb);
    if(it==brushes.end())it=brushes.emplace(argb,new Gdiplus::SolidBrush(color(argb))).first;
    return *it->second;
}
Gdiplus::Pen& Renderer::cachedPen(unsigned int argb,float width) {
    const unsigned int a=argb>>24;
    argb=(a>=248?0xFF000000u:(a/16u)*16u<<24)|(((argb>>16)&255u)&0xF8u)<<16|(((argb>>8)&255u)&0xF8u)<<8|(argb&255u)&0xF8u;
    const unsigned int scaled=(unsigned int)std::max(1.0f,std::round(width*2.0f));
    const unsigned long long key=(static_cast<unsigned long long>(argb)<<32)|scaled;
    auto& pens=penCache();
    auto it=pens.find(key);
    if(it==pens.end()) {
        auto* pen=new Gdiplus::Pen(color(argb),scaled/2.0f);
        pen->SetStartCap(Gdiplus::LineCapRound);pen->SetEndCap(Gdiplus::LineCapRound);
        it=pens.emplace(key,pen).first;
    }
    return *it->second;
}
Gdiplus::Font& Renderer::cachedFont(float size,bool bold) {
    const int scaled=(int)std::max(1.0f,std::round(size*10.0f));
    const int key=scaled*2+(bold?1:0);
    auto*& family=cachedFontFamily();if(!family)family=new Gdiplus::FontFamily(L"Segoe UI");
    auto& fonts=fontCache();
    auto it=fonts.find(key);
    if(it==fonts.end())it=fonts.emplace(key,new Gdiplus::Font(family,scaled/10.0f,bold?Gdiplus::FontStyleBold:Gdiplus::FontStyleRegular,Gdiplus::UnitPixel)).first;
    return *it->second;
}
Gdiplus::StringFormat& Renderer::cachedFormat(int alignment) {
    auto& formats=formatCache();
    const int index=std::clamp(alignment,0,2);
    if(!formats[index]) {
        formats[index]=new Gdiplus::StringFormat();
        formats[index]->SetAlignment(index==0?Gdiplus::StringAlignmentNear:index==2?Gdiplus::StringAlignmentFar:Gdiplus::StringAlignmentCenter);
        formats[index]->SetLineAlignment(Gdiplus::StringAlignmentCenter);
        formats[index]->SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
    }
    return *formats[index];
}
Gdiplus::StringFormat& Renderer::cachedTypoFormat(int alignment) {
    auto& formats=typoFormatCache();
    const int index=std::clamp(alignment,0,2);
    if(!formats[index]) {
        formats[index]=Gdiplus::StringFormat::GenericTypographic()->Clone();
        formats[index]->SetAlignment(index==0?Gdiplus::StringAlignmentNear:index==2?Gdiplus::StringAlignmentFar:Gdiplus::StringAlignmentCenter);
        formats[index]->SetLineAlignment(Gdiplus::StringAlignmentCenter);
        formats[index]->SetTrimming(Gdiplus::StringTrimmingNone);
        formats[index]->SetFormatFlags(formats[index]->GetFormatFlags()|Gdiplus::StringFormatFlagsNoClip|Gdiplus::StringFormatFlagsMeasureTrailingSpaces);
    }
    return *formats[index];
}
void Renderer::releaseCachedResources() {
    for(auto& item:staticTextCache()){delete item.second;}
    staticTextCache().clear();
    for(auto& item:fontCache()){delete item.second;}
    fontCache().clear();
    if(cachedFontFamily()){delete cachedFontFamily();cachedFontFamily()=nullptr;}
    for(auto& item:penCache()){delete item.second;}
    penCache().clear();
    for(auto& item:brushCache()){delete item.second;}
    brushCache().clear();
    for(auto*& format:formatCache()){delete format;format=nullptr;}
    for(auto*& format:typoFormatCache()){delete format;format=nullptr;}
}
unsigned int Renderer::themedText(unsigned int c) {
    if(!darkMode_)return c;
    const unsigned int a=c>>24,r=(c>>16)&255,g=(c>>8)&255,b=c&255;
    const float y=(.2126f*r+.7152f*g+.0722f*b)/255.0f;
    const float mix=std::clamp((.78f-y)*1.12f,0.0f,.88f);
    const auto lift=[&](unsigned int v){return (unsigned int)(v+(255-v)*mix);};
    return (a<<24)|(lift(r)<<16)|(lift(g)<<8)|lift(b);
}

float Animator::ease(float t,Ease kind) {
    t=std::clamp(t,0.0f,1.0f);
    switch(kind) {
    case Ease::Linear:return t;
    case Ease::OutCubic:return 1.0f-std::pow(1.0f-t,3.0f);
    case Ease::OutBack:{ const float c1=1.70158f,c3=c1+1.0f; return 1.0f+c3*std::pow(t-1.0f,3.0f)+c1*std::pow(t-1.0f,2.0f); }
    case Ease::InOutSine:return -(std::cos(PI*t)-1.0f)/2.0f;
    case Ease::OutElastic: if(t==0||t==1)return t; return std::pow(2.0f,-10.0f*t)*std::sin((t*10.0f-0.75f)*(2.0f*PI/3.0f))+1.0f;
    }
    return t;
}
void Animator::start(const std::string& key,float from,float to,float duration,Ease e) { tweens_[key]={from,to,std::max(.001f,duration),0,e}; }
float Animator::value(const std::string& key,float fallback) const {
    auto it=tweens_.find(key); if(it==tweens_.end())return fallback;
    const auto& t=it->second; const float u=std::min(1.0f,t.elapsed/t.duration); return t.from+(t.to-t.from)*ease(u,t.ease);
}
void Animator::update(float dt) { for(auto& p:tweens_) p.second.elapsed=std::min(p.second.duration,p.second.elapsed+dt); }

void ParticleSystem::burst(float x,float y,unsigned int tint,int count) {
    for(int i=0;i<count;++i) {
        const float a=(float)i/count*2*PI + (float)(rand()%100)*.001f;
        const float speed=35.0f+(float)(rand()%90);
        particles_.push_back({x,y,std::cos(a)*speed,std::sin(a)*speed-20.0f,0,0.55f+(rand()%50)*.01f,3.0f+(rand()%5),L'✦',tint});
    }
}
void ParticleSystem::update(float dt) {
    for(auto& p:particles_) { p.life+=dt; p.x+=p.vx*dt; p.y+=p.vy*dt; p.vy+=35.0f*dt; }
    particles_.erase(std::remove_if(particles_.begin(),particles_.end(),[](const Particle& p){return p.life>=p.maxLife;}),particles_.end());
}
void Button::update(float dt,bool over) { hover += ((over?1.0f:0.0f)-hover)*std::min(1.0f,dt*12.0f); }
void Button::draw(Gdiplus::Graphics& g,const std::wstring&,float scale) const {
    Renderer r(&g); const float lift=hover*3.0f;
    RectF b{rect.x,rect.y-lift,rect.w,rect.h};
    r.rounded({b.x,b.y+5,b.w,b.h},16,0x240C1A35,0,0);
    r.rounded(b,16,color,alpha(color,255),alpha(color,80));
    r.text(label,{b.x+8,b.y,b.w-16,b.h},std::max(12.0f,16.0f*scale),0xFFFFFFFF,true,1);
}

void Renderer::rounded(const RectF& r,float radius,unsigned int fill,unsigned int outline,unsigned int shadow) {
    if(r.w<=0.0f||r.h<=0.0f)return;
    auto& g=*graphics_;
    const float rad=std::clamp(radius,0.0f,std::min(r.w,r.h)*.5f);
    if(shadow) {
        const unsigned int sA=(shadow>>24)&255u;
        if(sA>0) {
            // Concentric spread >= vertical shift keeps shadows wrapped cleanly around rounded corners.
            const unsigned int outerAlpha=std::clamp(sA*28u/100u,1u,255u);
            const unsigned int innerAlpha=std::clamp(sA*52u/100u,1u,255u);
            Gdiplus::GraphicsPath outerPath,innerPath;
            roundedPath(outerPath,{r.x-3.5f,r.y-1.0f,r.w+7.0f,r.h+6.0f},rad+3.5f);
            g.FillPath(&cachedBrush(alpha(shadow,(unsigned char)outerAlpha)),&outerPath);
            roundedPath(innerPath,{r.x-1.5f,r.y-0.5f,r.w+3.0f,r.h+3.0f},rad+1.5f);
            g.FillPath(&cachedBrush(alpha(shadow,(unsigned char)innerAlpha)),&innerPath);
        }
    }
    Gdiplus::GraphicsPath path;
    roundedPath(path,r,rad);
    if((fill>>24)!=0)g.FillPath(&cachedBrush(themeSurface(fill)),&path);
    if((outline>>24)!=0)g.DrawPath(&cachedPen(themeOutline(outline),1.2f),&path);
}
void Renderer::text(const std::wstring& s,const RectF& r,float size,unsigned int c,bool bold,int alignment) {
    graphics_->DrawString(s.c_str(),(INT)s.size(),&cachedFont(size,bold),Gdiplus::RectF(r.x,r.y,r.w,r.h),&cachedFormat(alignment),&cachedBrush(themedText(c)));
}
void Renderer::typoText(const std::wstring& s,const RectF& r,float size,unsigned int c,bool bold,int alignment) {
    const auto prevHint=graphics_->GetTextRenderingHint();
    graphics_->SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAlias);
    graphics_->DrawString(s.c_str(),(INT)s.size(),&cachedFont(size,bold),Gdiplus::RectF(r.x,r.y,r.w,r.h),&cachedTypoFormat(alignment),&cachedBrush(themedText(c)));
    graphics_->SetTextRenderingHint(prevHint);
}
void Renderer::staticText(const std::wstring& s,const RectF& r,float size,unsigned int c,bool bold,int alignment) {
    const StaticTextKey key{s,(int)std::round(size*10.0f),themedText(c),(int)std::ceil(r.w),(int)std::ceil(r.h),std::clamp(alignment,0,2),bold};
    auto& cache=staticTextCache();
    auto it=cache.find(key);
    if(it==cache.end()) {
        const int width=std::max(1,(int)std::ceil(r.w)),height=std::max(1,(int)std::ceil(r.h));
        auto* bitmap=new Gdiplus::Bitmap(width,height,PixelFormat32bppPARGB);
        Gdiplus::Graphics textGraphics(bitmap);
        textGraphics.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
        textGraphics.Clear(Gdiplus::Color(0,0,0,0));
        textGraphics.DrawString(s.c_str(),(INT)s.size(),&cachedFont(size,bold),Gdiplus::RectF(0,0,(float)width,(float)height),&cachedFormat(alignment),&cachedBrush(themedText(c)));
        it=cache.emplace(key,bitmap).first;
    }
    graphics_->DrawImage(it->second,r.x,r.y,r.w,r.h);
}
Gdiplus::SizeF Renderer::measureText(const std::wstring& s,float size,bool bold) {
    Gdiplus::RectF bounds;
    graphics_->MeasureString(s.c_str(),(INT)s.size(),&cachedFont(size,bold),Gdiplus::PointF(0,0),
                             Gdiplus::StringFormat::GenericTypographic(),&bounds);
    return {bounds.Width,bounds.Height};
}
Gdiplus::SizeF Renderer::measureTypoText(const std::wstring& s,float size,bool bold) {
    Gdiplus::RectF bounds;
    graphics_->MeasureString(s.c_str(),(INT)s.size(),&cachedFont(size,bold),Gdiplus::PointF(0,0),
                             &cachedTypoFormat(0),&bounds);
    return {bounds.Width,bounds.Height};
}
void Renderer::line(float x1,float y1,float x2,float y2,unsigned int c,float w) { graphics_->DrawLine(&cachedPen(themedText(c),w),x1,y1,x2,y2); }
void Renderer::circle(float x,float y,float rad,unsigned int fill,unsigned int outline,float ow) {
    graphics_->FillEllipse(&cachedBrush(themeSurface(fill)),x-rad,y-rad,rad*2,rad*2);
    if(outline)graphics_->DrawEllipse(&cachedPen(themedText(outline),ow),x-rad,y-rad,rad*2,rad*2);
}

void SetupScene::draw(Application& app,Renderer& renderer) const { app.drawSetup(renderer); }
void GameScene::reset() {
    endState_=GameEndState::Playing;
    stateTime_=0.0f;
    winningLines_.clear();
    lineSymbol_=0;
    lineColor_=0xFF65A9F3;
    drawResult_=false;
    confettiFired_=false;
    buttonsStarted_=false;
    boardWobble_=0.0f;
    started_=false;
}
void GameScene::advance(Application& app,float dt) {
    if(app.scene_!=Scene::Game||app.selectedGame_<0)return;
    const auto& game=*app.games_[app.selectedGame_];
    if(game.status()==(int)bgf::GameStatus::IN_PROGRESS)return;

    if(!started_) {
        started_=true;
        app.beginEndSequence();
        drawResult_=game.status()==(int)bgf::GameStatus::DRAW;
        lineSymbol_=game.status()==(int)bgf::GameStatus::LOSE?app.loserSymbol_:game.currentSymbol();
        lineColor_=game.status()==(int)bgf::GameStatus::LOSE?0xFFE85C68:game.info().accent;
        winningLines_.clear();
        if(!drawResult_)winningLines_=game.findWinningLines(game.displayMatrix(),lineSymbol_);
        stateTime_=0.0f;
        endState_=GameEndState::Playing;
    }

    if(endState_==GameEndState::Playing) {
        float finalPieceAge=0.0f;
        for(float age:app.cellAge_)if(age>=0.0f)finalPieceAge=std::max(finalPieceAge,age);
        const float pieceDuration=game.gravity()?0.55f:0.34f;
        if(finalPieceAge<pieceDuration)return;
        if(drawResult_) {
            endState_=GameEndState::Hold;
            stateTime_=0.0f;
            boardWobble_=0.0f;
        } else if(!winningLines_.empty()) {
            endState_=GameEndState::WinLine;
            stateTime_=0.0f;
            app.animator_.start("endLine",0.0f,1.0f,0.7f,Ease::OutCubic);
        } else {
            endState_=GameEndState::Hold;
            stateTime_=0.0f;
        }
        return;
    }

    stateTime_+=dt;
    if(endState_==GameEndState::WinLine&&stateTime_>=0.7f) {
        endState_=GameEndState::Hold;
        stateTime_=0.0f;
    } else if(endState_==GameEndState::Hold) {
        boardWobble_=stateTime_;
        const float holdDuration=drawResult_?0.65f:0.4f;
        if(stateTime_>=holdDuration) {
            endState_=GameEndState::ResultPopup;
            stateTime_=0.0f;
            app.animator_.start("resultScale",0.6f,1.0f,0.48f,Ease::OutBack);
            if(!confettiFired_) {
                const RectF card{app.width_*.16f,app.height_*.025f,app.width_*.68f,app.height_*.17f};
                app.particles_.burst(card.x+card.w*.5f,card.y+card.h*.5f,game.info().accent,46);
                confettiFired_=true;
            }
        }
    } else if(endState_==GameEndState::ResultPopup) {
        if(stateTime_>=0.45f&&!buttonsStarted_) {
            app.animator_.start("resultButtons",0.0f,1.0f,0.28f,Ease::OutCubic);
            buttonsStarted_=true;
        }
    }
}
void GameScene::draw(Application& app,Renderer& renderer) const { app.drawGame(renderer); }
void ResultOverlay::draw(Application& app,Renderer& renderer) const { app.drawResult(renderer); }

Application::Application() : games_(makeGames()) { QueryPerformanceFrequency(&qpcFrequency_); QueryPerformanceCounter(&qpcLast_); }
Application::~Application() {
    if(hwnd_)KillTimer(hwnd_,1);
    backBuffer_.reset();
    Renderer::releaseCachedResources();
    if(gdiplusToken_)Gdiplus::GdiplusShutdown(gdiplusToken_);
}
bool Application::create(HINSTANCE instance) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    Gdiplus::GdiplusStartupInput input; if(Gdiplus::GdiplusStartup(&gdiplusToken_,&input,nullptr)!=Gdiplus::Ok)return false;
    dpi_=GetDpiForSystem();
    WNDCLASSEXW wc{}; wc.cbSize=sizeof(wc); wc.style=CS_HREDRAW|CS_VREDRAW; wc.lpfnWndProc=WindowProc; wc.hInstance=instance; wc.hCursor=LoadCursor(nullptr,IDC_ARROW); wc.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(IDI_APP_ICON)); wc.hIconSm=wc.hIcon; wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH); wc.lpszClassName=L"BoardGamesPlayfulWindow";
    RegisterClassExW(&wc);
    RECT r{0,0,(LONG)(1280.0f*dpi_/96.0f),(LONG)(800.0f*dpi_/96.0f)}; AdjustWindowRectEx(&r,WS_OVERLAPPEDWINDOW,FALSE,0);
    hwnd_=CreateWindowExW(0,wc.lpszClassName,L"Little Board Games Club",WS_OVERLAPPEDWINDOW|WS_VISIBLE,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,instance,this);
    if(!hwnd_)return false;
    GetClientRect(hwnd_,&r); width_=r.right; height_=r.bottom; resizeBuffer(); menuScene_.reset(*this); SetTimer(hwnd_,1,10,nullptr);
    return true;
}
int Application::run() { MSG msg{}; while(GetMessageW(&msg,nullptr,0,0)>0) { TranslateMessage(&msg); DispatchMessageW(&msg); } return (int)msg.wParam; }
void Application::resizeBuffer() { if(width_>0&&height_>0) backBuffer_=std::make_unique<Gdiplus::Bitmap>(width_,height_,PixelFormat32bppPARGB); }
LRESULT CALLBACK Application::WindowProc(HWND h,UINT m,WPARAM w,LPARAM l) {
    Application* app=reinterpret_cast<Application*>(GetWindowLongPtrW(h,GWLP_USERDATA));
    if(m==WM_NCCREATE) { auto* cs=reinterpret_cast<CREATESTRUCTW*>(l); app=static_cast<Application*>(cs->lpCreateParams); SetWindowLongPtrW(h,GWLP_USERDATA,(LONG_PTR)app); app->hwnd_=h; }
    return app?app->handleMessage(m,w,l):DefWindowProcW(h,m,w,l);
}
LRESULT Application::handleMessage(UINT m,WPARAM w,LPARAM l) {
    switch(m) {
    case WM_SIZE: width_=LOWORD(l); height_=HIWORD(l); resizeBuffer(); InvalidateRect(hwnd_,nullptr,FALSE); return 0;
    case WM_TIMER: tick(); InvalidateRect(hwnd_,nullptr,FALSE); return 0;
    case WM_MOUSEMOVE: onMouseMove((float)GET_X_LPARAM(l),(float)GET_Y_LPARAM(l)); return 0;
    case WM_MOUSEWHEEL: if(scene_==Scene::Menu)menuScene_.mouseWheel(*this,GET_WHEEL_DELTA_WPARAM(w)); return 0;
    case WM_LBUTTONDOWN: mouseDown_=true; SetCapture(hwnd_); onClick((float)GET_X_LPARAM(l),(float)GET_Y_LPARAM(l)); return 0;
    case WM_LBUTTONUP: mouseDown_=false; ReleaseCapture(); return 0;
    case WM_CHAR: onCharacter((wchar_t)w); return 0;
    case WM_KEYDOWN: onKey(w); return 0;
    case WM_PAINT: { PAINTSTRUCT ps; HDC dc=BeginPaint(hwnd_,&ps); paint(dc); EndPaint(hwnd_,&ps); return 0; }
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd_,m,w,l);
}
void Application::tick() {
    LARGE_INTEGER now; QueryPerformanceCounter(&now);
    float dt=qpcFrequency_.QuadPart?float(now.QuadPart-qpcLast_.QuadPart)/float(qpcFrequency_.QuadPart):.016f; qpcLast_=now; dt=std::clamp(dt,0.0f,.05f); clock_+=dt; caretBlink_=std::fmod(caretBlink_+dt,1.0f);
    fpsWindow_+=dt;++fpsFrames_;
    if(fpsWindow_>=.5f){fps_=fpsFrames_/fpsWindow_;fpsFrames_=0;fpsWindow_=0.0f;}
    animator_.update(dt); particles_.update(dt); transition_=std::min(1.0f,transition_+dt*2.5f); invalidShake_=std::max(0.0f,invalidShake_-dt*4.5f);
    for(auto& age:cellAge_)if(age>=0)age+=dt;
    for(auto& popup:popups_)popup.second+=dt;
    popups_.erase(std::remove_if(popups_.begin(),popups_.end(),[](const auto& p){return p.second>1.0f;}),popups_.end());
    if(scene_==Scene::Game&&selectedGame_>=0) {
        auto& game=*games_[selectedGame_]; updateBoardAnimations();
        if(game.status()==(int)bgf::GameStatus::IN_PROGRESS&&!game.humanTurn()) {
            aiDelay_+=dt;
            if(aiDelay_>.35f) { aiDelay_=0; if(game.stepAI()) { particles_.burst(width_*.48f,height_*.46f,game.info().accent,8); updateBoardAnimations(); } }
        } else aiDelay_=0;
        gameScene_.advance(*this,dt);
    }
    else if(scene_==Scene::Menu)menuScene_.update(*this,dt);
    if(scene_==Scene::Setup) {
        setupHoverAmount_+=((hoverSetupChoice_>=0?1.0f:0.0f)-setupHoverAmount_)*std::min(1.0f,dt*12.0f);
        setupStartHover_+=((hoverSetupStart_?1.0f:0.0f)-setupStartHover_)*std::min(1.0f,dt*12.0f);
    } else {
        setupHoverAmount_*=std::max(0.0f,1.0f-dt*8.0f);
        setupStartHover_*=std::max(0.0f,1.0f-dt*8.0f);
    }
}
void Application::paint(HDC hdc) {
    if(!backBuffer_)return;
    Renderer::setDarkMode(darkMode_);
    Gdiplus::Graphics g(backBuffer_.get()); g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias); g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic); g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
    Renderer r(&g); if(scene_!=Scene::Menu)drawAtmosphere(r);
    const float easedTransition=Animator::ease(transition_,Ease::OutCubic);
    const auto sceneState=g.Save(); g.TranslateTransform((1.0f-easedTransition)*26.0f,0.0f);
    if(scene_==Scene::Menu)menuScene_.draw(*this,r); else if(scene_==Scene::Setup)setupScene_.draw(*this,r); else gameScene_.draw(*this,r);
    g.Restore(sceneState);
    if(transition_<1.0f) { const unsigned int veilColor=darkMode_?0xFF182234:0xFFF7F9FF; Gdiplus::SolidBrush veil(color(alpha(veilColor,(BYTE)((1.0f-easedTransition)*165)))); g.FillRectangle(&veil,0,0,width_,height_); }
    if(scene_!=Scene::Menu)for(const auto& p:particles_.particles()) {
        const float a=std::max(0.0f,1.0f-p.life/p.maxLife);
        g.DrawString(&p.glyph,1,&Renderer::cachedFont(p.size,true),Gdiplus::PointF(p.x,p.y),&Renderer::cachedBrush(Renderer::themedText(alpha(p.color,(BYTE)(a*220)))));
    }
    Gdiplus::Graphics target(hdc); target.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic); target.DrawImage(backBuffer_.get(),0,0,width_,height_);
}
void Application::drawAtmosphere(Renderer& r) {
    auto& g=r.graphics(); const unsigned int start=darkMode_?0xFF151D2B:0xFFF7F9FF,end=darkMode_?0xFF202D43:0xFFEAF2FF;
    Gdiplus::LinearGradientBrush bg(Gdiplus::Point(0,0),Gdiplus::Point(width_,height_),color(start),color(end)); g.FillRectangle(&bg,0,0,width_,height_);
    const float glowCx=width_*.88f,glowCy=height_*.10f;
    const float maxR=std::max(width_,height_)*.40f;
    for(int ring=20;ring>=0;--ring) {
        const float radius=maxR*(.12f+ring*.044f);
        g.FillEllipse(&Renderer::cachedBrush(alpha(darkMode_?0xFF5B8DE0:0xFFFFFFFF,darkMode_?2:2)),
                      glowCx-radius,glowCy-radius,radius*2.0f,radius*2.0f);
    }
    const wchar_t* glyphs[]={L"×",L"○",L"◇",L"✦",L"+"};
    for(int i=0;i<15;++i) { float x=std::fmod((i*179.0f+std::sin(clock_*.45f+i)*34.0f),std::max(1.0f,(float)width_)); float y=std::fmod(i*113.0f+clock_*(8.0f+i%4),std::max(1.0f,(float)height_)); const float size=22.0f+(i%4)*9.0f; const unsigned int c=(i%2)?0x1C6A84D9:0x1EBB7BCC; r.text(glyphs[i%5],{x,y,size*1.6f,size*1.5f},size,c,true,1); }
}
void Application::drawSetup(Renderer& r) {
    if(selectedGame_<0)return;
    const GameInfo info=games_[selectedGame_]->info();
    const SetupLayout layout=setupScene_.layout((float)width_,(float)height_);
    const float intro=std::clamp(animator_.value("setupIntro",1.0f),0.0f,1.0f);
    const float slide=(1.0f-intro)*24.0f;
    const bool dark=darkMode_;
    const unsigned int primary=dark?0xFFF3F6FC:0xFF263750;
    const unsigned int secondary=dark?0xFFA9B8D0:0xFF687891;
    const unsigned int surface=dark?0xFF1F2A3C:0xFFFCFDFF;
    const unsigned int inset=dark?0xFF141D2B:0xFFF2F5FB;
    const unsigned int cardBorder=dark?0x80515E75:0xFFDCE4F0;
    const unsigned int subtleBorder=dark?0x68515E75:0xFFDCE3EF;

    const auto saved=r.graphics().Save();
    const auto prevHint=r.graphics().GetTextRenderingHint();
    if(intro<1.0f)r.graphics().SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAlias);
    r.graphics().TranslateTransform(0.0f,slide);
    if(hoverSetupBack_)
        r.rounded(layout.back,10,dark?0x3A5B7399:0x90E6EDF8,subtleBorder);
    r.text(L"←  ALL GAMES",{layout.back.x+10.0f,layout.back.y,layout.back.w-20.0f,layout.back.h},
           13.5f,hoverSetupBack_?primary:secondary,true,0);
    r.text(L"Choose your players",layout.title,std::clamp(height_*.054f,28.0f,38.0f),primary,true,0);
    r.text(info.title+L"  ·  "+info.subtitle,layout.subtitle,15.0f,secondary,false,0);

    for(int i=0;i<2;++i) {
        const RectF card=layout.playerCards[i];
        const float entry=Animator::ease(std::clamp((intro-i*.10f)/.72f,0.0f,1.0f),Ease::OutBack);
        const float alphaFactor=std::clamp(entry,0.0f,1.0f);
        const unsigned char fullAlpha=(unsigned char)(alphaFactor*255.0f);
        const auto cardState=r.graphics().Save();
        r.graphics().TranslateTransform(card.x+card.w*.5f,card.y+card.h*.5f);
        r.graphics().ScaleTransform(.94f+.06f*entry,.94f+.06f*entry);
        r.graphics().TranslateTransform(-(card.x+card.w*.5f),-(card.y+card.h*.5f));

        r.rounded(card,20,surface,cardBorder,dark?0x30050B16:0x1E0D2042);
        r.rounded(layout.playerBadges[i],12,alpha(info.accent,fullAlpha));
        r.text(i==0?L"01":L"02",layout.playerBadges[i],15.0f,0xFFFFFFFF,true,1);
        r.text(i==0?L"PLAYER ONE":L"PLAYER TWO",layout.playerHeaders[i],12.5f,primary,true,0);
        r.text(i==0?L"Choose a name and a style":L"Pick a rival or teammate",
               layout.playerSubheaders[i],12.0f,secondary,false,0);

        const RectF pill=layout.turnPills[i];
        if(i==0) {
            r.rounded(pill,9,alpha(info.accent,(unsigned char)(alphaFactor*34.0f)),
                      alpha(info.accent,(unsigned char)(alphaFactor*110.0f)));
            r.text(L"PLAYS FIRST",pill,10.0f,info.accent,true,1);
        } else {
            r.rounded(pill,9,inset,subtleBorder);
            r.text(L"PLAYS SECOND",pill,10.0f,secondary,true,1);
        }

        r.text(L"PLAYER NAME",layout.nameLabels[i],11.0f,secondary,true,0);
        if(editingName_==i)
            r.text(L"TYPING  ·  TAB TO SWITCH",layout.nameLabels[i],10.5f,info.accent,true,2);
        else if(hoverSetupName_==i)
            r.text(L"CLICK TO EDIT",layout.nameLabels[i],10.5f,secondary,true,2);

        const RectF field=layout.nameFields[i];
        const unsigned int fieldFill=editingName_==i?(dark?0xFF263449:0xFFF3F7FF):inset;
        const unsigned int fieldBorder=editingName_==i?info.accent:
            (hoverSetupName_==i?(dark?0xFF5E7AA3:0xFFB0C0D8):(dark?0x80515E75:0xFFD8E0EC));
        r.rounded(field,12,fieldFill,fieldBorder,
                  editingName_==i?alpha(info.accent,(unsigned char)(alphaFactor*38.0f)):0);
        const std::wstring name=widen(setup_.names[i]);
        const bool blink=editingName_==i&&caretBlink_<.55f;
        const RectF textBox{field.x+15.0f,field.y+2.0f,field.w-30.0f,field.h-4.0f};
        if(name.empty()) {
            const std::wstring placeholder=i==0?L"Player 1":L"Player 2";
            if(editingName_==i) {
                if(blink)r.text(L"▏",textBox,17.0f,info.accent,false,0);
                r.text(placeholder,{textBox.x+9.0f,textBox.y,textBox.w-9.0f,textBox.h},17.0f,
                       alpha(secondary,135),false,0);
            } else {
                r.text(placeholder,textBox,17.0f,alpha(secondary,135),false,0);
            }
        } else {
            r.text(name+(blink?L"▏":L""),textBox,17.0f,primary,false,0);
        }

        r.text(L"PLAYER TYPE",layout.typeLabels[i],11.0f,secondary,true,0);
        const wchar_t* labels[]={L"HUMAN",L"RANDOM",L"SMART AI"};
        for(int type=0;type<3;++type) {
            const RectF option=layout.typeOptions[i][type];
            const bool active=(int)setup_.types[i]==type;
            const bool hovered=hoverSetupChoice_==i*3+type;
            const float hoverAmount=hovered?setupHoverAmount_:0.0f;
            if(active) {
                r.rounded(option,12,alpha(info.accent,fullAlpha),
                          alpha(0xFFFFFFFF,(unsigned char)(alphaFactor*45.0f)),
                          alpha(info.accent,(unsigned char)(alphaFactor*48.0f)));
            } else {
                r.rounded(option,12,
                          hovered?alpha(info.accent,(unsigned char)(22.0f+hoverAmount*26.0f)):inset,
                          hovered?alpha(info.accent,(unsigned char)(110.0f+hoverAmount*120.0f)):subtleBorder);
            }
            r.text(labels[type],{option.x+4.0f,option.y,option.w-8.0f,option.h},12.0f,
                   active?0xFFFFFFFF:(hovered?primary:secondary),true,1);
        }

        const RectF note=layout.modeNotes[i];
        r.rounded(note,10,dark?0xAA141D2B:0xFFF2F5FA,dark?0x45515E75:0xFFE3E9F3);
        r.circle(note.x+16.0f,note.y+note.h*.5f,3.5f,alpha(info.accent,(unsigned char)(alphaFactor*230.0f)));
        const wchar_t* modeNote=setup_.types[i]==PlayerChoice::Random?L"Random bot  ·  Picks valid moves at random":
            setup_.types[i]==PlayerChoice::Smart?L"Smart AI  ·  Evaluates moves to challenge you":
            L"Human player  ·  Click the board on your turn";
        r.text(modeNote,{note.x+28.0f,note.y,note.w-38.0f,note.h},11.5f,secondary,false,0);

        r.graphics().Restore(cardState);
    }

    const float buttonAlpha=std::clamp((intro-.25f)/.55f,0.0f,1.0f);
    RectF start=layout.start;
    start.y-=setupStartHover_*2.5f;
    r.rounded(start,16,alpha(info.accent,(unsigned char)(buttonAlpha*255.0f)),
              alpha(0xFFFFFFFF,(unsigned char)(buttonAlpha*(38.0f+setupStartHover_*30.0f))),
              alpha(info.accent,(unsigned char)(buttonAlpha*(60.0f+setupStartHover_*35.0f))));
    r.text(L"LET’S PLAY!  →",start,16.5f,alpha(0xFFFFFFFF,(unsigned char)(buttonAlpha*255.0f)),true,1);
    r.text(L"Click a name to edit  ·  TAB switches players  ·  ENTER starts match",
           layout.hint,12.0f,secondary,false,1);
    r.graphics().SetTextRenderingHint(prevHint);
    r.graphics().Restore(saved);
}

SetupLayout SetupScene::layout(float width,float height) const {
    SetupLayout result;
    const float margin=std::clamp(width*.055f,24.0f,64.0f);
    const float contentW=std::min(width-2.0f*margin,1040.0f);
    const float contentX=(width-contentW)*.5f;
    const float gap=std::clamp(contentW*.026f,16.0f,28.0f);
    const float cardWidth=(contentW-gap)*.5f;

    const float titleH=std::clamp(height*.068f,34.0f,50.0f);
    const float subtitleH=22.0f;
    const float headerGap=std::clamp(height*.036f,18.0f,34.0f);

    const float pad=std::clamp(cardWidth*.05f,18.0f,24.0f);
    const float cardHeaderH=40.0f;
    const float labelH=16.0f;
    const float fieldH=std::clamp(height*.06f,40.0f,48.0f);
    const float optionH=std::clamp(height*.06f,40.0f,48.0f);
    const float noteH=34.0f;
    const float cardHeight=22.0f+cardHeaderH+18.0f+labelH+6.0f+fieldH+18.0f+labelH+8.0f+optionH+14.0f+noteH+20.0f;

    const float cardsToStartGap=std::clamp(height*.042f,20.0f,36.0f);
    const float startH=std::clamp(height*.07f,46.0f,56.0f);
    const float startToHintGap=14.0f;
    const float hintH=20.0f;

    const float blockH=titleH+4.0f+subtitleH+headerGap+cardHeight+cardsToStartGap+startH+startToHintGap+hintH;
    const float topSafe=68.0f;
    const float blockTop=std::max(topSafe,(height-blockH)*.44f);

    result.back={margin,20.0f,152.0f,34.0f};
    result.title={contentX,blockTop,contentW,titleH};
    result.subtitle={contentX,result.title.y+result.title.h+4.0f,contentW,subtitleH};

    const float cardY=result.subtitle.y+result.subtitle.h+headerGap;
    for(int i=0;i<2;++i) {
        const float x=contentX+i*(cardWidth+gap);
        const float innerW=cardWidth-2.0f*pad;
        result.playerCards[i]={x,cardY,cardWidth,cardHeight};
        result.playerBadges[i]={x+pad,cardY+22.0f,42.0f,cardHeaderH};
        const float textX=x+pad+42.0f+14.0f;
        const float pillW=108.0f;
        const float headerTextW=std::max(80.0f,x+cardWidth-pad-pillW-10.0f-textX);
        result.playerHeaders[i]={textX,cardY+22.0f,headerTextW,19.0f};
        result.playerSubheaders[i]={textX,cardY+42.0f,headerTextW,18.0f};
        result.turnPills[i]={x+cardWidth-pad-pillW,cardY+28.0f,pillW,26.0f};

        const float nameLabelY=cardY+22.0f+cardHeaderH+18.0f;
        result.nameLabels[i]={x+pad,nameLabelY,innerW,labelH};
        result.nameFields[i]={x+pad,nameLabelY+labelH+6.0f,innerW,fieldH};

        const float typeLabelY=result.nameFields[i].y+result.nameFields[i].h+18.0f;
        result.typeLabels[i]={x+pad,typeLabelY,innerW,labelH};

        const float optionGap=10.0f;
        const float optionY=typeLabelY+labelH+8.0f;
        const float optionWidth=(innerW-2.0f*optionGap)/3.0f;
        for(int type=0;type<3;++type)
            result.typeOptions[i][type]={x+pad+type*(optionWidth+optionGap),optionY,optionWidth,optionH};

        result.modeNotes[i]={x+pad,optionY+optionH+14.0f,innerW,noteH};
    }

    const float startW=std::clamp(contentW*.36f,260.0f,360.0f);
    const float startY=cardY+cardHeight+cardsToStartGap;
    result.start={(width-startW)*.5f,startY,startW,startH};
    result.hint={contentX,startY+startH+startToHintGap,contentW,hintH};
    return result;
}
RectF Application::boardRect() const {
    const float left=width_*.045f, top=height_*.205f, maxW=width_*.61f, maxH=height_*.70f;
    if(selectedGame_<0)return {};
    const auto& game=*games_[selectedGame_]; const float cell=std::min(maxW/game.columns(),maxH/game.rows());
    const float w=cell*game.columns(),h=cell*game.rows(); return {left+(maxW-w)*.5f,top+(maxH-h)*.5f,w,h};
}
RectF Application::gameBackRect() const {
    return {width_*.045f,height_*.035f,210.0f,34.0f};
}
RectF Application::resultBoxRect() const {
    const float boxH=std::max(132.0f,height_*.17f);
    return {width_*.15f,height_*.02f,width_*.70f,boxH};
}
RectF Application::trayButtonRect(int index,int count,int perRow) const {
    const float sx=width_*.72f,sw=width_*.23f,gap=7.0f;
    const float trayTop=height_*.545f,trayHintY=height_*.755f-6.0f;
    const int rows=std::max(1,(count+std::max(1,perRow)-1)/std::max(1,perRow));
    const float availW=std::max(40.0f,sw-48.0f-gap*std::max(0,perRow-1));
    const float availH=std::max(40.0f,trayHintY-trayTop-gap*std::max(0,rows-1));
    const float box=std::min({39.0f,availW/std::max(1,perRow),availH/rows});
    const int row=index/std::max(1,perRow),col=index%std::max(1,perRow);
    return {sx+24.0f+col*(box+gap),trayTop+row*(box+gap),box,box};
}
bool Application::boardPoint(float x,float y,int& row,int& col) const {
    if(selectedGame_<0)return false; RectF b=boardRect(); const auto& game=*games_[selectedGame_];
    if(x<b.x||y<b.y||x>b.x+b.w||y>b.y+b.h)return false;
    const float cw=b.w/game.columns(),ch=b.h/game.rows(); col=(int)((x-b.x)/cw);row=(int)((y-b.y)/ch);
    return row>=0&&col>=0&&row<game.rows()&&col<game.columns()&&game.playable(row,col);
}
void Application::drawGame(Renderer& r) {
    if(selectedGame_<0)return; auto& game=*games_[selectedGame_]; const auto info=game.info();
    const RectF backRect=gameBackRect();
    if(hoverGameBack_)
        r.rounded(backRect,10,darkMode_?0x3A5B7399:0x90E6EDF8,darkMode_?0x68515E75:0xFFDCE3EF);
    r.text(L"←  BACK TO GAMES",{backRect.x+8.0f,backRect.y,backRect.w-16.0f,backRect.h},14,
           hoverGameBack_?(darkMode_?0xFFF3F6FC:0xFF263750):0xFF70809B,true,0);
    r.text(info.title,{width_*.045f,height_*.075f,width_*.57f,48},33,0xFF293B5A,true,0);
    r.text(info.subtitle,{width_*.047f,height_*.132f,width_*.55f,28},15,0xFF7182A1,false,0);
    RectF grid=boardRect(); if(invalidShake_>0)grid.x+=std::sin(clock_*55.0f)*invalidShake_*8.0f;
    auto destinations=game.legalDestinations(); auto origin=game.selectedOrigin();
    int hoverRow=-1,hoverCol=-1; POINT pt; GetCursorPos(&pt); ScreenToClient(hwnd_,&pt); boardPoint((float)pt.x,(float)pt.y,hoverRow,hoverCol);
    const float cw=grid.w/game.columns(),ch=grid.h/game.rows();
    if(game.gravity()&&game.humanTurn()&&game.status()==(int)bgf::GameStatus::IN_PROGRESS&&
       pt.x>=grid.x&&pt.x<=grid.x+grid.w&&pt.y>=grid.y-ch&&pt.y<=grid.y+grid.h)
        hoverCol=std::clamp((int)((pt.x-grid.x)/cw),0,game.columns()-1);
    const auto boardState=r.graphics().Save();
    const bool wobbling=gameScene_.state()==GameEndState::Hold&&game.status()==(int)bgf::GameStatus::DRAW&&gameScene_.stateTime()<.65f;
    if(wobbling) {
        const float t=gameScene_.stateTime()/.65f;
        const float angle=std::sin(t*2.0f*PI)*(1.0f-t)*4.0f;
        r.graphics().TranslateTransform(grid.x+grid.w*.5f,grid.y+grid.h*.5f);
        r.graphics().RotateTransform(angle);
        r.graphics().TranslateTransform(-(grid.x+grid.w*.5f),-(grid.y+grid.h*.5f));
    }
    for(int row=0;row<game.rows();++row)for(int col=0;col<game.columns();++col) {
        const float x=grid.x+col*cw,y=grid.y+row*ch; if(!game.playable(row,col))continue;
        const int value=game.cell(row,col); const bool empty=(value==0||value==' '||value=='.');
        const bool valid=std::find(destinations.begin(),destinations.end(),std::make_pair(row,col))!=destinations.end();
        const bool selected=origin&&origin->first==row&&origin->second==col;
        const bool hovered=(row==hoverRow&&col==hoverCol);
        RectF cellBox{x+3,y+3,cw-6,ch-6};
        if(selected)r.rounded(cellBox,13,darkMode_?alpha(info.accent,52):0xFFE7ECFF,info.accent,alpha(info.accent,70));
        else if(valid)r.rounded(cellBox,13,darkMode_?0x3661C6A4:0xFFEAF8F2,0xFF61C6A4,0);
        else if(hovered&&empty&&game.humanTurn())r.rounded(cellBox,13,darkMode_?0xFF28364D:0xFFF5F8FF,darkMode_?0xFF586E91:0xFFD5E0F2,0x160D2850);
        else r.rounded(cellBox,13,0xEBFFFFFF,0xFFE5EAF3,0x160D2850);
        if(empty&&hovered&&game.humanTurn()&&!origin) {
            const float cx=x+cw*.5f,cy=y+ch*.5f,rad=std::min(cw,ch)*.27f;
            const int preview=game.previewValue();
            if(game.roundMarks()) {
                const unsigned int discColor=preview=='X'?info.accent:0xFFFFB85E;
                r.circle(cx,cy,rad,alpha(discColor,70),alpha(discColor,120),2);
            }
            else if(preview=='X') { r.line(cx-rad*.65f,cy-rad*.65f,cx+rad*.65f,cy+rad*.65f,0x5581A0DE,3);r.line(cx+rad*.65f,cy-rad*.65f,cx-rad*.65f,cy+rad*.65f,0x5581A0DE,3); }
            else if(preview=='O')r.circle(cx,cy,rad*.66f,0x00FFFFFF,0x5581A0DE,3);
            else { const auto ghost=game.markText(preview); if(!ghost.empty())r.text(ghost,cellBox,std::min(cw,ch)*.45f,0x5581A0DE,true,1); }
        }
        if(!empty) {
            float age=(row*game.columns()+col<(int)cellAge_.size())?cellAge_[row*game.columns()+col]:1.0f;
            float scale=game.gravity()?1.0f:(age<0?1.0f:std::max(0.05f,Animator::ease(std::min(1.0f,age/.34f),Ease::OutBack)));
            bool isWinningCell=false;
            for(const auto& line:gameScene_.winningLines_)for(const auto& pos:line)if(pos.row==row&&pos.col==col)isWinningCell=true;
            const bool showingWin=gameScene_.state()==GameEndState::WinLine||gameScene_.state()==GameEndState::Hold||gameScene_.popupVisible();
            if(showingWin&&isWinningCell&&gameScene_.state()==GameEndState::WinLine) {
                const float bounce=std::clamp(gameScene_.stateTime()/.7f,0.0f,1.0f);
                scale*=1.0f+.18f*std::sin(bounce*PI);
            }
            const unsigned char markAlpha=(showingWin&&!isWinningCell)?95:255;
            float cx=x+cw*.5f,cy=y+ch*.5f;
            if(game.gravity()&&age>=0&&age<.55f) {
                const float startY=grid.y-ch*.4f,targetY=y+ch*.5f;
                if(age<.36f) {
                    const float fall=std::clamp(age/.36f,0.0f,1.0f);
                    cy=startY+(targetY-startY)*(fall*fall);
                } else {
                    const float b=(age-.36f)/.19f;
                    cy=targetY-std::sin(b*PI)*ch*.14f*(1.0f-b*.4f);
                }
            }
            float rad=std::min(cw,ch)*.31f*scale;
            if(game.roundMarks())r.circle(cx,cy,rad,alpha(value=='X'?info.accent:0xFFFFB85E,markAlpha),0x70FFFFFF,2);
            else if(value=='X') {
                const float draw=age<0?1.0f:std::clamp(age/.19f,0.0f,1.0f);
                auto stroke=[&](float x1,float y1,float x2,float y2,float progress) { r.line(x1,y1,x1+(x2-x1)*progress,y1+(y2-y1)*progress,alpha(info.accent,markAlpha),std::max(3.0f,rad*.18f)); };
                stroke(cx-rad,cy-rad,cx+rad,cy+rad,draw); if(draw>.48f)stroke(cx+rad,cy-rad,cx-rad,cy+rad,std::clamp((draw-.48f)/.52f,0.0f,1.0f));
            }
            else if(value=='O') {
                const float sweep=age<0?360.0f:std::clamp(age/.34f,0.0f,1.0f)*360.0f; Gdiplus::Pen pen(color(alpha(info.accent,markAlpha)),std::max(3.0f,rad*.19f)); pen.SetStartCap(Gdiplus::LineCapRound);pen.SetEndCap(Gdiplus::LineCapRound);r.graphics().DrawArc(&pen,cx-rad,cy-rad,rad*2,rad*2,-90,sweep);
            }
            else if(value=='#') r.text(L"?",cellBox,std::min(cw,ch)*.38f,0xFF9AA8C0,true,1);
            else { const auto label=game.markText(value); if(!label.empty())r.text(label,cellBox,std::min(cw,ch)*.52f,alpha(info.accent,markAlpha),true,1); }
        }
    }
    if(game.gravity()&&hoverCol>=0) {
        const float cx=grid.x+(hoverCol+.5f)*cw, cy=grid.y-ch*.17f, rad=std::min(cw,ch)*.27f;
        const unsigned int previewColor=game.currentSymbol()=='X'?info.accent:0xFFFFB85E;
        r.circle(cx,cy,rad,alpha(previewColor,150),alpha(previewColor,210),2);
    }
    if(!gameScene_.popupVisible()&&!gameScene_.winningLines_.empty()) {
        const float progress=gameScene_.state()==GameEndState::WinLine?animator_.value("endLine",0.0f):1.0f;
        drawWinningLines(r,grid,game,gameScene_.winningLines_,progress,gameScene_.lineSymbol_,gameScene_.lineColor_);
    }
    r.graphics().Restore(boardState);
    const float sx=width_*.72f,sw=width_*.23f;
    const float nowTop=height_*.205f,nowH=height_*.245f;
    r.rounded({sx,nowTop,sw,nowH},22,0xF9FFFFFF,0x45FFFFFF,0x180D2850);
    r.text(L"NOW PLAYING",{sx+24,nowTop+14.0f,sw-48,22},12,0xFF8492AA,true,0);
    if(game.status()==(int)bgf::GameStatus::IN_PROGRESS) {
        const wchar_t* sym=game.currentSymbol()==0?L"?":nullptr;
        std::wstring turn=game.currentName()+L"’s turn";
        if(sym)turn=sym;
        r.text(turn,{sx+24,nowTop+36.0f,sw-48,34},21,0xFF2D4164,true,0);
        const float badgeY=nowTop+72.0f;
        r.rounded({sx+24,badgeY,53,33},11,info.accent);
        const std::wstring badge=game.playerBadge();
        r.text(badge,{sx+24,badgeY,53,33},badge.size()>1?11.0f:18.0f,0xFFFFFFFF,true,1);
    } else r.text(endMessage_.empty()?L"Finishing the last move…":endMessage_,{sx+24,nowTop+38.0f,sw-48,52},18,0xFF2D4164,true,0);
    const std::wstring extras=game.extraInfo();
    if(!extras.empty())r.text(extras,{sx+24,nowTop+110.0f,sw-48,38},14.5f,0xFF647694,true,0);
    r.rounded({sx,height_*.48f,sw,height_*.32f},22,0xF9FFFFFF,0x45FFFFFF,0x180D2850);
    r.text(game.usesTray()?game.trayTitle():L"HOW TO PLAY",{sx+24,height_*.5f,sw-48,25},12,0xFF8492AA,true,0);
    if(game.usesTray()) {
        const auto options=game.choices(); const int count=(int)options.size(); const int perRow=game.trayColumns();
        for(int i=0;i<count;++i) {
            const RectF b=trayButtonRect(i,count,perRow);
            const bool active=selectedChoice_==options[i];
            const bool hovered=hoverChoice_==i&&!active;
            const std::wstring label=game.markText(options[i]);
            r.rounded(b,10,active?info.accent:(hovered?alpha(info.accent,34):(darkMode_?0xFF2A374E:0xFFF0F3F9)),
                      hovered?info.accent:(darkMode_?0x50515E75:0));
            r.text(label,b,std::min(15.0f,b.h*.44f),active?0xFFFFFFFF:(darkMode_?0xFFE2E8F5:0xFF526582),true,1);
        }
        if(count==0)r.text(L"No choices remain",{sx+24,height_*.57f,sw-48,30},14,0xFF7E8CA4,false,0);
        r.text(game.trayHint(),{sx+24,height_*.755f,sw-48,26},12,0xFF8794AA,false,0);
    } else {
        r.text(game.helpText(),{sx+24,height_*.55f,sw-48,70},16,0xFF526582,false,0);
    }
    r.text(L"ESC  ·  back to menu",{sx,height_*.87f,sw,26},12,0xFF8995AA,false,1);
    if(invalidShake_>0) r.text(L"Not a valid move — try another!",{sx,height_*.82f,sw,26},14,0xFFE16F74,true,1);
    for(const auto& popup:popups_) {
        float t=popup.second; const int row=popup.first.first,col=popup.first.second;
        RectF b = row<0 ? RectF{sx+sw*.17f+col*sw*.48f,height_*.36f-16-t*30,62,28} : RectF{grid.x+(col+.5f)*cw-24,grid.y+(row+.5f)*ch-30-t*34,48,30};
        r.text(L"+1",b,20,0xFFEF76B8,true,1);
    }
    if(gameScene_.popupVisible()) resultOverlay_.draw(*this,r);
}
void Application::drawResult(Renderer& r) {
    Gdiplus::SolidBrush shade(color(darkMode_?0x5410192Au:0x42182A46));
    r.graphics().FillRectangle(&shade,0,0,width_,height_);

    const RectF box=resultBoxRect();
    const float elapsed=gameScene_.stateTime_;
    float scale=animator_.value("resultScale",0.6f);
    if(elapsed>.48f)scale+=std::sin((elapsed-.48f)*PI*3.0f)*.018f*std::exp(-(elapsed-.48f)*5.0f);
    auto& g=r.graphics();
    const auto saved=g.Save();
    g.TranslateTransform(box.x+box.w*.5f,box.y+box.h*.5f);
    g.ScaleTransform(scale,scale);
    g.TranslateTransform(-(box.x+box.w*.5f),-(box.y+box.h*.5f));

    r.rounded(box,24,darkMode_?0xFF25334Au:0xFFFDFEFF,darkMode_?0xAA657898:0x90FFFFFF,darkMode_?0x60203050:0x50102750);
    r.text(L"MATCH COMPLETE",{box.x+20,box.y+9,box.w-40,20},11,0xFF8290A8,true,1);

    const std::wstring message=endMessage_.empty()?L"It's a draw!":endMessage_;
    float msgSize=22.0f;
    const float naturalW=r.measureTypoText(message,msgSize,true).Width;
    if(naturalW>box.w-48.0f&&naturalW>0.0f)msgSize*=((box.w-48.0f)/naturalW);
    const float totalWidth=r.measureTypoText(message,msgSize,true).Width;
    const float startX=box.x+(box.w-totalWidth)*.5f;
    const float staggerStart=.12f;
    float prevX=0.0f;
    for(size_t i=0;i<message.size();++i) {
        const float nextX=r.measureTypoText(message.substr(0,i+1),msgSize,true).Width;
        const float local=elapsed-staggerStart-(float)i*.032f;
        const float hop=local>0.0f&&local<.25f?std::sin(local/.25f*PI)*10.0f:0.0f;
        if(message[i]!=L' ')
            r.typoText(std::wstring(1,message[i]),{startX+prevX,box.y+28.0f-hop,std::max(nextX-prevX+4.0f,msgSize),36.0f},msgSize,0xFF293B5A,true,0);
        prevX=nextX;
    }

    float buttonsAlpha=gameScene_.buttonsStarted_?animator_.value("resultButtons",0.0f):0.0f;
    const float btnGap=18.0f;
    const float btnW=(box.w-48.0f-btnGap)*.5f;
    const RectF again{box.x+24.0f,box.y+box.h-44.0f,btnW,34.0f};
    const RectF back{again.x+btnW+btnGap,box.y+box.h-44.0f,btnW,34.0f};
    if(buttonsAlpha>0.0f) {
        const unsigned char a=(BYTE)(std::clamp(buttonsAlpha,0.0f,1.0f)*255.0f);
        const unsigned int accent=selectedGame_>=0?games_[selectedGame_]->info().accent:0xFF5C7AE8;
        r.rounded(again,12,alpha(accent,a),hoverResultBtn_==0?alpha(0xFFFFFFFF,a):0,
                  hoverResultBtn_==0?alpha(accent,(unsigned char)(a*.35f)):0);
        r.text(L"PLAY AGAIN",again,13,alpha(0xFFFFFFFF,a),true,1);
        r.rounded(back,12,alpha(darkMode_?(hoverResultBtn_==1?0xFF475974:0xFF3A4960):(hoverResultBtn_==1?0xFFE2E8F4:0xFFF0F3F9),a),
                  hoverResultBtn_==1?alpha(accent,a):0);
        r.text(L"BACK TO MENU",back,12,alpha(darkMode_?0xFFE7ECF5:0xFF526582,a),true,1);
    }
    g.Restore(saved);

    // Keep the winning stroke bright and on top of both the dimmer and popup.
    if(!gameScene_.winningLines_.empty()&&selectedGame_>=0)
        drawWinningLines(r,boardRect(),*games_[selectedGame_],gameScene_.winningLines_,1.0f,gameScene_.lineSymbol_,gameScene_.lineColor_);
}

void Application::drawWinningLines(Renderer& r,const RectF& grid,const IGameAdapter& game,
                                   const std::vector<WinningLine>& lines,float progress,
                                   int symbol,unsigned int strokeColor) const {
    (void)symbol;
    if(lines.empty()||game.rows()<=0||game.columns()<=0)return;
    const float cellW=grid.w/game.columns(),cellH=grid.h/game.rows();
    const float thickness=std::max(6.0f,std::min(cellW,cellH)*.095f);
    progress=std::clamp(progress,0.0f,1.0f);
    for(const auto& line:lines) {
        if(line.size()<2)continue;
        const auto& first=line.front(); const auto& last=line.back();
        const float x1=grid.x+(first.col+.5f)*cellW,y1=grid.y+(first.row+.5f)*cellH;
        const float x2=grid.x+(last.col+.5f)*cellW,y2=grid.y+(last.row+.5f)*cellH;
        const float endX=x1+(x2-x1)*progress,endY=y1+(y2-y1)*progress;
        auto stroke=[&](unsigned int c,float width) {
            Gdiplus::Pen pen(color(c),width);
            pen.SetStartCap(Gdiplus::LineCapRound);pen.SetEndCap(Gdiplus::LineCapRound);
            r.graphics().DrawLine(&pen,x1,y1,endX,endY);
        };
        stroke(alpha(strokeColor,42),thickness*3.1f);
        stroke(alpha(strokeColor,92),thickness*1.9f);
        stroke(alpha(strokeColor,220),thickness);
    }
}

void Application::beginEndSequence() {
    if(selectedGame_<0)return;
    const auto& game=*games_[selectedGame_];
    endMessage_=game.status()==(int)bgf::GameStatus::DRAW?L"It's a draw!":game.statusText();
    loserSymbol_=game.status()==(int)bgf::GameStatus::LOSE?game.currentSymbol():0;
}
void Application::beginGame() {
    if(selectedGame_<0)return;
    auto isBlank=[](const std::string& s){return std::all_of(s.begin(),s.end(),[](unsigned char c){return std::isspace(c)!=0;});};
    if(isBlank(setup_.names[0]))setup_.names[0]="Player 1";
    if(isBlank(setup_.names[1]))setup_.names[1]="Player 2";
    hoverSetupChoice_=-1;hoverSetupName_=-1;hoverSetupStart_=false;hoverSetupBack_=false;hoverGameBack_=false;hoverChoice_=-1;hoverResultBtn_=-1;setupHoverAmount_=0.0f;setupStartHover_=0.0f;
    games_[selectedGame_]->start(setup_); scene_=Scene::Game; transition_=0;banner_.clear();endMessage_.clear();loserSymbol_=0;gameScene_.reset();selectedChoice_=0;cellAge_.clear();previousCells_.clear();popups_.clear();oldScores_[0]=oldScores_[1]=-1;updateBoardAnimations();
}
void Application::backToMenu() {
    scene_=Scene::Menu;selectedGame_=-1;editingName_=-1;
    hoverSetupChoice_=-1;hoverSetupName_=-1;hoverSetupStart_=false;hoverSetupBack_=false;hoverGameBack_=false;hoverChoice_=-1;hoverResultBtn_=-1;setupHoverAmount_=0.0f;setupStartHover_=0.0f;
    banner_.clear();endMessage_.clear();gameScene_.reset();menuScene_.reset(*this);transition_=0;
}
void Application::updateBoardAnimations() {
    if(scene_!=Scene::Game||selectedGame_<0)return; auto& game=*games_[selectedGame_]; const int n=game.rows()*game.columns();
    std::vector<int> now(n); for(int r=0;r<game.rows();++r)for(int c=0;c<game.columns();++c)now[r*game.columns()+c]=game.cell(r,c);
    if((int)cellAge_.size()!=n) { cellAge_.assign(n,-1);previousCells_=now; }
    else for(int i=0;i<n;++i) {
        const int old=previousCells_[i],v=now[i];
        const bool oldEmpty=old==0||old==' '||old=='.';
        const bool newEmpty=v==0||v==' '||v=='.';
        if(oldEmpty&&!newEmpty){cellAge_[i]=0;particles_.burst(boardRect().x+(i%game.columns()+.5f)*boardRect().w/game.columns(),boardRect().y+(i/game.columns()+.5f)*boardRect().h/game.rows(),game.info().accent,6);}
        else if(!oldEmpty&&newEmpty){cellAge_[i]=-1.0f;}
    }
    previousCells_=std::move(now);
    const auto scores=game.scores();
    if(scores[0]>=0) {
        if(oldScores_[0]>=0&&scores[0]>oldScores_[0])popups_.push_back({{-1,0},0});
        if(oldScores_[1]>=0&&scores[1]>oldScores_[1])popups_.push_back({{-1,1},0});
        oldScores_[0]=scores[0];oldScores_[1]=scores[1];
    }
}
void Application::onMouseMove(float x,float y) {
    if(scene_==Scene::Menu)menuScene_.mouseMove(*this,x,y);
    else if(scene_==Scene::Setup) {
        const SetupLayout layout=setupScene_.layout((float)width_,(float)height_);
        const int prevChoice=hoverSetupChoice_;
        hoverSetupChoice_=-1;
        hoverSetupName_=-1;
        hoverSetupBack_=layout.back.contains(x,y);
        hoverSetupStart_=layout.start.contains(x,y);
        bool hand=hoverSetupBack_||hoverSetupStart_;
        bool textCursor=false;
        for(int i=0;i<2;++i) {
            if(layout.nameFields[i].contains(x,y)) { hoverSetupName_=i; textCursor=true; }
            for(int type=0;type<3;++type)if(layout.typeOptions[i][type].contains(x,y)) {
                hoverSetupChoice_=i*3+type;hand=true;
            }
        }
        if(hoverSetupChoice_>=0&&hoverSetupChoice_!=prevChoice)setupHoverAmount_=0.0f;
        SetCursor(LoadCursor(nullptr,textCursor?IDC_IBEAM:hand?IDC_HAND:IDC_ARROW));
    } else if(scene_==Scene::Game&&selectedGame_>=0) {
        const auto& game=*games_[selectedGame_];
        hoverGameBack_=false;hoverChoice_=-1;hoverResultBtn_=-1;
        bool hand=false;
        if(game.status()!=(int)bgf::GameStatus::IN_PROGRESS) {
            if(gameScene_.acceptsPopupInput()) {
                const RectF box=resultBoxRect();
                const float btnGap=18.0f,btnW=(box.w-48.0f-btnGap)*.5f;
                const RectF again{box.x+24.0f,box.y+box.h-44.0f,btnW,34.0f};
                const RectF back{again.x+btnW+btnGap,box.y+box.h-44.0f,btnW,34.0f};
                if(again.contains(x,y)){hoverResultBtn_=0;hand=true;}
                else if(back.contains(x,y)){hoverResultBtn_=1;hand=true;}
            }
        } else {
            if(gameBackRect().contains(x,y)){hoverGameBack_=true;hand=true;}
            if(game.humanTurn()) {
                if(game.usesTray()) {
                    const auto options=game.choices(); const int count=(int)options.size(); const int perRow=game.trayColumns();
                    for(int i=0;i<count;++i)if(trayButtonRect(i,count,perRow).contains(x,y)){hoverChoice_=i;hand=true;break;}
                }
                int row,col;
                if(boardPoint(x,y,row,col)) {
                    const int v=game.cell(row,col);
                    const bool empty=(v==0||v==' '||v=='.');
                    const auto destinations=game.legalDestinations();
                    const bool validDest=std::find(destinations.begin(),destinations.end(),std::make_pair(row,col))!=destinations.end();
                    if(empty||validDest||!destinations.empty()||(game.selectedOrigin()&&v==game.currentSymbol())||v==game.currentSymbol())
                        hand=true;
                }
            }
        }
        SetCursor(LoadCursor(nullptr,hand?IDC_HAND:IDC_ARROW));
    } else SetCursor(LoadCursor(nullptr,IDC_ARROW));
}
void Application::onClick(float x,float y) {
    if(scene_==Scene::Menu)menuScene_.click(*this,x,y);
    else if(scene_==Scene::Setup) {
        const SetupLayout layout=setupScene_.layout((float)width_,(float)height_);
        if(layout.back.contains(x,y)){backToMenu();return;}
        for(int i=0;i<2;++i) {
            if(layout.nameFields[i].contains(x,y)){editingName_=i;caretBlink_=0.0f;return;}
            for(int type=0;type<3;++type)if(layout.typeOptions[i][type].contains(x,y)) {
                setup_.types[i]=(PlayerChoice)type;editingName_=-1;return;
            }
        }
        if(layout.start.contains(x,y)){editingName_=-1;beginGame();return;}
        editingName_=-1;
    } else if(scene_==Scene::Game&&selectedGame_>=0) {
        auto& game=*games_[selectedGame_];
        if(game.status()!=(int)bgf::GameStatus::IN_PROGRESS) {
            if(!gameScene_.acceptsPopupInput())return;
            const RectF box=resultBoxRect();
            const float btnGap=18.0f,btnW=(box.w-48.0f-btnGap)*.5f;
            const RectF again{box.x+24.0f,box.y+box.h-44.0f,btnW,34.0f};
            const RectF back{again.x+btnW+btnGap,box.y+box.h-44.0f,btnW,34.0f};
            if(again.contains(x,y)){beginGame();return;}
            if(back.contains(x,y)){backToMenu();return;}
            return;
        }
        if(gameBackRect().contains(x,y)){backToMenu();return;}
        if(!game.humanTurn())return;
        if(game.usesTray()) {
            const auto options=game.choices(); const int count=(int)options.size(); const int perRow=game.trayColumns();
            for(int i=0;i<count;++i) {
                if(trayButtonRect(i,count,perRow).contains(x,y)){selectedChoice_=options[i];game.choose(options[i]);return;}
            }
        }
        int row,col;
        if(boardPoint(x,y,row,col)) { if(!game.clickCell(row,col))invalidShake_=1.0f; else { invalidShake_=0; if(game.usesTray())selectedChoice_=0; } }
    }
}
void Application::onCharacter(wchar_t ch) {
    if(scene_!=Scene::Setup||editingName_<0)return; auto& name=setup_.names[editingName_];
    if(ch==L'\b') { if(!name.empty())name.pop_back(); caretBlink_=0.0f; }
    else if(ch==127) {
        while(!name.empty()&&name.back()==' ')name.pop_back();
        while(!name.empty()&&name.back()!=' ')name.pop_back();
        caretBlink_=0.0f;
    }
    else if(ch>=32&&ch<127&&name.size()<18) { name.push_back((char)ch); caretBlink_=0.0f; }
}
void Application::onKey(WPARAM key) {
    if(key==VK_F1){debugOverlay_=!debugOverlay_;InvalidateRect(hwnd_,nullptr,FALSE);return;}
    if(scene_==Scene::Menu) { if(key!=VK_ESCAPE)menuScene_.key(*this,(int)key); return; }
    if(key=='D'&&editingName_<0){darkMode_=!darkMode_;Renderer::setDarkMode(darkMode_);transition_=0;InvalidateRect(hwnd_,nullptr,FALSE);}
    else if(key==VK_ESCAPE){if(scene_==Scene::Game||scene_==Scene::Setup)backToMenu();else PostMessageW(hwnd_,WM_CLOSE,0,0);}
    else if(scene_==Scene::Setup&&key==VK_TAB){
        if(GetKeyState(VK_SHIFT)<0)editingName_=editingName_==1?0:1;
        else editingName_=editingName_==0?1:0;
        caretBlink_=0.0f;
    }
    else if(key==VK_RETURN&&scene_==Scene::Setup){editingName_=-1;beginGame();}
}

} // namespace boardgui
