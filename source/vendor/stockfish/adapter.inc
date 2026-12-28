// Chess3DS 0.12.0. Single-worker search driver for Stockfish 8 (GPL-3.0-or-later).
#include "../../stockfish.hpp"
#include <new>
namespace PSQT { void init(); }
void prefetch(void*) {}
namespace UCI {
std::string square(Square sq) {
    return std::string(1,'a'+int(file_of(sq)))+char('1'+int(rank_of(sq)));
}
}
namespace {
unsigned long long deadline;
unsigned long long (*millis)();
std::atomic<bool>* cancelled;
unsigned visits;
void check_time(){
    if((++visits&127)==0 && (cancelled->load()||millis()>=deadline))Signals.stop=true;
}
string uciToken(Move move){
    Square from=from_sq(move),to=to_sq(move);
    if(type_of(move)==CASTLING)to=Square(int(from)+(from<to?2:-2));
    string text=UCI::square(from)+UCI::square(to);
    if(type_of(move)==PROMOTION)text+="  nbrq"[promotion_type(move)];
    return text;
}
string formatLine(const RootMove& root){
    string out;
    for(auto m:root.pv){
        if(!out.empty())out+=' ';
        out+=uciToken(m);
        if(out.size()>32)break;
    }
    return out;
}
int normalize(Value score){
    if(abs(score)>=VALUE_MATE_IN_MAX_PLY)
        return (score>0?1:-1)*(30000-std::max(0,int(VALUE_MATE-abs(score))-1));
    return int(score)*100/PawnValueEg;
}
bool iteration(Thread& worker,RootMoves& candidates,int depth){
    Stack frames[MAX_PLY+9]{};
    worker.PVIdx=0;
    worker.rootMoves.swap(candidates);
    search<PV>(worker.rootPos,frames+5,-VALUE_INFINITE,VALUE_INFINITE,Depth(depth*ONE_PLY),false);
    worker.rootMoves.swap(candidates);
    if(Signals.stop)return false;
    std::stable_sort(candidates.begin(),candidates.end());
    return true;
}
}
bool classic::analyze(const std::string& fen,const std::string& played,std::atomic<bool>& cancel,
                      unsigned budgetMs,unsigned long long (*clockMs)(),Result& result){
    static std::atomic_flag used=ATOMIC_FLAG_INIT;
    if(used.test_and_set())return false;
    struct Release{~Release(){used.clear();}} release;
    static bool initialized=false;
    if(!initialized){
        PSQT::init();Bitboards::init();Position::init();Bitbases::init();
        Search::init();Pawns::init();initialized=true;
    }
    TT.resize(1);
    if(!TT.available()||cancel.load())return false;
    TT.new_search();
    std::unique_ptr<Thread> worker(new(std::nothrow) Thread());
    if(!worker)return false;
    worker->history.clear();worker->counterMoves.clear();
    worker->fromTo.clear();worker->counterMoveHistory.clear();
    StateInfo state{};
    worker->rootPos.set(fen,false,&state,worker.get());
    RootMoves all,chosen;
    for(auto m:MoveList<LEGAL>(worker->rootPos)){
        all.emplace_back(m);
        if(!played.empty()&&uciToken(m)==played)chosen.emplace_back(m);
    }
    if(all.empty()||(!played.empty()&&chosen.empty()))return false;
    millis=clockMs;cancelled=&cancel;visits=0;deadline=millis()+budgetMs;
    Signals.stop=false;
    for(int depth=1;depth<=14&&!cancel.load();depth++){
        if(!iteration(*worker,all,depth))break;
        Result complete;
        complete.depth=depth;
        complete.score=complete.actual=normalize(all[0].score);
        complete.bestLine=complete.playedLine=formatLine(all[0]);
        if(!chosen.empty()&&chosen[0].pv[0]!=all[0].pv[0]){
            if(!iteration(*worker,chosen,depth))break;
            complete.actual=normalize(chosen[0].score);
            complete.playedLine=formatLine(chosen[0]);
        }
        result=std::move(complete);
        if(millis()>=deadline||(depth>=4&&abs(result.score)>29980&&abs(result.actual)>29980))break;
    }
    return result.depth>0&&!cancel.load();
}
