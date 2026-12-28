#pragma once
#include "fen.hpp"
#include <cstdint>
#include <cstring>
#include <cstdio>

namespace tactics {
// Fixed stride, little endian. PC writer and ARM reader share this exact layout.
constexpr uint32_t maxCount=500000;
constexpr unsigned maxLine=16;
struct Record {
    char id[5]{};
    uint8_t popularity=0;
    uint16_t rating=0;
    uint8_t tags[16]{}, board[32]{}, turn=0, ep=0;
    uint16_t full=1;
    uint8_t half=0, count=0;
    uint16_t moves[maxLine]{}, crc=0;
};
struct Header {
    char magic[8]{};
    uint32_t count=0, version=0, themes=0, checksum=0;
    char names[128][31]{};
    uint8_t reserved[104]{};
};
static_assert(sizeof(Record)==96 && sizeof(Header)==4096);
inline uint32_t hashBytes(const void* ptr,size_t n,uint32_t h=2166136261u){
    auto b=static_cast<const unsigned char*>(ptr);
    while(n--)h=(h^*b++)*16777619u;
    return h;
}
inline uint16_t checksum(const Record& r){return uint16_t(hashBytes(&r,sizeof(r)-2));}
inline bool validId(const std::string& id){
    if(id.size()!=5)return false;
    for(char c:id)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')))return false;
    return true;
}
inline bool legal(const chess::Position& p,chess::Move m){
    if(m.from<0||m.from>=64||m.to<0||m.to>=64||m.promotion<chess::Knight||m.promotion>chess::Queen)return false;
    bool ok=false;
    p.generate(m.from,[&](chess::Move candidate){if(candidate.to==m.to)ok=true;});
    return ok;
}
inline bool uci(const chess::Position& p,const std::string& s,chess::Move& m){
    if(s.size()!=4&&s.size()!=5)return false;
    for(int i:{0,2})if(s[i]<'a'||s[i]>'h'||s[i+1]<'1'||s[i+1]>'8')return false;
    m={chess::parseSquare(s[0],s[1]),chess::parseSquare(s[2],s[3]),chess::Queen};
    bool promotion=std::abs(p.board[m.from])==chess::Pawn&&(m.to<8||m.to>=56);
    if(promotion!=(s.size()==5))return false;
    if(promotion){
        auto i=std::string("nbrq").find(s[4]);
        if(i==std::string::npos)return false;
        m.promotion=int(i)+chess::Knight;
    }
    return legal(p,m);
}
inline bool mate(const chess::Position& p){
    if(!p.check(p.side))return false;
    for(int sq=0;sq<64;sq++)if(p.board[sq]*p.side>0&&!p.legal(sq).empty())return false;
    return true;
}
inline uint16_t encode(chess::Move m){return uint16_t(m.from|(m.to<<6)|((m.promotion-2)<<12));}
inline chess::Move decode(uint16_t m){return {m&63,(m>>6)&63,2+(m>>12)};}
inline bool has(const Record& r,unsigned bit){return bit<128&&(r.tags[bit/8]&(1u<<(bit%8)));}
inline void pack(Record& r,const chess::Position& p,int half,int full){
    r.turn=p.rights|(p.side<0?16:0);
    r.ep=p.ep+1;r.full=full;r.half=half;
    for(int i=0;i<32;i++)r.board[i]=(p.board[2*i]+6)|((p.board[2*i+1]+6)<<4);
}
inline bool line(const Record& r,chess::Game& game){
    if(r.crc!=checksum(r)||!validId(std::string(r.id,5))||!r.rating||r.count<2||r.count>maxLine||
       r.count%2||r.turn>31||r.ep>64||!r.full)return false;
    chess::Position p;
    for(int i=0;i<64;i++){
        p.board[i]=((r.board[i/2]>>((i%2)*4))&15)-6;
        if(std::abs(p.board[i])>6)return false;
    }
    p.rights=r.turn&15;p.side=(r.turn&16)?-1:1;p.ep=int(r.ep)-1;
    for(unsigned i=0;i<r.count;i++){
        auto m=decode(r.moves[i]);
        if(!legal(p,m))return false;
        if(!i){p.apply(m);game.reset(p,r.full+(p.side==1));}
        else {if(!game.play(m))return false;p=game.current();}
    }
    game.cursor=0;
    return true;
}
}
