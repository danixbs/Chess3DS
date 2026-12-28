#pragma once
#include "evaluation.hpp"
#include <atomic>
#include <cstdint>
#include <memory>
#ifdef __3DS__
#include <3ds.h>
#else
#include <chrono>
#endif

namespace engine {
using chess::Move;
using chess::Position;
inline uint64_t nowMs(){
#ifdef __3DS__
    return svcGetSystemTick()/(SYSCLOCK_ARM11/1000);
#else
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
#endif
}
inline bool same(Move a,Move b){return a.from==b.from&&a.to==b.to&&a.promotion==b.promotion;}
inline bool promotion(const Position& p,Move m){
    return std::abs(p.board[m.from])==chess::Pawn&&(m.to<8||m.to>=56);
}
inline bool capture(const Position& p,Move m){
    return p.board[m.to]||(m.to==p.ep&&std::abs(p.board[m.from])==chess::Pawn);
}
struct MoveList {
    Move data[256];
    int count=0;
    void generate(const Position& p,bool quietLeaf=false){
        count=0;
        for(int i=0;i<64;i++)if(p.board[i]*p.side>0){
            p.generate(i,[&](Move m){
                if(count<256)data[count++]=m;
                if(promotion(p,m))for(int t=chess::Knight;t<chess::Queen&&count<256;t++)data[count++]={i,m.to,t};
            },quietLeaf&&count>0); // Keep one legal move for the stalemate test.
        }
    }
};
constexpr auto makeKeys(){
    std::array<uint64_t,13*64+16+9+1> keys{};
    uint64_t state=0x94d049bb133111ebULL;
    for(auto& k:keys){
        state^=state<<13;state^=state>>7;state^=state<<17;
        k=state;
    }
    return keys;
}
inline uint64_t key(const Position& p){
    static constexpr auto keys=makeKeys();
    int ep=p.effectiveEp();
    uint64_t k=keys[832+p.rights]^keys[848+(ep<0?8:ep%8)];
    if(p.side<0)k^=keys.back();
    for(int i=0;i<64;i++)if(p.board[i])k^=keys[64*(p.board[i]+6)+i];
    return k;
}
struct History {
    uint64_t keys[128]{};
    int root=0;
    void load(const chess::Game& g, size_t rewind=0){
        const size_t cursor=g.cursor-std::min(g.cursor,rewind);
        root=0;
        for(size_t n=cursor;n&&root<100;n--){
            const auto& p=g.positions[n-1];auto m=g.positions[n].last;
            if(m.from<0||std::abs(p.board[m.from])==chess::Pawn||p.board[m.to])break;
            root++;
        }
        for(int i=0;i<root;i++)keys[i]=key(g.positions[cursor-root+i]);
    }
};
struct Line {
    Move moves[12]{};
    int count=0;
    void prepend(Move m,const Line& child){
        moves[0]=m;count=std::min(12,child.count+1);
        std::copy_n(child.moves,count-1,moves+1);
    }
};
struct Limits {
    int depth,ms,nodes,quietDepth;
    Style style=Style::Balanced;
};
struct Result {
    Line line;
    int score=0,depth=0,nodes=0,runner=-32000;
    int alternatives=0;
    Move candidates[256]{};
    int scores[256]{};
};
class Search {
    static constexpr int maxPly=22;
    static constexpr int mate=30000,inf=32000;
    struct Entry {
        uint64_t hash;
        int16_t score;
        uint16_t move;
        uint8_t depth,flag,half;
    };
    struct Frame {
        MoveList moves;
        int ranks[256];
        Move killers[2];
    };
    Entry table[8192]{};
    Frame stack[maxPly+1];
    int historyScore[2][64][64]{};
    const std::atomic<bool>* stop=nullptr;
    uint64_t deadline=0;
    Limits limits{};
    History path;
    bool aborted=false;
    int nodes=0;
    static unsigned code(Move m){return (m.from<<9)|(m.to<<3)|m.promotion;}
    bool done(){
        if(nodes>=limits.nodes||(stop&&stop->load(std::memory_order_relaxed))||
           ((nodes&15)==0&&nowMs()>=deadline))aborted=true;
        return aborted;
    }
    bool repeated(int ply,int half)const{
        int at=path.root+ply;
        int seen=1;
        for(int i=at-2;i>=std::max(0,at-half);i-=2)
            if(path.keys[i]==path.keys[at]&&++seen==3)return true;
        return false;
    }
    int rank(const Position& p,Move m,const Frame& f,unsigned preferred)const{
        if(code(m)==preferred)return 100000;
        if(promotion(p,m))return 18000+values[m.promotion];
        if(capture(p,m))return 9000+8*values[std::abs(p.board[m.to])]-values[std::abs(p.board[m.from])];
        if(same(f.killers[0],m))return 8000;
        if(same(f.killers[1],m))return 7000;
        return historyScore[p.side<0][m.from][m.to];
    }
    static int fromTable(int score,int ply){
        return score>29000?score-ply:score<-29000?score+ply:score;
    }
    int visit(const Position& p,int depth,int ply,int alpha,int beta,int half,Line& line,
              Result* root=nullptr,int tolerance=0){
        if(done())return 0;
        ++nodes;
        uint64_t hash=key(p);
        path.keys[path.root+ply]=hash;
        auto& f=stack[ply];
        bool inCheck=p.check(p.side);
        f.moves.generate(p,depth<=0&&!inCheck);
        if(!f.moves.count)return inCheck?-mate+ply:0;
        if(half>=100||repeated(ply,half)||chess::insufficientMaterial(p))return 0;
        int originalAlpha=alpha,best=-inf;
        auto& entry=table[hash&8191];
        bool hit=entry.flag&&entry.hash==hash;
        // For reversible paths a cached score can depend on previous occurrences.
        // Use the move for ordering only, and always rebuild principal variations.
        if(hit&&depth>0&&entry.depth>=depth&&!half&&!entry.half&&beta==alpha+1){
            int stored=fromTable(entry.score,ply);
            if(entry.flag==1||(entry.flag==2&&stored>=beta)||(entry.flag==3&&stored<=alpha))return stored;
        }
        if(ply==maxPly||(depth<=-limits.quietDepth&&!inCheck))return p.side*evaluate(p,limits.style);
        if(depth<=0&&!inCheck){
            best=p.side*evaluate(p,limits.style);
            if(best>=beta)return best;
            alpha=std::max(alpha,best);
        }
        int count=0;
        for(int i=0;i<f.moves.count;i++){
            auto m=f.moves.data[i];
            if(depth<=0&&!inCheck&&!capture(p,m)&&!promotion(p,m))continue;
            f.ranks[count]=rank(p,m,f,hit?entry.move:0);
            f.moves.data[count++]=m;
        }
        Move bestMove;
        for(int i=0;i<count;i++){
            int top=i;
            for(int j=i+1;j<count;j++)if(f.ranks[j]>f.ranks[top])top=j;
            std::swap(f.ranks[i],f.ranks[top]);
            std::swap(f.moves.data[i],f.moves.data[top]);
            auto m=f.moves.data[i];
            auto child=p;child.apply(m);
            int nextHalf=(std::abs(p.board[m.from])==chess::Pawn||p.board[m.to])?0:half+1;
            Line pv;
            int value;
            // Full scores for every move within the profile's selection window.
            if(tolerance){
                int floor=std::max(-inf,alpha-tolerance-1);
                value=-visit(child,depth-1,ply+1,-inf,-floor,nextHalf,pv);
            }
            else if(i&&depth>=2){
                value=-visit(child,depth-1,ply+1,-alpha-1,-alpha,nextHalf,pv);
                if(!aborted&&value>alpha&&value<beta){
                    pv.count=0;
                    value=-visit(child,depth-1,ply+1,-beta,-alpha,nextHalf,pv);
                }
            }else value=-visit(child,depth-1,ply+1,-beta,-alpha,nextHalf,pv);
            if(aborted)return 0;
            if(root){
                root->scores[i]=value;root->candidates[i]=m;root->alternatives=i+1;
                root->runner=std::max(root->runner,std::min(best,value));
            }
            if(value>best){best=value;bestMove=m;line.prepend(m,pv);}
            alpha=std::max(alpha,value);
            if(alpha>=beta){
                if(depth>0&&!capture(p,m)&&!promotion(p,m)){
                    if(!same(f.killers[0],m)){f.killers[1]=f.killers[0];f.killers[0]=m;}
                    int& bonus=historyScore[p.side<0][m.from][m.to];
                    bonus=std::min(6000,bonus+depth*depth);
                }
                break;
            }
        }
        if(depth>0&&bestMove.from>=0){
            int bound=best<=originalAlpha?3:best>=beta?2:1;
            entry={hash,int16_t(fromTable(best,-ply)),uint16_t(code(bestMove)),uint8_t(depth),uint8_t(bound),uint8_t(half)};
        }
        return best;
    }
public:
    void begin(Limits config,const History& previous,const std::atomic<bool>* cancel=nullptr){
        limits=config;path=previous;stop=cancel;nodes=0;aborted=false;
        deadline=nowMs()+limits.ms;
        std::fill_n(table,8192,Entry{});
    }
    bool iteration(const Position& p,int depth,Result& r,int tolerance=0){
        r=Result{};
        r.score=visit(p,depth,0,-inf,inf,path.root,r.line,&r,tolerance);
        r.nodes=nodes;r.depth=depth;
        return !aborted;
    }
    bool compare(const Position& p,Move m,int depth,Line& line,int& score){
        auto child=p;child.apply(m);
        Line pv;
        int half=(std::abs(p.board[m.from])==chess::Pawn||p.board[m.to])?0:path.root+1;
        score=-visit(child,depth-1,1,-inf,inf,half,pv);
        line.prepend(m,pv);
        return !aborted;
    }
    Result run(const Position& p,Limits config,const History& previous={},const std::atomic<bool>* cancel=nullptr,int tolerance=0){
        begin(config,previous,cancel);
        Result best;
        for(int depth=1;depth<=config.depth;++depth){
            Result candidate;
            if(!iteration(p,depth,candidate,tolerance))break;
            best=candidate;
            if(!best.line.count||std::abs(best.score)>=mate-maxPly)break;
        }
        best.nodes=nodes;
        return best;
    }
};
}
