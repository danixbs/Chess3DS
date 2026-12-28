#pragma once
#include "search.hpp"
namespace engine {
struct Profile {
    const char *name,*rank,*style,*description;
    Limits limits;
    int tolerance,errorPercent;
    int color;
};
inline constexpr Profile profiles[]={
    {"Milo","Starter","Curious","Tries simple ideas and misses threats.",{1,160,240,1},350,55,0xf2bc62},
    {"Finn","Beginner","Careful","Develops pieces and spots loose pawns.",{2,290,900,2},165,36,0x82c9dc},
    {"Luna","Casual","Balanced","Looks for safe trades and simple forks.",{3,440,2800,3},80,26,0xc3a3ec},
    {"Blaze","Advanced","Attacker","Builds pressure near your king.",{4,780,8000,4,Style::Attack},45,18,0xf48860},
    {"Atlas","Club","Positional","Values pawn chains and outposts.",{5,1200,18000,4,Style::Position},24,12,0x8bc68c},
    {"Nova","Expert","Tactical","Searches deeper in sharp exchanges.",{6,1750,40000,6,Style::Tactics},0,0,0x72d5c6},
    {"Orion","Master","Precise","Balances threats and long-term plans.",{8,2600,90000,6},0,0,0x96a8ec},
    {"Titan","Maximum","All-round","Uses the largest search budget.",{12,4900,300000,7},0,0,0xdec270}
};
inline Limits budget(int level,uint64_t remaining,bool extended){
    Limits limits=profiles[level].limits;
    if(extended&&level>=5){limits.ms=limits.ms*3/2;limits.nodes*=2;}
    if(remaining)limits.ms=std::min(limits.ms,int(std::max<uint64_t>(1,remaining/25)));
    return limits;
}
inline Move choose(const Result& r,int level,unsigned roll){
    const auto& profile=profiles[level];
    if(!r.line.count)return {};
    if(!profile.tolerance||std::abs(r.score)>29000||int(roll%100)>=profile.errorPercent)return r.line.moves[0];
    int count=0;
    for(int i=0;i<r.alternatives;i++)if(r.scores[i]>=r.score-profile.tolerance&&
        !same(r.candidates[i],r.line.moves[0]))count++;
    if(count){
        int pick=(roll/100)%count;
        for(int i=0;i<r.alternatives;i++)if(r.scores[i]>=r.score-profile.tolerance&&
            !same(r.candidates[i],r.line.moves[0])&&pick--==0)return r.candidates[i];
    }
    return r.line.moves[0];
}
// Original coordinate sequences, matched against the complete starting prefix.
inline Move book(const chess::Game& game,unsigned random,Move last){
    static constexpr const char* lines[]={
        "e2e4e7e5g1f3b8c6f1c4g8f6d2d3f8c5",
        "e2e4e7e5g1f3b8c6f1b5a7a6b5a4g8f6",
        "e2e4c7c5g1f3d7d6d2d4c5d4f3d4g8f6",
        "e2e4c7c5g1f3b8c6d2d4c5d4f3d4",
        "e2e4e7e6d2d4d7d5b1c3g8f6",
        "e2e4c7c6d2d4d7d5b1c3d5e4",
        "d2d4d7d5c2c4e7e6b1c3g8f6",
        "d2d4g8f6c2c4g7g6b1c3f8g7",
        "d2d4d7d5g1f3g8f6c1f4e7e6",
        "d2d4g8f6c2c4e7e6g1f3d7d5",
        "c2c4e7e5b1c3g8f6g2g3",
        "c2c4c7c5g1f3b8c6","g1f3d7d5d2d4g8f6","g1f3g8f6c2c4g7g6"
    };
    if(game.cursor>=8||key(game.positions[0])!=key(Position{}))return {};
    Move options[16];int count=0;
    for(auto line:lines){
        for(size_t i=0;*line;++i,line+=4){
            Move m{chess::parseSquare(line[0],line[1]),chess::parseSquare(line[2],line[3])};
            if(i==game.cursor){
                if(std::none_of(options,options+count,[&](Move v){return same(v,m);}))options[count++]=m;
                break;
            }
            if(!same(m,game.positions[i+1].last))break;
        }
    }
    if(!count)return {};
    int pick=random%count;
    if(count>1&&same(last,options[pick]))pick=(pick+1)%count;
    return options[pick];
}
}
