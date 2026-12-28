#pragma once
#include "../chess.hpp"
namespace engine {
enum class Style {Balanced, Attack, Position, Tactics};
constexpr int values[]={0,100,320,333,510,930,0};
inline int center(int sq){
    return 7-(std::abs(2*(sq%8)-7)+std::abs(2*(sq/8)-7))/2;
}
inline int distance(int a,int b){
    return std::max(std::abs(a/8-b/8),std::abs(a%8-b%8));
}
// White centipawns. Phase 24 is the starting material, 0 is a pawn ending.
inline int evaluate(const chess::Position& p,Style style=Style::Balanced){
    using namespace chess;
    int pawns[2][10]{},kings[2]{},bishops[2]{},material[2]{};
    int phase=0,score=0;
    constexpr int weights[]={0,0,1,1,2,4,0};
    for(int i=0;i<64;i++){
        int piece=p.board[i],c=piece<0,t=std::abs(piece);
        if(!piece)continue;
        if(t==Pawn)++pawns[c][1+i%8];
        if(t==King)kings[c]=i;
        if(t==Bishop)++bishops[c];
        phase+=weights[t];material[c]+=values[t];
    }
    phase=std::min(24,phase);
    for(int c=0;c<2;++c){
        int sign=c?-1:1;
        score+=sign*(material[c]+(bishops[c]>=2?34:0));
        if(!material[1-c]&&material[c]>=values[Rook]){
            score+=sign*(34*(6-center(kings[1-c]))-16*distance(kings[c],kings[1-c]));
        }
    }
    for(int i=0;i<64;i++){
        int piece=p.board[i];
        if(!piece)continue;
        int c=piece<0,s=c?-1:1,t=std::abs(piece),x=i%8,y=i/8;
        int advance=c?y-1:6-y;
        int mid=0,end=0,bonus=0;
        if(t==Pawn){
            bool passed=true;
            for(int j=1;j<=7;++j){
                int row=y-s*j;
                if(row<0||row>=8)break;
                for(int f=std::max(0,x-1);f<=std::min(7,x+1);++f)
                    if(p.board[row*8+f]==-s*Pawn)passed=false;
            }
            int defects=(pawns[c][x+1]>1)+(!pawns[c][x]&&!pawns[c][x+2]);
            bonus-=defects*(style==Style::Position?19:12);
            mid=center(i)*4+advance*2;
            end=advance*7;
            if(passed){
                mid+=8+advance*advance*2;
                end+=20+advance*advance*7+5*(distance(kings[1-c],i)-distance(kings[c],i));
            }
        }else if(t==King){
            int shield=0;
            for(int dx=-1;dx<=1;dx++)if(Position::inside(x+dx,y-s)&&p.board[i+dx-8*s]==s*Pawn)shield++;
            mid=shield*11-center(i)*9+((x==2||x==6)&&advance==-1?28:0);
            end=center(i)*12;
        }else{
            int mobility=0,pressure=0,control=0;
            auto inspect=[&](int to){
                if(p.board[to]*s<=0)mobility++;
                if(distance(to,kings[1-c])<=1)++pressure;
                if(center(to)>=6)++control;
            };
            if(t==Knight){
                for(int dx:{-2,-1,1,2})for(int sign:{-1,1}){
                    int dy=sign*(3-std::abs(dx));
                    if(Position::inside(x+dx,y+dy))inspect(i+8*dy+dx);
                }
            }else{
                for(int dx=-1;dx<=1;dx++)for(int dy=-1;dy<=1;dy++){
                    if((!dx&&!dy)||(t==Bishop&&(!dx||!dy))||(t==Rook&&dx&&dy))continue;
                    for(int a=x+dx,b=y+dy;Position::inside(a,b);a+=dx,b+=dy){
                        inspect(8*b+a);
                        if(p.board[8*b+a])break;
                    }
                }
            }
            bonus+=mobility*(t==Queen?1:3)+control*3;
            mid+=pressure*(style==Style::Attack?14:7);
            if(t==Knight||t==Bishop){
                bonus+=center(i)*(t==Knight?6:3);
                if(advance==-1)mid-=19;
                bool supported=false,weak=true;
                for(int dx:{-1,1}){
                    if(Position::inside(x+dx,y+s)&&p.board[i+dx+8*s]==s*Pawn)supported=true;
                    if(Position::inside(x+dx,y-s)&&p.board[i+dx-8*s]==-s*Pawn)weak=false;
                }
                if(supported&&weak&&advance>=2)bonus+=style==Style::Position?24:13;
            }
            if(t==Rook&&!pawns[c][x+1])bonus+=pawns[1-c][x+1]?12:24;
            if(style==Style::Tactics)bonus+=mobility+pressure*3;
        }
        score+=s*(bonus+(mid*phase+end*(24-phase))/24);
    }
    return score;
}
}
