#include "GuiApp.h"

#include <cmath>

namespace boardgui {
namespace { unsigned int withAlpha(unsigned int color,unsigned char a) { return (color&0x00FFFFFFu)|(static_cast<unsigned int>(a)<<24); } }
void EmblemPainter::draw(Renderer& r,GameEmblem game,float x,float y,float size,unsigned int accent,float rotation) const {
    auto& g=r.graphics();
    const auto saved=g.Save();
    g.TranslateTransform(x,y);g.RotateTransform(rotation);g.TranslateTransform(-x,-y);
    const float h=size*.5f,stroke=std::max(2.0f,size*.075f);
    const unsigned int soft=(accent&0x00FFFFFFu)|0x33000000u;
    switch(game) {
    case GameEmblem::XO: // Crossed XO.
        r.line(x-h*.72f,y-h*.62f,x-h*.08f,y+h*.02f,accent,stroke);
        r.line(x-h*.08f,y-h*.62f,x-h*.72f,y+h*.02f,accent,stroke);
        r.circle(x+h*.40f,y-h*.29f,h*.28f,0x00000000,accent,stroke*.75f);
        break;
    case GameEmblem::Oops: // Misere's little "oops" face.
        r.circle(x,y,h*.82f,soft,accent,stroke*.55f);
        r.circle(x-h*.28f,y-h*.20f,stroke*.48f,accent);
        r.circle(x+h*.28f,y-h*.20f,stroke*.48f,accent);
        r.line(x-h*.30f,y+h*.28f,x-h*.12f,y+h*.16f,accent,stroke*.65f);
        r.line(x-h*.12f,y+h*.16f,x+h*.12f,y+h*.16f,accent,stroke*.65f);
        r.line(x+h*.12f,y+h*.16f,x+h*.30f,y+h*.28f,accent,stroke*.65f);
        break;
    case GameEmblem::Diamond: // Diamond.
        r.line(x,y-h*.80f,x+h*.72f,y,accent,stroke);
        r.line(x+h*.72f,y,x,y+h*.80f,accent,stroke);
        r.line(x,y+h*.80f,x-h*.72f,y,accent,stroke);
        r.line(x-h*.72f,y,x,y-h*.80f,accent,stroke);
        break;
    case GameEmblem::SUS: // SUS.
        r.text(L"S",{x-h*.88f,y-h*.52f,h*.72f,size},size*.72f,accent,true,1);
        r.text(L"U",{x-h*.33f,y-h*.52f,h*.72f,size},size*.72f,accent,true,1);
        r.text(L"S",{x+h*.20f,y-h*.52f,h*.72f,size},size*.72f,accent,true,1);
        break;
    case GameEmblem::Discs: // Falling discs.
        r.circle(x-h*.32f,y+h*.25f,h*.27f,accent,0xFFFFFFFF,1);
        r.circle(x+h*.32f,y-h*.24f,h*.27f,0xFFFFB85E,0xFFFFFFFF,1);
        r.line(x-h*.65f,y+h*.62f,x+h*.65f,y+h*.62f,withAlpha(accent,120),stroke*.5f);
        break;
    case GameEmblem::DotGrid: // Five-by-five dots.
        for(int row=0;row<5;++row)for(int col=0;col<5;++col)
            r.circle(x+(col-2)*size*.23f,y+(row-2)*size*.23f,size*.052f,
                     (row==2||col==2)?accent:withAlpha(accent,125));
        break;
    case GameEmblem::LetterTiles: // Letter tiles.
        for(int i=0;i<3;++i) {
            RectF tile{x-h*.86f+i*size*.57f,y-h*.40f,size*.48f,size*.8f};
            r.rounded(tile,size*.09f,withAlpha(accent,35),withAlpha(accent,200));
            r.text(i==0?L"A":i==1?L"B":L"C",tile,size*.46f,accent,true,1);
        }
        break;
    case GameEmblem::Fifteen: // Fifteen.
        r.text(L"15",{x-size*.62f,y-size*.5f,size*1.24f,size},size*.77f,accent,true,1);
        break;
    case GameEmblem::Pyramid: // Pyramid.
        r.line(x,y-h*.75f,x-h*.72f,y+h*.62f,accent,stroke);
        r.line(x,y-h*.75f,x+h*.72f,y+h*.62f,accent,stroke);
        r.line(x-h*.72f,y+h*.62f,x+h*.72f,y+h*.62f,accent,stroke);
        r.line(x-h*.36f,y,x+h*.36f,y,accent,stroke*.7f);
        r.line(x-h*.57f,y+h*.34f,x+h*.57f,y+h*.34f,accent,stroke*.7f);
        break;
    case GameEmblem::SlidingTiles: // Sliding squares.
        r.rounded({x-h*.70f,y-h*.65f,h*.58f,h*.58f},size*.08f,withAlpha(accent,75),accent);
        r.rounded({x+h*.12f,y-h*.65f,h*.58f,h*.58f},size*.08f,soft,withAlpha(accent,160));
        r.rounded({x-h*.70f,y+h*.12f,h*.58f,h*.58f},size*.08f,soft,withAlpha(accent,160));
        r.rounded({x+h*.12f,y+h*.12f,h*.58f,h*.58f},size*.08f,withAlpha(accent,75),accent);
        break;
    case GameEmblem::Infinity: // Infinity loop.
        r.circle(x-h*.30f,y,h*.40f,0x00000000,accent,stroke);
        r.circle(x+h*.30f,y,h*.40f,0x00000000,accent,stroke);
        r.line(x-h*.58f,y+h*.35f,x+h*.58f,y-h*.35f,accent,stroke*.7f);
        break;
    case GameEmblem::Question: // Memory question mark.
        r.text(L"?",{x-size*.46f,y-size*.58f,size*.92f,size*1.12f},size*.95f,accent,true,1);
        break;
    }
    g.Restore(saved);
}
} // namespace boardgui
