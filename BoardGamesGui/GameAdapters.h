#pragma once

#include "../BoardGame_Framework.h"
#include "../44tictac.h"
#include "../Diamond.h"
#include "../FiveByFive_TTT.h"
#include "../FourInRow.h"
#include "../Memory_TTT.h"
#include "../Misere_TTT.h"
#include "../numerical.h"
#include "../pyramid.h"
#include "../SUS.h"
#include "../Word_TTT.h"
#include "../infinity.h"
#include <windows.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <set>
#include <string>
#include <tuple>
#include <vector>

namespace boardgui {

enum class PlayerChoice { Human, Random, Smart };
struct SetupConfig {
    std::string names[2]{"Player 1", "Player 2"};
    PlayerChoice types[2]{PlayerChoice::Human, PlayerChoice::Human};
};

enum class GameEmblem { XO, Oops, Diamond, SUS, Discs, DotGrid, LetterTiles, Fifteen, Pyramid, SlidingTiles, Infinity, Question };

struct GameInfo {
    std::wstring title;
    std::wstring subtitle;
    unsigned int accent;
    GameEmblem emblem=GameEmblem::Question;
};

struct CellPos { int row=0, col=0; };
using WinningLine = std::vector<CellPos>;
struct DemoFrame {
    std::vector<std::vector<int>> cells;
    int score0=0;
    int score1=0;
    int removedRow=-1;
    int removedColumn=-1;
    int agingRow=-1;
    int agingColumn=-1;
    bool losingLine=false;
    std::vector<WinningLine> highlights;
    std::wstring caption;
};
enum class DemoMotion { DrawIn, Gravity, Sliding, NumberSlide, FlipHide, Fade };

inline std::vector<DemoFrame> makeDemoSnapshots(int rows,int columns,int empty,
        const std::vector<std::tuple<int,int,int>>& moves) {
    DemoFrame frame;
    frame.cells.assign(rows,std::vector<int>(columns,empty));
    std::vector<DemoFrame> result{frame};
    for(const auto& move:moves) {
        const int row=std::get<0>(move),column=std::get<1>(move),symbol=std::get<2>(move);
        if(row>=0&&row<rows&&column>=0&&column<columns) frame.cells[row][column]=symbol;
        result.push_back(frame);
    }
    return result;
}

class IGameAdapter {
public:
    virtual ~IGameAdapter() = default;
    virtual GameInfo info() const = 0;
    virtual void start(const SetupConfig&) = 0;
    virtual int rows() const = 0;
    virtual int columns() const = 0;
    virtual bool playable(int row, int col) const = 0;
    virtual int cell(int row, int col) const = 0;
    virtual std::vector<std::vector<int>> displayMatrix() const = 0;
    virtual std::vector<WinningLine> findWinningLines(const std::vector<std::vector<int>>&, int) const { return {}; }
    virtual int demoRows() const = 0;
    virtual int demoColumns() const = 0;
    virtual bool demoPlayable(int row,int col) const { return row>=0&&col>=0&&row<demoRows()&&col<demoColumns(); }
    virtual bool demoEmpty(int value) const { return value==0||value==' '||value=='.'; }
    virtual DemoMotion demoMotion() const { return DemoMotion::DrawIn; }
    virtual bool demoHasScores() const { return false; }
    virtual std::wstring demoRule() const { return info().subtitle; }
    virtual std::vector<DemoFrame> demoSnapshots() const { return {}; }
    virtual int status() const = 0; // bgf::GameStatus as an int
    virtual std::wstring statusText() const = 0;
    virtual std::wstring currentName() const = 0;
    virtual int currentSymbol() const = 0;
    virtual bool humanTurn() const = 0;
    virtual bool clickCell(int row, int col) = 0;
    virtual bool choose(int value) = 0;
    virtual std::vector<int> choices() const = 0;
    virtual bool usesTray() const { return false; }
    virtual int trayColumns() const { return 7; }
    virtual std::wstring trayTitle() const { return L"HOW TO PLAY"; }
    virtual std::wstring trayHint() const { return {}; }
    virtual std::wstring helpText() const { return L"Click an empty cell to place your mark."; }
    virtual std::wstring playerBadge() const { return std::wstring(1,(wchar_t)currentSymbol()); }
    virtual int previewValue() const { return currentSymbol(); }
    virtual std::wstring markText(int value) const { return value ? std::wstring(1,(wchar_t)value) : std::wstring{}; }
    virtual bool roundMarks() const { return false; }
    virtual bool gravity() const { return false; }
    virtual std::vector<std::pair<int,int>> legalDestinations() const { return {}; }
    virtual std::optional<std::pair<int,int>> selectedOrigin() const { return std::nullopt; }
    virtual std::wstring extraInfo() const { return {}; }
    virtual std::array<int,2> scores() const { return {-1,-1}; }
    virtual bool stepAI() = 0;
};

inline std::wstring widen(const std::string& value) {
    if (value.empty()) return {};
    const int size = MultiByteToWideChar(CP_UTF8, 0, value.data(), (int)value.size(), nullptr, 0);
    if (size <= 0) return std::wstring(value.begin(), value.end());
    std::wstring result(size, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, value.data(), (int)value.size(), result.data(), size);
    return result;
}

template<class T, class BoardT>
class EngineAdapter : public IGameAdapter {
protected:
    using Engine = bgf::GameEngine<T>;
    std::shared_ptr<BoardT> board_;
    std::unique_ptr<Engine> engine_;
    std::optional<std::pair<int,int>> origin_;
    int selectedValue_ = 0;

