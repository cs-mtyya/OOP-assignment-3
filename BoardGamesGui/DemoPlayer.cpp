#include "GuiApp.h"

#include <algorithm>
#include <cmath>

namespace boardgui {
namespace {
constexpr float PI=3.1415926535f;
unsigned int withAlpha(unsigned int c,unsigned char a) { return (c&0x00FFFFFFu)|(static_cast<unsigned int>(a)<<24); }
struct FrameCursor { int current=0,previous=0; float local=0.0f; };
FrameCursor cursorAt(float time,size_t count) {
    if(count<2)return {};
    constexpr float step=.72f;
    const float loop=step*(float)count;
    const float phase=std::fmod(std::max(0.0f,time),loop);
    const int current=std::min((int)count-1,(int)(phase/step));
    return {current,current==0?(int)count-1:current-1,std::fmod(phase,step)/step};
}
void drawMark(Renderer& r,const IGameAdapter& adapter,int value,float cx,float cy,float cell,float progress,
              unsigned int accent,unsigned char opacity,DemoMotion motion,float age) {
    const float size=cell*.31f;
    const float pop=progress<1.0f?std::max(.08f,Animator::ease(progress,Ease::OutBack)):1.0f;
    const float rad=size*pop;
    const unsigned int markColor=withAlpha(accent,opacity);
    if(value=='#') {
        const float flip=motion==DemoMotion::FlipHide&&age<.52f?std::max(.04f,std::abs(std::cos(std::clamp(age/.52f,0.0f,1.0f)*PI))):1.0f;
        const auto saved=r.graphics().Save();r.graphics().TranslateTransform(cx,cy);r.graphics().ScaleTransform(flip,1.0f);r.graphics().TranslateTransform(-cx,-cy);
        r.typoText(L"?",{cx-cell*.35f,cy-cell*.35f,cell*.7f,cell*.7f},cell*.42f,withAlpha(accent,opacity),true,1);r.graphics().Restore(saved);return;
    }
    if(adapter.roundMarks()) {
        const unsigned int disc=value=='X'?accent:0xFFFFB85E;
        r.circle(cx,cy,rad,withAlpha(disc,opacity),withAlpha(0xFFFFFFFF,opacity*.48f),1.5f);
        r.circle(cx-rad*.24f,cy-rad*.28f,rad*.17f,withAlpha(0xFFFFFFFF,opacity*.20f));
        return;
    }
    if(value=='X'||value=='x') {
        if(value=='x')opacity=(unsigned char)(opacity*.42f);
        const float stroke=std::max(2.6f,rad*.20f);
        const float draw=progress<1.0f?std::clamp(progress*1.65f,0.0f,1.0f):1.0f;
        r.line(cx-rad*.72f,cy-rad*.72f,cx-rad*.72f+(rad*1.44f)*draw,cy-rad*.72f+(rad*1.44f)*draw,markColor,stroke);
        if(draw>.5f)r.line(cx+rad*.72f,cy-rad*.72f,cx+rad*.72f-(rad*1.44f)*std::clamp((draw-.5f)*2.0f,0.0f,1.0f),cy-rad*.72f+(rad*1.44f)*std::clamp((draw-.5f)*2.0f,0.0f,1.0f),markColor,stroke);
    } else if(value=='O') {
        const float sweep=progress<1.0f?progress*360.0f:360.0f;
        auto& pen=Renderer::cachedPen(markColor,std::max(2.5f,rad*.19f));
        r.graphics().DrawArc(&pen,cx-rad*.82f,cy-rad*.82f,rad*1.64f,rad*1.64f,-90,sweep);
    } else {
        std::wstring text=adapter.markText(value);
        if(!text.empty()) {
            float sx=1.0f;
            if(motion==DemoMotion::FlipHide&&age<.52f)sx=std::max(.04f,std::abs(std::cos(std::clamp(age/.52f,0.0f,1.0f)*PI)));
            const auto saved=r.graphics().Save();
            r.graphics().TranslateTransform(cx,cy);r.graphics().ScaleTransform(sx,1.0f);r.graphics().TranslateTransform(-cx,-cy);
            r.typoText(text,{cx-cell*.43f,cy-cell*.43f,cell*.86f,cell*.86f},cell*.52f,withAlpha(accent,opacity),true,1);
            r.graphics().Restore(saved);
        }
    }
}
void drawBoard(Renderer& r,const IGameAdapter& adapter,const std::vector<DemoFrame>& frames,float time,
               float x,float y,float width,float height,unsigned int accent,float opacity) {
    if(frames.empty()||adapter.demoRows()<=0||adapter.demoColumns()<=0)return;
    const int rows=adapter.demoRows(),cols=adapter.demoColumns();
    const FrameCursor cursor=cursorAt(time,frames.size());
    const auto& now=frames[cursor.current];const auto& before=frames[cursor.previous];
    const float step=.72f,local=cursor.local;
    const unsigned char demoOpacity=(unsigned char)(std::clamp(opacity,0.0f,1.0f)*255.0f);
    const float cell=std::min(width/(cols+.25f),height/(rows+.25f));
    const float boardW=cell*cols,boardH=cell*rows;
    const float left=x+(width-boardW)*.5f,top=y+(height-boardH)*.5f;

    for(int row=0;row<rows;++row)for(int col=0;col<cols;++col) {
        if(!adapter.demoPlayable(row,col))continue;
        const float cx=left+(col+.5f)*cell,cy=top+(row+.5f)*cell;
        const int value=now.cells[row][col];
        const bool empty=adapter.demoEmpty(value);
        if(empty) {
            const unsigned char dotAlpha=(unsigned char)(demoOpacity*.16f);
            if(adapter.roundMarks())r.circle(cx,cy,cell*.19f,0x00000000,withAlpha(accent,dotAlpha),1.2f);
            else r.circle(cx,cy,std::max(1.5f,cell*.035f),withAlpha(accent,dotAlpha));
            continue;
        }

        float age=1.0f;
        if(value!=before.cells[row][col])age=local;
        float px=cx,py=cy;
        if(value!=before.cells[row][col]&&adapter.demoMotion()==DemoMotion::Gravity) {
            const float fall=std::clamp(local/.58f,0.0f,1.0f);
            py=top+(row+.5f)*cell-(1.0f-Animator::ease(fall,Ease::OutCubic))*cell*(rows-row+.65f);
            if(local>.58f)py+=std::sin((local-.58f)*22.0f)*std::exp(-(local-.58f)*12.0f)*cell*.085f;
        } else if(value!=before.cells[row][col]&&adapter.demoMotion()==DemoMotion::NumberSlide) {
            const float slide=Animator::ease(std::clamp(local/.58f,0.0f,1.0f),Ease::OutBack);
            px=cx-cell*.72f*(1.0f-slide);
        } else if(value!=before.cells[row][col]&&adapter.demoMotion()==DemoMotion::Sliding) {
            bool found=false;int sourceR=row,sourceC=col,nearest=10000;
            for(int oldR=0;oldR<rows;++oldR)for(int oldC=0;oldC<cols;++oldC) {
                if(before.cells[oldR][oldC]!=value||!adapter.demoEmpty(now.cells[oldR][oldC]))continue;
                const int distance=std::abs(oldR-row)+std::abs(oldC-col);
                if(distance<nearest){nearest=distance;sourceR=oldR;sourceC=oldC;found=true;}
            }
            if(found&&local<.70f) {
                const float t=Animator::ease(std::clamp(local/.68f,0.0f,1.0f),Ease::OutBack);
                px=left+(sourceC+.5f)*(1.0f-t)*cell+(col+.5f)*t*cell;
                py=top+(sourceR+.5f)*(1.0f-t)*cell+(row+.5f)*t*cell;
            }
        }
        unsigned char markOpacity=demoOpacity;
        if(adapter.demoMotion()==DemoMotion::Fade) {
            int placedAt=0;
            for(int frame=1;frame<=cursor.current;++frame)
                if(frames[frame].cells[row][col]==value&&frames[frame-1].cells[row][col]!=value)placedAt=frame;
            const float fade=std::max(.22f,1.0f-(cursor.current-placedAt)*.17f);
            markOpacity=(unsigned char)(markOpacity*fade);
        }
        if(value=='#')markOpacity=(unsigned char)(demoOpacity*.72f);
        if(row==now.agingRow&&col==now.agingColumn)markOpacity=(unsigned char)(markOpacity*.42f);
        drawMark(r,adapter,value,px,py,cell,age,accent,markOpacity,adapter.demoMotion(),local);
    }

    if(now.removedRow>=0&&now.removedColumn>=0&&now.removedRow<rows&&now.removedColumn<cols&&local<.9f) {
        const int rr=now.removedRow,cc=now.removedColumn;
        const int old=before.cells[rr][cc];
        if(!adapter.demoEmpty(old)) {
            const float cx=left+(cc+.5f)*cell,cy=top+(rr+.5f)*cell;
            const unsigned char ghost=(unsigned char)(demoOpacity*(1.0f-std::clamp(local/.9f,0.0f,1.0f)));
            drawMark(r,adapter,old,cx,cy,cell,1.0f,accent,ghost,adapter.demoMotion(),local);
        }
    }

    for(const auto& line:now.highlights) {
        if(line.size()<2)continue;
        const auto& first=line.front();const auto& last=line.back();
        const float x1=left+(first.col+.5f)*cell,y1=top+(first.row+.5f)*cell;
        const float x2=left+(last.col+.5f)*cell,y2=top+(last.row+.5f)*cell;
        const unsigned int c=now.losingLine?0xFFFF4E5E:accent;
        r.line(x1,y1,x2,y2,withAlpha(c,48),std::max(7.0f,cell*.18f));
        r.line(x1,y1,x2,y2,withAlpha(c,235),std::max(3.0f,cell*.075f));
    }

    if(adapter.demoHasScores()) {
        r.text(L"S  "+std::to_wstring(now.score0),{left,top-cell*.52f,cell*1.6f,cell*.34f},cell*.23f,withAlpha(accent,demoOpacity),true,0);
        r.text(L"U  "+std::to_wstring(now.score1),{left+cell*1.75f,top-cell*.52f,cell*1.6f,cell*.34f},cell*.23f,withAlpha(0xFFFFB85E,demoOpacity),true,0);
        if(cursor.current>0&&now.score0>before.score0)r.text(L"+1",{left+cell*1.2f,top-cell*.83f,cell,cell*.36f},cell*.27f,withAlpha(accent,demoOpacity),true,1);
        if(cursor.current>0&&now.score1>before.score1)r.text(L"+1",{left+cell*2.7f,top-cell*.83f,cell,cell*.36f},cell*.27f,withAlpha(0xFFFFB85E,demoOpacity),true,1);
    }
}
}

void DemoPlayer::reset() {
    selected_=-1;previous_=-1;elapsed_=.36f;loopTime_=0.0f;previousTime_=0.0f;
    currentFrames_.clear();previousFrames_.clear();
}
void DemoPlayer::select(int index,const IGameAdapter* adapter) {
    if(index==selected_)return;
    previous_=selected_;
    previousTime_=loopTime_;
    previousFrames_=currentFrames_;
    selected_=index;
    currentFrames_=adapter?adapter->demoSnapshots():std::vector<DemoFrame>{};
    elapsed_=0.0f;
    loopTime_=0.0f;
}
void DemoPlayer::update(float dt) { elapsed_+=dt;loopTime_+=dt; }
int DemoPlayer::frameIndex() const { return currentFrames_.empty()?0:cursorAt(loopTime_,currentFrames_.size()).current; }
float DemoPlayer::frameProgress() const { return currentFrames_.empty()?0.0f:cursorAt(loopTime_,currentFrames_.size()).local; }
void DemoPlayer::draw(Renderer& r,const std::vector<std::unique_ptr<IGameAdapter>>& games,float x,float y,float width,float height,
                      unsigned int accent,float transitionScale) const {
    if(selected_<0||selected_>=(int)games.size())return;
    const float switchProgress=Animator::ease(std::clamp(elapsed_/.36f,0.0f,1.0f),Ease::OutBack);
    const float centerX=x+width*.5f,centerY=y+height*.5f;
    if(previous_>=0&&previous_<(int)games.size()&&!previousFrames_.empty()&&elapsed_<.36f) {
        const float fade=1.0f-std::clamp(elapsed_/.36f,0.0f,1.0f);
        const float scale=1.0f-.18f*(1.0f-fade);
        auto& g=r.graphics();const auto state=g.Save();g.TranslateTransform(centerX,centerY);g.ScaleTransform(scale,scale);g.TranslateTransform(-centerX,-centerY);
        drawBoard(r,*games[previous_],previousFrames_,previousTime_,x,y,width,height*.78f,games[previous_]->info().accent,fade);
        g.Restore(state);
    }
    const float inScale=.76f+.24f*switchProgress+transitionScale;
    auto& g=r.graphics();const auto state=g.Save();g.TranslateTransform(centerX,centerY);g.ScaleTransform(inScale,inScale);g.TranslateTransform(-centerX,-centerY);
    EmblemPainter emblem;
    const GameEmblem kind=games[selected_]->info().emblem;
    if(currentFrames_.empty()) {
        const float pulse=.84f+.12f*std::sin(loopTime_*2.0f);
        emblem.draw(r,kind,centerX,centerY,std::min(width,height)*.46f*pulse,accent,std::sin(loopTime_)*5.0f);
    } else {
         const float incomingOpacity=previous_<0?1.0f:std::clamp(elapsed_/.28f,0.0f,1.0f);
         const IGameAdapter& adapter=*games[selected_];
         drawBoard(r,adapter,currentFrames_,loopTime_,x,y,width,height*.78f,accent,incomingOpacity);
         const FrameCursor cursor=cursorAt(loopTime_,currentFrames_.size());
         const std::wstring caption=currentFrames_[cursor.current].caption.empty()?adapter.demoRule():currentFrames_[cursor.current].caption;
         const bool loss=currentFrames_[cursor.current].losingLine;
         const float font=std::clamp(height*.036f,11.0f,16.0f);
         r.text(caption,{x+width*.045f,y+height*.81f,width*.91f,height*.17f},font,
             loss?0xFFFF7580:(Renderer::darkMode()?0xFFE0E7F3:0xFF3D4D66),true,1);
        emblem.draw(r,kind,x+width*.93f,y+height*.16f+std::sin(loopTime_*1.7f)*5.0f,
                std::min(width,height)*.08f,accent,std::sin(loopTime_*1.3f)*7.0f);
    }
    g.Restore(state);
}
} // namespace boardgui
