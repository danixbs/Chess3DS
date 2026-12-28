#pragma once
#include "tactics_bank.hpp"
#include "pgn.hpp"
#include <sstream>

namespace tactics {
struct Task {
    string id,themes;
    int rating=0;
    chess::Game game;
};
inline bool themeWord(const string& s){
    if(s.empty()||s.size()>40)return false;
    for(char c:s)if(!std::isalnum((unsigned char)c))return false;
    return true;
}
inline bool validBoard(const chess::Position& p){
    int kings[2]{},pawns[2]{},pieces[2]{};
    for(int i=0;i<64;i++){
        int v=p.board[i],s=v<0;
        if(!v)continue;
        if(std::abs(v)>6||++pieces[s]>16)return false;
        if(std::abs(v)==chess::King)kings[s]++;
        if(std::abs(v)==chess::Pawn&&(i<8||i>=56||++pawns[s]>8))return false;
    }
    return kings[0]==1&&kings[1]==1&&!p.check(-p.side);
}
inline bool sameBoard(const chess::Position& a,const chess::Position& b){
    return a.side==b.side&&a.board==b.board&&a.rights==b.rights&&a.effectiveEp()==b.effectiveEp();
}
struct DailyInput {
    string id,pgn,fen,lastMove;
    int initialPly=-1,rating=0;
    std::vector<string> themes,solution;
    bool build(Task& out)const{
        if(!validId(id)||initialPly<0||initialPly>=1024||rating<1||rating>5000||
           solution.empty()||solution.size()>31||solution.size()%2!=1||themes.size()>80)return false;
        Task next;next.id=id;next.rating=rating;
        for(auto& t:themes){
            if(!themeWord(t))return false;
            if(!next.themes.empty())next.themes+=" ";
            next.themes+=t;
        }
        // initialPly is the zero-based index of the last game move.
        // solution[0] is the player's first move, unlike CSV Moves[0].
        premium::PgnGame game;
        string why;chess::Position p;int full=1,half=0;
        if(pgn.empty()||pgn.size()>32768||!premium::parsePgn(pgn,game,why)||
           game.moves.size()<=size_t(initialPly)||!chess::parseFen(game.fen,p,half,full,why))return false;
        for(int i=0;i<=initialPly;i++){
            const auto m=game.moves[i];
            if(!legal(p,m))return false;
            if(i==initialPly&&!lastMove.empty()){
                chess::Move last;
                if(!uci(p,lastMove,last)||encode(last)!=encode(m))return false;
            }
            if(p.side<0)full++;
            p.apply(m);
        }
        if(!validBoard(p))return false;
        if(!fen.empty()){
            chess::Position supplied;int h,f;
            if(!chess::parseFen(fen,supplied,h,f,why)||!sameBoard(p,supplied))return false;
        }
        next.game.reset(p,full);
        for(auto& token:solution){
            chess::Move m;
            if(!uci(next.game.current(),token,m)||!next.game.play(m))return false;
        }
        if(std::find(themes.begin(),themes.end(),"mateIn1")!=themes.end()&&
           (solution.size()!=1||!mate(next.game.current())))return false;
        next.game.cursor=0;
        out=std::move(next);return true;
    }
};
}