    virtual std::shared_ptr<bgf::Player<T>> smartPlayer(const std::string& name, T symbol) {
        return std::make_shared<bgf::RandomPlayer<T>>(name, symbol);
    }
    virtual std::array<T,2> symbols() const = 0;
    virtual bool valuePlayable(T value) const { return value != static_cast<T>('#'); }
    virtual void resetInteraction() { origin_.reset(); selectedValue_ = 0; }
    virtual bool handleCell(int row, int col) = 0;

    bool apply(const bgf::Move<T>& move) {
        if (!engine_ || !engine_->submit_move(move)) return false;
        resetInteraction();
        return true;
    }
    T activeSymbol() const { return engine_ ? engine_->get_current_player().get_symbol() : T{}; }
    std::vector<std::vector<T>> display() const {
        return engine_ ? engine_->get_board().get_display_matrix() : std::vector<std::vector<T>>{};
    }
    std::wstring engineMessage() const { return engine_ ? widen(engine_->get_status_message()) : L""; }
public:
    void start(const SetupConfig& cfg) override {
        board_ = std::make_shared<BoardT>();
        const auto syms = symbols();
        std::array<std::shared_ptr<bgf::Player<T>>,2> players;
        for (int i=0;i<2;++i) {
            if (cfg.types[i] == PlayerChoice::Random)
                players[i] = std::make_shared<bgf::RandomPlayer<T>>(cfg.names[i], syms[i]);
            else if (cfg.types[i] == PlayerChoice::Smart)
                players[i] = smartPlayer(cfg.names[i], syms[i]);
            else
                players[i] = std::make_shared<bgf::Player<T>>(cfg.names[i], syms[i], bgf::PlayerType::HUMAN);
        }
        engine_ = std::make_unique<Engine>(board_, players, nullptr);
        resetInteraction();
    }
    int rows() const override { return engine_ ? engine_->get_board().get_rows() : 0; }
    int columns() const override { return engine_ ? engine_->get_board().get_columns() : 0; }
    bool playable(int r,int c) const override {
        const auto m = display();
        return r>=0 && c>=0 && r<(int)m.size() && c<(int)m[r].size() && valuePlayable(m[r][c]);
    }
    int cell(int r,int c) const override {
        const auto m = display();
        if (r<0 || c<0 || r>=(int)m.size() || c>=(int)m[r].size()) return 0;
        return static_cast<int>(m[r][c]);
    }
    std::vector<std::vector<int>> displayMatrix() const override {
        const auto source=display();
        std::vector<std::vector<int>> result(source.size());
        for(size_t r=0;r<source.size();++r) {
            result[r].reserve(source[r].size());
            for(const auto value:source[r]) result[r].push_back(static_cast<int>(value));
        }
        return result;
    }
    int status() const override { return engine_ ? (int)engine_->get_status() : (int)bgf::GameStatus::IN_PROGRESS; }
    std::wstring statusText() const override { return engineMessage(); }
    std::wstring currentName() const override { return engine_ ? widen(engine_->get_current_player().get_name()) : L""; }
    int currentSymbol() const override { return static_cast<int>(activeSymbol()); }
    bool humanTurn() const override { return engine_ && engine_->get_status()==bgf::GameStatus::IN_PROGRESS && engine_->get_current_player().get_type()==bgf::PlayerType::HUMAN; }
    bool clickCell(int r,int c) override {
        if (!humanTurn() || !playable(r,c)) return false;
        return handleCell(r,c);
    }
    bool choose(int value) override { selectedValue_ = value; return true; }
    std::vector<int> choices() const override { return {}; }
    bool stepAI() override { return engine_ && engine_->step_ai(); }
};

inline std::vector<WinningLine> findClassicThreeLines(const std::vector<std::vector<int>>& matrix,int symbol) {
    std::vector<WinningLine> lines;
    if(matrix.size()!=3||matrix[0].size()!=3||matrix[1].size()!=3||matrix[2].size()!=3)return lines;
    for(int r=0;r<3;++r) if(matrix[r][0]==symbol&&matrix[r][1]==symbol&&matrix[r][2]==symbol)
        lines.push_back({{r,0},{r,1},{r,2}});
    for(int c=0;c<3;++c) if(matrix[0][c]==symbol&&matrix[1][c]==symbol&&matrix[2][c]==symbol)
        lines.push_back({{0,c},{1,c},{2,c}});
    if(matrix[0][0]==symbol&&matrix[1][1]==symbol&&matrix[2][2]==symbol)
        lines.push_back({{0,0},{1,1},{2,2}});
    if(matrix[0][2]==symbol&&matrix[1][1]==symbol&&matrix[2][0]==symbol)
        lines.push_back({{0,2},{1,1},{2,0}});
    return lines;
}

#define BGF_SIMPLE_ADAPTER(AdapterName, BoardName, AIName, TitleText, SubtitleText, AccentColor, Sym0, Sym1) \
class AdapterName final : public EngineAdapter<char,BoardName> { \
    std::array<char,2> symbols() const override { return {Sym0,Sym1}; } \
    std::shared_ptr<bgf::Player<char>> smartPlayer(const std::string& n,char s) override { return std::make_shared<AIName>(n,s); } \
    bool handleCell(int r,int c) override { return apply(bgf::Move<char>(r,c,activeSymbol())); } \
public: GameInfo info() const override { return {L##TitleText,L##SubtitleText,AccentColor}; } \
};

#undef BGF_SIMPLE_ADAPTER

class PyramidAdapter final : public EngineAdapter<char,PyramidBoard> {
    std::array<char,2> symbols() const override { return {'X','O'}; }
    std::shared_ptr<bgf::Player<char>> smartPlayer(const std::string& n,char s) override { return std::make_shared<PyramidMinimaxPlayer>(n,s); }
    bool handleCell(int r,int c) override { return apply(bgf::Move<char>(r,c,activeSymbol())); }
public:
    GameInfo info() const override { return {L"Pyramid",L"A little board with a big twist",0xFFFFB84D,GameEmblem::Pyramid}; }
    std::wstring demoRule() const override { return L"Play the nine cells that form a pyramid; make three in a row."; }
    int demoRows() const override { return 3; }
    int demoColumns() const override { return 5; }
    bool demoPlayable(int r,int c) const override { return (r==0&&c==2)||(r==1&&c>=1&&c<=3)||(r==2&&c>=0&&c<=4); }
    std::vector<DemoFrame> demoSnapshots() const override { return makeDemoSnapshots(3,5,' ',{{2,2,'X'},{1,1,'O'},{1,3,'X'},{0,2,'O'},{2,0,'X'}}); }
};

class MisereAdapter final : public EngineAdapter<char,MisereBoard> {
    std::array<char,2> symbols() const override { return {'X','O'}; }
    std::shared_ptr<bgf::Player<char>> smartPlayer(const std::string& n,char s) override { return std::make_shared<MisereMinimaxPlayer>(n,s); }
    bool handleCell(int r,int c) override { return apply(bgf::Move<char>(r,c,activeSymbol())); }
public:
    GameInfo info() const override { return {L"Misere",L"Three in a row is the trap",0xFFE87373,GameEmblem::Oops}; }
    int demoRows() const override { return 3; }
    int demoColumns() const override { return 3; }
    std::vector<DemoFrame> demoSnapshots() const override {
        auto frames=makeDemoSnapshots(3,3,' ',{{0,0,'X'},{1,1,'O'},{0,1,'X'},{2,1,'O'},{0,2,'X'}});
        if(frames.size()>1)frames[1].caption=L"Take turns placing X and O.";
        if(frames.size()>4)frames[4].caption=L"X is one move from making a row.";
        if(frames.size()>5) {
            frames[5].caption=L"X completes three in a row — X loses!";
            frames[5].losingLine=true;
            frames[5].highlights.push_back({{0,0},{0,1},{0,2}});
        }
        return frames;
    }
    std::wstring demoRule() const override { return L"Misere reverses XO: making any three-in-a-row means you lose."; }
    std::wstring statusText() const override {
        if (status()==(int)bgf::GameStatus::LOSE) return currentName()+L" made a line and loses!";
        return EngineAdapter<char,MisereBoard>::statusText();
    }
    std::vector<WinningLine> findWinningLines(const std::vector<std::vector<int>>& matrix,int symbol) const override {
        return findClassicThreeLines(matrix,symbol);
    }
};

class FiveAdapter final : public EngineAdapter<char,FiveByFiveBoard> {
    std::array<char,2> symbols() const override { return {'X','O'}; }
    std::shared_ptr<bgf::Player<char>> smartPlayer(const std::string& n,char s) override { return std::make_shared<FiveByFiveSmartAI>(n,s); }
    bool handleCell(int r,int c) override { return apply(bgf::Move<char>(r,c,activeSymbol())); }
public:
    GameInfo info() const override { return {L"Five by Five",L"Twenty-four moves. Count the lines.",0xFF55C9A6,GameEmblem::DotGrid}; }
    int demoRows() const override { return 5; }
    int demoColumns() const override { return 5; }
    std::vector<DemoFrame> demoSnapshots() const override { return makeDemoSnapshots(5,5,'.',{{0,0,'X'},{2,2,'O'},{0,2,'X'},{1,1,'O'},{0,4,'X'},{3,3,'O'}}); }
    std::wstring demoRule() const override { return L"After 24 moves, the player with more three-in-a-rows wins."; }
    std::wstring extraInfo() const override {
        if (!board_) return {};
        return L"X lines  "+std::to_wstring(board_->count_three('X'))+L"     O lines  "+std::to_wstring(board_->count_three('O'));
    }
};

class SUSAdapter final : public EngineAdapter<char,SUSBoard> {
    std::array<char,2> symbols() const override { return {'S','U'}; }
    std::shared_ptr<bgf::Player<char>> smartPlayer(const std::string& n,char s) override { return std::make_shared<SUSSmartPlayer>(n,s); }
    bool handleCell(int r,int c) override { return apply(bgf::Move<char>(r,c,activeSymbol())); }
public:
    GameInfo info() const override { return {L"SUS",L"Score every SUS you create",0xFFEF76B8,GameEmblem::SUS}; }
    int demoRows() const override { return 3; }
    int demoColumns() const override { return 3; }
    bool demoHasScores() const override { return true; }
    std::vector<DemoFrame> demoSnapshots() const override {
        auto frames=makeDemoSnapshots(3,3,' ',{{0,0,'S'},{1,1,'U'},{0,2,'S'},{2,0,'U'},{1,0,'S'},{2,2,'U'}});
        if(frames.size()>3)frames[3].score0=1;
        if(frames.size()>6)frames[6].score1=1;
        if(frames.size()>3)frames[3].caption=L"S completes S-U-S: S scores a point.";
        if(frames.size()>6)frames[6].caption=L"Each new S-U-S scores for its maker.";
        return frames;
    }
    std::wstring demoRule() const override { return L"Complete S-U-S lines to score; the higher score wins."; }
    std::wstring helpText() const override { return L"Every new S-U-S line scores a point."; }
    std::wstring extraInfo() const override {
        if (!board_) return {};
        return L"S: "+std::to_wstring(board_->score('S'))+L"     U: "+std::to_wstring(board_->score('U'));
    }
    std::array<int,2> scores() const override { return board_ ? std::array<int,2>{board_->score('S'),board_->score('U')} : std::array<int,2>{-1,-1}; }
};

class FourAdapter final : public EngineAdapter<char,FourBoard> {
    std::array<char,2> symbols() const override { return {'X','O'}; }
    std::shared_ptr<bgf::Player<char>> smartPlayer(const std::string& n,char s) override { return std::make_shared<FourSmartPlayer>(n,s); }
    bool handleCell(int,int col) override { return apply(bgf::Move<char>(0,col,activeSymbol())); }
public:
    GameInfo info() const override { return {L"Four in a Row",L"Drop, bounce, connect four",0xFF47B7E8,GameEmblem::Discs}; }
    int demoRows() const override { return 6; }
    int demoColumns() const override { return 7; }
    bool roundMarks() const override { return true; }
    bool gravity() const override { return true; }
    DemoMotion demoMotion() const override { return DemoMotion::Gravity; }
    std::vector<DemoFrame> demoSnapshots() const override {
        auto frames=makeDemoSnapshots(6,7,' ',{{5,3,'X'},{5,2,'O'},{4,3,'X'},{5,4,'O'},{3,3,'X'},{5,1,'O'},{2,3,'X'}});
        if(frames.size()>1)frames[1].caption=L"Choose a column; the disc falls to the bottom.";
        if(frames.size()>7) {
            frames[7].caption=L"Four connected X discs — X wins!";
            frames[7].highlights.push_back({{5,3},{4,3},{3,3},{2,3}});
        }
        return frames;
    }
    std::wstring demoRule() const override { return L"Drop discs into columns; connect four horizontally, vertically, or diagonally."; }
    std::wstring helpText() const override { return L"Click any space in a column to drop your disc."; }
};

class DiamondAdapter final : public EngineAdapter<char,DiamondBoard> {
    std::array<char,2> symbols() const override { return {'X','O'}; }
    bool valuePlayable(char value) const override { return value != ' '; }
    std::shared_ptr<bgf::Player<char>> smartPlayer(const std::string& n,char s) override { return std::make_shared<DiamondMinimaxPlayer>(n,s); }
    bool handleCell(int r,int c) override { return apply(bgf::Move<char>(r,c,activeSymbol())); }
public:
    GameInfo info() const override { return {L"Diamond",L"Build a four and a three",0xFFAD83FF,GameEmblem::Diamond}; }
    int demoRows() const override { return 7; }
    int demoColumns() const override { return 7; }
    bool demoPlayable(int r,int c) const override { return std::abs(r-3)+std::abs(c-3)<=3; }
    std::vector<DemoFrame> demoSnapshots() const override {
        auto frames=makeDemoSnapshots(7,7,'.',{{3,3,'X'},{2,3,'O'},{3,2,'X'},{4,3,'O'},{3,4,'X'},{1,3,'O'}});
        if(frames.size()>1)frames[1].caption=L"Only the diamond-shaped cells can be played.";
        if(frames.size()>5)frames[5].caption=L"A win needs a four-line and a three-line in different directions.";
        return frames;
    }
    std::wstring demoRule() const override { return L"Build both a line of four and a line of three in different directions."; }
    std::wstring helpText() const override { return L"Make a line of four and a line of three in different directions."; }
};

class WordAdapter final : public EngineAdapter<char,WordBoard> {
    std::array<char,2> symbols() const override { return {'1','2'}; }
    std::shared_ptr<bgf::Player<char>> smartPlayer(const std::string& n,char s) override { return std::make_shared<WordSmartAI>(n,s); }
    bool handleCell(int r,int c) override {
        if (selectedValue_ < 'A' || selectedValue_ > 'Z') return false;
        return apply(bgf::Move<char>(r,c,(char)selectedValue_));
    }
public:
    GameInfo info() const override { return {L"Word Tic-Tac-Toe",L"Choose a letter. Make a real word.",0xFFFF8B5C,GameEmblem::LetterTiles}; }
    int demoRows() const override { return 3; }
    int demoColumns() const override { return 3; }
    DemoMotion demoMotion() const override { return DemoMotion::FlipHide; }
    std::vector<DemoFrame> demoSnapshots() const override {
        auto frames=makeDemoSnapshots(3,3,'.',{{0,0,'C'},{1,1,'D'},{0,1,'A'},{2,1,'E'},{0,2,'T'}});
        if(frames.size()>1)frames[1].caption=L"Choose a letter for each empty square.";
        if(frames.size()>5) {
            frames[5].caption=L"C-A-T is a word: the first player to spell one wins.";
            frames[5].highlights.push_back({{0,0},{0,1},{0,2}});
        }
        return frames;
    }
    std::wstring demoRule() const override { return L"Place letters; the first valid three-letter word wins."; }
    bool usesTray() const override { return true; }
    std::wstring trayTitle() const override { return L"LETTER TRAY"; }
    std::wstring trayHint() const override { return L"Choose a letter, then a cell"; }
    int previewValue() const override { return selectedValue_; }
    std::vector<int> choices() const override { std::vector<int> v; for(int c='A';c<='Z';++c)v.push_back(c); return v; }
};

class NumericalAdapter final : public EngineAdapter<int,NumericalBoard> {
    std::array<int,2> symbols() const override { return {1,2}; }
    std::shared_ptr<bgf::Player<int>> smartPlayer(const std::string& n,int s) override { return std::make_shared<NumericalMinimaxPlayer>(n,s); }
    bool handleCell(int r,int c) override {
        if (!selectedValue_) return false;
        return apply(bgf::Move<int>(r,c,selectedValue_));
    }
public:
    GameInfo info() const override { return {L"Numerical",L"Pick your parity. Make fifteen.",0xFFFFA43B,GameEmblem::Fifteen}; }
    int demoRows() const override { return 3; }
    int demoColumns() const override { return 3; }
    DemoMotion demoMotion() const override { return DemoMotion::NumberSlide; }
    std::vector<DemoFrame> demoSnapshots() const override {
        auto frames=makeDemoSnapshots(3,3,0,{{0,0,1},{1,1,8},{0,1,5},{2,2,4},{0,2,9}});
        if(frames.size()>1)frames[1].caption=L"Side 1 chooses odd numbers; side 2 chooses even.";
        if(frames.size()>5) {
            frames[5].caption=L"1 + 5 + 9 = 15 — a winning line!";
            frames[5].highlights.push_back({{0,0},{0,1},{0,2}});
        }
        return frames;
    }
    std::wstring demoRule() const override { return L"Use each of your odd or even numbers once; make a line summing to 15."; }
    int currentSymbol() const override { return activeSymbol(); }
    bool usesTray() const override { return true; }
    int trayColumns() const override { return 5; }
    std::wstring trayTitle() const override { return L"YOUR NUMBERS"; }
    std::wstring trayHint() const override { return L"Select a number, then a cell"; }
    std::wstring playerBadge() const override { return activeSymbol()==1?L"ODD":L"EVEN"; }
    int previewValue() const override { return selectedValue_; }
    std::wstring markText(int value) const override { return value>0?std::to_wstring(value):std::wstring{}; }
    std::vector<int> choices() const override {
        std::vector<int> out;
        if (!engine_) return out;
        const int side=activeSymbol();
        std::set<int> unique;
        for (const auto& m : engine_->get_board().get_valid_moves(side)) unique.insert(m.get_symbol());
        for (int n : unique) out.push_back(n);
        return out;
    }
};

class SlidingAdapter final : public EngineAdapter<char,XO4x4Board> {
    std::array<char,2> symbols() const override { return {'O','X'}; }
    std::shared_ptr<bgf::Player<char>> smartPlayer(const std::string& n,char s) override { return std::make_shared<XO4x4MinimaxPlayer>(n,s); }
    bool handleCell(int r,int c) override {
        const char own=activeSymbol();
        if (!origin_) {
            if (cell(r,c)==own) { origin_={{r,c}}; return true; }
            return false;
        }
        if (cell(r,c)==own) { origin_={{r,c}}; return true; }
        for (const auto& m : board_->get_valid_moves(own)) {
            const auto o=m.get_origin();
            if (o && o->first==origin_->first && o->second==origin_->second && m.get_x()==r && m.get_y()==c) return apply(m);
        }
        return false;
    }
public:
    GameInfo info() const override { return {L"Sliding 4 × 4",L"Slide one of your four pieces",0xFF6D82E8,GameEmblem::SlidingTiles}; }
    int demoRows() const override { return 4; }
    int demoColumns() const override { return 4; }
    DemoMotion demoMotion() const override { return DemoMotion::Sliding; }
    std::vector<DemoFrame> demoSnapshots() const override {
        DemoFrame start;start.cells.assign(4,std::vector<int>(4,' '));
        for(int c=0;c<4;++c){start.cells[0][c]='O';start.cells[3][c]='X';}
        DemoFrame moved=start;moved.cells[0][0]=' ';moved.cells[1][0]='O';
        moved.caption=L"Select one of your pieces, then slide one square.";
        DemoFrame movedAgain=moved;movedAgain.cells[3][3]=' ';movedAgain.cells[2][3]='X';
        movedAgain.caption=L"Only adjacent empty squares are legal.";
        return {start,moved,movedAgain,start};
    }
    std::wstring demoRule() const override { return L"Slide your four tokens to make three in a row."; }
    std::wstring helpText() const override { return L"Select one of your pieces, then a glowing legal destination."; }
    std::optional<std::pair<int,int>> selectedOrigin() const override { return origin_; }
    std::vector<std::pair<int,int>> legalDestinations() const override {
        std::vector<std::pair<int,int>> out;
        if (!origin_ || !board_ || !engine_) return out;
        for (const auto& m : engine_->get_board().get_valid_moves(activeSymbol())) {
            const auto o=m.get_origin();
            if (o && o->first==origin_->first && o->second==origin_->second) out.emplace_back(m.get_x(),m.get_y());
        }
        return out;
    }
};

class InfinityAdapter final : public EngineAdapter<char,InfinityBoard> {
    std::array<char,2> symbols() const override { return {'X','O'}; }
    bool handleCell(int r,int c) override { return apply(bgf::Move<char>(r,c,activeSymbol())); }
public:
    GameInfo info() const override { return {L"Infinity",L"Marks fade as the game unfolds",0xFF6DCCB0,GameEmblem::Infinity}; }
    int demoRows() const override { return 3; }
    int demoColumns() const override { return 3; }
    DemoMotion demoMotion() const override { return DemoMotion::Fade; }
    std::vector<DemoFrame> demoSnapshots() const override {
        std::vector<DemoFrame> frames;
        DemoFrame board;board.cells.assign(3,std::vector<int>(3,' '));
        frames.push_back(board);
        const std::pair<int,int> spots[]={{1,1},{0,0},{2,2},{0,2},{2,0},{1,0},{1,2}};
        const int marks[]={'X','O','X','O','X','O','X'};
        std::vector<std::pair<int,int>> moveOrder;
        for(int i=0;i<7;++i) {
            board.cells[spots[i].first][spots[i].second]=marks[i];
            moveOrder.push_back(spots[i]);
            if(i==5) {
                const auto oldest=moveOrder.front();
                board.cells[oldest.first][oldest.second]='x';
                board.agingRow=oldest.first;board.agingColumn=oldest.second;
                board.caption=L"Move 6: the oldest X dims before it vanishes.";
                frames.push_back(board);
                board.cells[oldest.first][oldest.second]='X';
                board.agingRow=-1;board.agingColumn=-1;
            } else if(i<5) {
                board.caption=i==0?L"Players alternate X and O marks.":L"Older marks remain while the loop fills.";
                frames.push_back(board);
            }
            if(i==6) {
                const auto oldest=moveOrder.front();
                board.cells[oldest.first][oldest.second]=' ';
                board.removedRow=oldest.first;board.removedColumn=oldest.second;
                board.caption=L"Move 7: oldest mark vanishes; its square is free again.";
                frames.push_back(board);
            }
        }
        board.removedRow=-1;board.removedColumn=-1;board.caption=L"Keep playing: each new move ages the oldest mark.";
        frames.push_back(board);
        return frames;
    }
    std::wstring demoRule() const override { return L"On move 7 and onward, after checking for a win, the oldest mark disappears."; }
};

class MemoryAdapter final : public EngineAdapter<char,MemoryBoard> {
    std::array<char,2> symbols() const override { return {'X','O'}; }
    bool valuePlayable(char) const override { return true; }
    bool handleCell(int r,int c) override { return apply(bgf::Move<char>(r,c,activeSymbol())); }
public:
    GameInfo info() const override { return {L"Memory",L"A hidden-mark challenge",0xFF5DADE2,GameEmblem::Question}; }
    int demoRows() const override { return 3; }
    int demoColumns() const override { return 3; }
    DemoMotion demoMotion() const override { return DemoMotion::FlipHide; }
    std::vector<DemoFrame> demoSnapshots() const override {
        auto frames=makeDemoSnapshots(3,3,' ',{{0,0,'X'},{1,1,'O'},{0,2,'X'},{2,1,'O'}});
        if(frames.size()>1)frames[1].caption=L"Remember where each hidden mark is placed.";
        for(auto& frame:frames) {
            for(auto& row:frame.cells)for(auto& cell:row)if(cell=='X'||cell=='O')cell='#';
        }
        if(frames.size()>1)frames[1].caption=L"A move is immediately hidden as a question mark.";
        if(!frames.empty())frames.back().caption=L"Remember the hidden squares to plan your next move.";
        return frames;
    }
    std::wstring demoRule() const override { return L"Remember the hidden marks and use your turn to complete three in a row."; }
};

// The project copy does not include XOBoard/XOMinimaxPlayer; this local fallback
// keeps the requested classic 3×3 game playable without touching the course files.
class ClassicXOBoard final : public bgf::Board<char> {
public:
    ClassicXOBoard() : bgf::Board<char>(3,3,' ') {}
    bool update_board(const bgf::Move<char>& m) override {
        if(!in_bounds(m.get_x(),m.get_y()) || board[m.get_x()][m.get_y()]!=' ') return false;
        board[m.get_x()][m.get_y()]=m.get_symbol(); ++n_moves; return true;
    }
    bool is_win(const bgf::Player<char>& p) const override {
        const char s=p.get_symbol();
        for(int i=0;i<3;++i) if((board[i][0]==s&&board[i][1]==s&&board[i][2]==s)||(board[0][i]==s&&board[1][i]==s&&board[2][i]==s))return true;
        return (board[0][0]==s&&board[1][1]==s&&board[2][2]==s)||(board[0][2]==s&&board[1][1]==s&&board[2][0]==s);
    }
    bool is_draw(const bgf::Player<char>&) const override { return n_moves==9; }
    bool undo_move(const bgf::Move<char>& m) override {
        if(!in_bounds(m.get_x(),m.get_y()) || board[m.get_x()][m.get_y()]!=m.get_symbol())return false;
        board[m.get_x()][m.get_y()]=' ';--n_moves;return true;
    }
    std::unique_ptr<bgf::Board<char>> clone() const override { return std::make_unique<ClassicXOBoard>(*this); }
    std::vector<bgf::Move<char>> get_valid_moves(char s) const override {
        std::vector<bgf::Move<char>> out; for(int r=0;r<3;++r)for(int c=0;c<3;++c)if(board[r][c]==' ')out.emplace_back(r,c,s); return out;
    }
};
class ClassicXOSmartPlayer final : public bgf::Player<char> {
    char other() const { return symbol=='X'?'O':'X'; }
    int search(ClassicXOBoard& b,char turn,int depth) const {
        bgf::Player<char> me(name,symbol,bgf::PlayerType::AI),opp("Opponent",other(),bgf::PlayerType::AI);
        if(b.is_win(me))return 10-depth;
        if(b.is_win(opp))return depth-10;
        if(b.is_draw(me))return 0;
        int best=turn==symbol?-100:100;
        for(const auto& move:b.get_valid_moves(turn)) {
            b.update_board(move);const int score=search(b,turn==symbol?other():symbol,depth+1);b.undo_move(move);
            best=turn==symbol?std::max(best,score):std::min(best,score);
        }
        return best;
    }
public:
    ClassicXOSmartPlayer(std::string n,char s):bgf::Player<char>(std::move(n),s,bgf::PlayerType::AI){}
    std::optional<bgf::Move<char>> choose_move() override {
        if(!get_board_ptr())return std::nullopt;
        auto copy=get_board_ptr()->clone();auto* b=dynamic_cast<ClassicXOBoard*>(copy.get());if(!b)return std::nullopt;
        int best=-100;std::optional<bgf::Move<char>> result;
        for(const auto& m:b->get_valid_moves(symbol)){b->update_board(m);int score=search(*b,other(),1);b->undo_move(m);if(score>best){best=score;result=m;}}
        return result;
    }
};
class ClassicXOAdapter final : public EngineAdapter<char,ClassicXOBoard> {
    std::array<char,2> symbols() const override { return {'X','O'}; }
    std::shared_ptr<bgf::Player<char>> smartPlayer(const std::string& n,char s) override { return std::make_shared<ClassicXOSmartPlayer>(n,s); }
    bool handleCell(int r,int c) override { return apply(bgf::Move<char>(r,c,activeSymbol())); }
public:
    GameInfo info() const override { return {L"Tic-Tac-Toe",L"The classic. Make your mark.",0xFF65A9F3,GameEmblem::XO}; }
    int demoRows() const override { return 3; }
    int demoColumns() const override { return 3; }
    std::vector<DemoFrame> demoSnapshots() const override {
        auto frames=makeDemoSnapshots(3,3,' ',{{0,0,'X'},{1,0,'O'},{0,1,'X'},{1,1,'O'},{0,2,'X'}});
        if(frames.size()>1)frames[1].caption=L"Players alternate placing X and O.";
        if(frames.size()>5) {
            frames[5].caption=L"Three X marks in a row: X wins!";
            frames[5].highlights.push_back({{0,0},{0,1},{0,2}});
        }
        return frames;
    }
    std::wstring demoRule() const override { return L"Take turns; the first player to make three in a row wins."; }
    std::vector<WinningLine> findWinningLines(const std::vector<std::vector<int>>& matrix,int symbol) const override {
        return findClassicThreeLines(matrix,symbol);
    }
};

inline std::vector<std::unique_ptr<IGameAdapter>> makeGames() {
    std::vector<std::unique_ptr<IGameAdapter>> games;
    games.emplace_back(std::make_unique<ClassicXOAdapter>());
    games.emplace_back(std::make_unique<MisereAdapter>());
    games.emplace_back(std::make_unique<DiamondAdapter>());
    games.emplace_back(std::make_unique<SUSAdapter>());
    games.emplace_back(std::make_unique<FourAdapter>());
    games.emplace_back(std::make_unique<FiveAdapter>());
    games.emplace_back(std::make_unique<WordAdapter>());
    games.emplace_back(std::make_unique<NumericalAdapter>());
    games.emplace_back(std::make_unique<PyramidAdapter>());
    games.emplace_back(std::make_unique<SlidingAdapter>());
    games.emplace_back(std::make_unique<InfinityAdapter>());
    games.emplace_back(std::make_unique<MemoryAdapter>());
    return games;
}

} // namespace boardgui
