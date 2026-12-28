#pragma once
#include <3ds.h>
#include <atomic>
#include "training_data.hpp"
#include "position_text.hpp"
#include "stockfish.hpp"
#include "tactics_format.hpp"

namespace training {
enum class MoveType { None, Book, Forced, Best, Excellent, Good, Inaccuracy, Mistake, Blunder, Miss, Great, Brilliant };
inline const char* moveTypeName(MoveType type){
    constexpr const char* labels[]={"","Book","Forced","Best","Excellent","Good","Inaccuracy","Mistake","Blunder","Miss","Great","Brilliant"};
    return labels[static_cast<int>(type)];
}
// A loss near equality matters more than the same loss with a large advantage.
inline int reviewValue(int score){
    if(score>=29000)return 1000;
    if(score<=-29000)return 0;
    return 500+500*score/(350+std::abs(score));
}
inline MoveType classifyMove(int best,int actual,bool matches,bool book,bool forced){
    if(forced)return MoveType::Forced;
    if(book)return MoveType::Book;
    if(matches||actual>=best)return MoveType::Best;
    int loss=reviewValue(best)-reviewValue(actual);
    if((best>=29000&&actual<450)||(best>=240&&actual<=70&&loss>=150))
        return MoveType::Miss;
    if(loss>=200)return MoveType::Blunder;
    if(loss>=100)return MoveType::Mistake;
    if(loss>=50)return MoveType::Inaccuracy;
    if(loss>=20)return MoveType::Good;
    return MoveType::Excellent;
}
struct AnalysisResult {
    int whiteScore=0, playedWhiteScore=0, depth=0;
    bool compared=false, terminal=false,stockfish=false;
    int displayedScore()const{
        if(!compared)return whiteScore;
        // Mate distances in the search include the ply just played.
        if(std::abs(playedWhiteScore)>=29000)
            return playedWhiteScore+(playedWhiteScore>0?1:-1);
        return playedWhiteScore;
    }
    std::string best, line, playedLine;
    chess::Move bestMove,playedMove;
    MoveType type=MoveType::None;
};
class Analyzer {
    static constexpr int mate=30000;
    static constexpr int infinity=32000;
    static constexpr int maxDepth=9;
    using Line=engine::Line;
    engine::History previous;
    Thread worker=nullptr;
    std::atomic<bool> stop{false};
    chess::Position root;
    chess::Move played;
    bool book=false;
    AnalysisResult pending;
    static int pieceValue(int piece){
        constexpr int values[]={0,100,320,330,500,900,0};
        return values[std::abs(piece)];
    }
    static std::string notationLine(chess::Position position,const Line& line){
        std::string text;
        for(int i=0;i<line.count&&i<4;i++){
            if(i)text+=" ";
            text+=chess::notation(position,line.moves[i]);
            position.apply(line.moves[i]);
        }
        return text;
    }
    static bool confirmedSacrifice(const chess::Position& root,const Line& pv){
        if(pv.count<2)return false;
        auto move=pv.moves[0];
        auto reply=pv.moves[1];
        return reply.to==move.to&&!promotes(root,move)&&
            pieceValue(root.board[move.from])-pieceValue(root.board[move.to])>=300;
    }
    static unsigned long long clockMs(){
        auto t=svcGetSystemTick();
        return t/SYSCLOCK_ARM11*1000+(t%SYSCLOCK_ARM11)*1000/SYSCLOCK_ARM11;
    }
    static Line decodeLine(chess::Position p,const std::string& pv){
        Line line{};std::istringstream input(pv);std::string token;
        while(input>>token&&line.count<4){
            chess::Move move;
            if(!tactics::uci(p,token,move))break;
            line.moves[line.count++]=move;p.apply(move);
        }
        return line;
    }
    bool runClassic(){
        bool compare=played.from>=0&&tactics::legal(root,played);
        std::string uci;
        if(compare){
            uci=chess::square(played.from)+chess::square(played.to);
            if(promotes(root,played))uci+="  nbrq"[played.promotion];
        }
        classic::Result result;
        if(!classic::analyze(chess::toFen(root),uci,stop,budget,clockMs,result))return false;
        auto pv=decodeLine(root,result.bestLine);
        auto actual=decodeLine(root,result.playedLine);
        if(!pv.count||(compare&&(!actual.count||!sameMove(actual.moves[0],played))))return false;
        pending.stockfish=true;
        pending.depth=result.depth;pending.whiteScore=root.side*result.score;
        pending.bestMove=pv.moves[0];pending.best=chess::notation(root,pv.moves[0]);
        pending.line=notationLine(root,pv);
        if(compare){
            pending.compared=true;pending.playedMove=played;
            pending.playedWhiteScore=root.side*result.actual;pending.playedLine=notationLine(root,actual);
            bool best=sameMove(played,pv.moves[0]);
            bool forced=legalMoves(root).size()==1;
            if(result.depth>=3||forced||book||std::abs(result.actual)>=29000)
                pending.type=classifyMove(result.score,result.actual,best,book,forced);
            if(result.depth>=4&&pending.type==MoveType::Best&&confirmedSacrifice(root,actual)&&result.actual>=0)
                pending.type=result.actual>=200?MoveType::Brilliant:MoveType::Great;
        }
        return true;
    }
    unsigned budget=1300;
    void run(){
        if(runClassic()||stop)return;
        auto search=std::unique_ptr<engine::Search>(new(std::nothrow) engine::Search);
        if(!search)return;
        search->begin({maxDepth,1200,85000,6},previous,&stop);
        auto moves=legalMoves(root);
        bool forced=moves.size()==1;
        bool hasPlayed=std::any_of(moves.begin(),moves.end(),[&](chess::Move move){return sameMove(move,played);});
        chess::Move preferred;
        for(int depth=1;depth<=maxDepth;depth++){
            engine::Result iteration;
            if(!search->iteration(root,depth,iteration))break;
            const auto& pv=iteration.line;
            int runnerUpBound=iteration.runner;
            int score=iteration.score;
            AnalysisResult result;
            result.whiteScore=root.side*score;result.depth=depth;result.terminal=pv.count==0;
            if(result.terminal){pending=result;return;}
            preferred=pv.moves[0];
            result.bestMove=preferred;
            result.best=chess::notation(root,preferred);
            result.line=notationLine(root,pv);
            if(hasPlayed){
                int value=score;
                bool matches=sameMove(preferred,played);
                result.playedMove=played;
                if(matches)result.playedLine=result.line;
                else{
                    Line actual;
                    if(!search->compare(root,played,depth,actual,value))break;
                    result.playedLine=notationLine(root,actual);
                }
                result.compared=true;
                result.playedWhiteScore=root.side*value;
                if(depth>=2||forced||book)result.type=classifyMove(score,value,matches,book,forced);
                // Root alternatives that fail low give upper bounds. Award a
                // special label only when even the best such bound is far lower.
                if(result.type==MoveType::Best&&matches&&depth>=3&&runnerUpBound>-infinity&&
                   score>=-40&&reviewValue(score)-reviewValue(runnerUpBound)>=180){
                    result.type=score>=200&&confirmedSacrifice(root,pv)?MoveType::Brilliant:MoveType::Great;
                }
            }
            pending=std::move(result);
            if(depth>=2&&std::abs(score)>=mate-maxDepth)break;
        }
    }
    static void entry(void* arg){static_cast<Analyzer*>(arg)->run();}
public:
    ~Analyzer(){cancel();if(worker){threadJoin(worker,UINT64_MAX);threadFree(worker);}}
    AnalysisResult result;
    bool busy()const{return worker!=nullptr;}
    bool start(const chess::Position& p,chess::Move actual={},bool fromBook=false,const chess::Game* game=nullptr,size_t rewind=0){
        if(worker)return false;
        previous={};if(game)previous.load(*game,rewind);
        root=p;played=actual;book=fromBook;pending={};result={};stop=false;
        bool enhanced=false;
        if(R_SUCCEEDED(APT_CheckNew3DS(&enhanced))&&enhanced)budget=1700;
        worker=threadCreate(entry,this,320*1024,0x33,-2,false);
        return worker!=nullptr;
    }
    void cancel(){stop=true;result={};}
    bool poll(){
        if(!worker||threadJoin(worker,0)!=0)return false;
        threadFree(worker);worker=nullptr;
        if(!stop)result=std::move(pending);
        return true;
    }
    static std::string scoreText(int score){
        if(std::abs(score)>=29000){
            int moves=(mate-std::abs(score)+1)/2;
            return std::string(score>0?"White":"Black")+(moves?" mate "+std::to_string(moves):" mates");
        }
        char value[24];
        int magnitude=std::abs(score);
        snprintf(value,sizeof(value),"%s%d.%02d",score<0?"-":"+",magnitude/100,magnitude%100);
        return value;
    }
};
}
