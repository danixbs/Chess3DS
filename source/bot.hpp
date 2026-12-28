#pragma once
#include "engine/profiles.hpp"
namespace engine {
inline std::vector<Move> moves(const Position& p){
    std::vector<Move> result;
    for(int i=0;i<64;i++)if(p.board[i]*p.side>0)
        p.generate(i,[&](Move m){result.push_back(m);});
    return result;
}
class Bot {
    uint32_t randomState=0x9e3779b9u;
    Move lastOpening{};
    Position root;
    History previous;
    Limits config{};
    std::atomic<bool> stop{false};
    int strength=0;
    unsigned roll=0;
    size_t cursor=0;
    Move answer;
    std::unique_ptr<Search> search;
#ifdef __3DS__
    Thread worker=nullptr;
    static void entry(void* context){static_cast<Bot*>(context)->compute();}
#endif
    void compute(){
        auto r=search->run(root,config,previous,&stop,profiles[strength].tolerance);
        answer=choose(r,strength,roll);
    }
    bool commit(chess::Game& g){
        if(stop||g.cursor!=cursor||key(g.current())!=key(root))return false;
        if(answer.from>=0&&g.play(answer))return true;
        // A tiny clock budget or failed thread creation still needs a legal reply.
        for(int i=0;i<64;i++){
            auto options=g.current().legal(i);
            if(!options.empty())return g.play(options.front());
        }
        return false;
    }
public:
    int level=2;
    bool extended=false;
    uint32_t random(){
        randomState^=randomState<<13;
        randomState^=randomState>>17;
        randomState^=randomState<<5;
        return randomState;
    }
    void seed(uint32_t s){randomState=s?s:0x9e3779b9u;}
    bool busy()const{
#ifdef __3DS__
        return worker!=nullptr;
#else
        return false;
#endif
    }
    void reset(){
        stop=true;
#ifdef __3DS__
        if(worker){
            threadJoin(worker,UINT64_MAX);
            threadFree(worker);worker=nullptr;
        }
#endif
    }
    ~Bot(){reset();}
    bool tick(chess::Game& game,uint64_t remaining=0){
#ifdef __3DS__
        if(worker){
            if(threadJoin(worker,0)!=0)return false;
            threadFree(worker);worker=nullptr;
            return commit(game);
        }
#endif
        if(game.cursor!=game.moves.size()||game.status())return false;
        auto opening=book(game,random(),lastOpening);
        if(opening.from>=0&&game.play(opening)){
            lastOpening=opening;
            return true;
        }
        root=game.current();cursor=game.cursor;previous.load(game);
        strength=std::clamp(level,0,7);roll=random();answer={};stop=false;
        config=budget(strength,remaining,extended);
        if(!search)search.reset(new(std::nothrow) Search);
        if(!search)return commit(game);
#ifdef __3DS__
        worker=threadCreate(entry,this,96*1024,0x33,-2,false);
        if(worker)return false;
#else
        compute();
#endif
        return commit(game);
    }
};
}
