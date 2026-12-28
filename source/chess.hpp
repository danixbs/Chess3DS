#pragma once
#include <array>
#include <vector>
#include <string>
#include <cstdlib>
#include <algorithm>

namespace chess {
// Signed pieces, white positive. Squares run a8 to h1.
enum Piece { Pawn=1, Knight, Bishop, Rook, Queen, King };
struct Move { int from=-1, to=-1, promotion=Queen; };
struct Position {
    std::array<int,64> board{};
    int side=1, rights=15, ep=-1;
    int halfmoves=0,fullmove=1;
    Move last{};
    Position() {
        const int row[8]={Rook,Knight,Bishop,Queen,King,Bishop,Knight,Rook};
        for(int i=0;i<8;i++){board[i]=-row[i];board[8+i]=-Pawn;board[48+i]=Pawn;board[56+i]=row[i];}
    }
    static bool inside(int x,int y){return x>=0&&x<8&&y>=0&&y<8;}
    bool attacked(int sq,int by) const {
        int x=sq%8,y=sq/8;
        for(int dy=-1;dy<=1;dy++) for(int dx=-1;dx<=1;dx++) {
            if(!dx&&!dy) continue;
            int nx=x+dx,ny=y+dy,dist=1;
            while(inside(nx,ny)) {
                int p=board[ny*8+nx]*by;
                if(p) {
                    if(p>0 && ((p==King&&dist==1)||(p==Queen)||(p==Rook&&(!dx||!dy))||(p==Bishop&&dx&&dy)||(p==Pawn&&dist==1&&dy==by&&dx))) return true;
                    break;
                }
                nx+=dx;ny+=dy;dist++;
            }
        }
        const int k[8][2]={{1,2},{2,1},{-1,2},{-2,1},{1,-2},{2,-1},{-1,-2},{-2,-1}};
        for(auto &d:k){int a=x+d[0],b=y+d[1];if(inside(a,b)&&board[b*8+a]==by*Knight)return true;}
        return false;
    }
    bool check(int s) const {for(int i=0;i<64;i++) if(board[i]==s*King)return attacked(i,-s);return true;}
    void apply(Move m) {
        int p=board[m.from], s=p>0?1:-1;
        halfmoves=(std::abs(p)==Pawn||board[m.to])?0:halfmoves+1;
        if(side<0)++fullmove;
        if(std::abs(p)==Pawn&&m.to==ep&&board[m.to]==0) board[m.to+8*s]=0;
        if(std::abs(p)==King&&std::abs(m.to-m.from)==2){int r=m.to>m.from?m.from+3:m.from-4; int t=(m.from+m.to)/2;board[t]=board[r];board[r]=0;}
        if(m.from==60||m.to==60) rights&=~3;
        if(m.from==4||m.to==4) rights&=~12;
        if(m.from==63||m.to==63) rights&=~1;
        if(m.from==56||m.to==56) rights&=~2;
        if(m.from==7||m.to==7) rights&=~4;
        if(m.from==0||m.to==0) rights&=~8;
        ep=(std::abs(p)==Pawn&&std::abs(m.to-m.from)==16)?(m.to+m.from)/2:-1;
        board[m.from]=0;board[m.to]=p;
        if(std::abs(p)==Pawn&&(m.to/8==0||m.to/8==7)) board[m.to]=s*m.promotion;
        last=m;side=-side;
    }
    // Emit only reachable destinations. The caller chooses its own storage.
    template<class Emit> void generate(int from,Emit emit,bool tacticalOnly=false) const {
        if(from<0||from>=64||board[from]*side<=0)return;
        int piece=std::abs(board[from]),x=from%8,y=from/8;
        auto tryMove=[&](int to){
            if(board[to]*side>0||std::abs(board[to])==King)return;
            if(tacticalOnly&&!board[to]&&!(piece==Pawn&&(to==ep||to<8||to>=56)))return;
            Move m{from,to};
            Position next=*this;
            next.apply(m);
            if(!next.check(side))emit(m);
        };
        if(piece==Pawn){
            int row=y-side;
            if(!inside(x,row))return;
            int one=from-8*side;
            if(!board[one]){
                tryMove(one);
                if(y==(side==1?6:1)&&!board[one-8*side])tryMove(one-8*side);
            }
            for(int dx:{-1,1})if(inside(x+dx,row)){
                int to=one+dx;
                if(board[to]*side<0||(to==ep&&!board[to]&&board[to+8*side]==-side*Pawn))tryMove(to);
            }
            return;
        }
        if(piece==Knight){
            constexpr int jumps[][2]={{1,2},{2,1},{-1,2},{-2,1},{1,-2},{2,-1},{-1,-2},{-2,-1}};
            for(auto& d:jumps)if(inside(x+d[0],y+d[1]))tryMove(from+d[0]+8*d[1]);
            return;
        }
        for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){
            if(!dx&&!dy)continue;
            if(piece==Bishop&&(!dx||!dy))continue;
            if(piece==Rook&&dx&&dy)continue;
            for(int a=x+dx,b=y+dy;inside(a,b);a+=dx,b+=dy){
                int to=8*b+a;
                tryMove(to);
                if(board[to]||piece==King)break;
            }
        }
        if(tacticalOnly||piece!=King||from!=(side==1?60:4)||!rights||check(side))return;
        for(int step:{-1,1}){
            int rook=from+(step==1?3:-4);
            int bit=(step==1?1:2)*(side==1?1:4);
            if(!(rights&bit)||board[rook]!=side*Rook||board[from+step]||board[from+2*step])continue;
            if(step==-1&&board[from-3])continue;
            Position transit=*this;
            transit.apply({from,from+step});
            if(!transit.check(side))tryMove(from+2*step);
        }
    }
    std::vector<Move> legal(int from) const {
        std::vector<Move> out;
        generate(from,[&](Move m){out.push_back(m);});
        return out;
    }
    int effectiveEp() const {
        if(ep<0)return -1;
        int row=ep/8+side;
        for(int dx:{-1,1}){
            int x=ep%8+dx;
            if(!inside(x,row))continue;
            int from=row*8+x;
            if(board[from]!=side*Pawn)continue;
            bool legalCapture=false;
            generate(from,[&](Move m){if(m.to==ep)legalCapture=true;});
            if(legalCapture)return ep;
        }
        return -1;
    }
};
inline std::string square(int s){return s<0?"-":std::string(1,char('a'+s%8))+char('8'-s/8);}
inline std::string notation(const Position& p,Move m){
    int v=std::abs(p.board[m.from]);
    const char* names=" PNBRQK";
    std::string s;
    if(v==King&&std::abs(m.to-m.from)==2)s=m.to>m.from?"O-O":"O-O-O";
    else {
    if(v!=Pawn)s+=names[v];
    bool cap=p.board[m.to]!=0||(v==Pawn&&m.to==p.ep);
    if(v!=Pawn&&v!=King){
        bool file=false,rank=false,ambiguous=false;
        for(int i=0;i<64;i++)if(i!=m.from&&p.board[i]==p.board[m.from]){
            for(auto other:p.legal(i))if(other.to==m.to){
                ambiguous=true;if(i%8==m.from%8)file=true;if(i/8==m.from/8)rank=true;break;
            }
        }
        if(ambiguous){if(!file)s+=char('a'+m.from%8);
            else if(!rank)s+=char('8'-m.from/8);
            else{s+=char('a'+m.from%8);s+=char('8'-m.from/8);}}
    }
    if(cap){if(v==Pawn)s+=char('a'+m.from%8);s+='x';}
    s+=square(m.to);if(v==Pawn&&(m.to/8==0||m.to/8==7)){s+='=';s+=names[m.promotion];}
    }
    Position q=p;q.apply(m);
    if(q.check(q.side)){
        bool any=false;for(int i=0;i<64&&!any;i++)if(q.board[i]*q.side>0&&!q.legal(i).empty())any=true;
        s+=any?'+':'#';
    }
    return s;
}
inline int parseSquare(char f,char r){return ( '8'-r)*8+(f-'a');}
inline bool insufficientMaterial(const Position& p){
    int minor=0, bishops=0, bishopColor=-1;bool same=true;
    for(int i=0;i<64;i++){
        int v=std::abs(p.board[i]);
        if(v==Pawn||v==Rook||v==Queen){minor=-100;break;}
        if(v==Knight||v==Bishop)minor++;
        if(v==Bishop){int c=(i/8+i%8)%2;if(bishopColor>=0&&bishopColor!=c)same=false;bishopColor=c;bishops++;}
    }
    return minor>=0&&(minor<=1||(minor==bishops&&same));
}
struct Game {
    std::vector<Position> positions{Position{}};
    std::vector<std::string> moves;
    size_t cursor=0;
    int firstFullMove=1;
    void reset(const Position& p=Position{},int full=0){positions.assign(1,p);moves.clear();cursor=0;firstFullMove=full?full:p.fullmove;positions[0].fullmove=firstFullMove;}
    int moveNumber(size_t ply)const{return firstFullMove+int((ply+(positions[0].side==-1?1:0))/2);}
    bool whiteMove(size_t ply)const{return (ply%2==0)==(positions[0].side==1);}
    const Position& current() const{return positions[cursor];}
    bool play(Move m){
        if(m.from<0||m.from>=64||m.to<0||m.to>=64)return false;
        if(m.promotion<Knight||m.promotion>Queen)return false;
        auto opts=current().legal(m.from);
        if(std::none_of(opts.begin(),opts.end(),[&](Move x){return x.to==m.to;}))return false;
        Position p=current();std::string n=notation(p,m);p.apply(m);
        positions.resize(cursor+1);moves.resize(cursor);moves.push_back(n);positions.push_back(p);cursor++;return true;
    }
    bool undo(size_t count=1){
        if(!cursor)return false;
        cursor-=std::min(cursor,count);
        positions.resize(cursor+1);moves.resize(cursor);
        return true;
    }
    // Count only positions already played. An EP target matters only when
    // capturing there is legal, including discovered checks against our king.
    int occurrences(const Position& p)const{
        int n=0,ep=p.effectiveEp();
        for(size_t i=0;i<=cursor;i++){
            const auto& q=positions[i];
            if(p.side==q.side&&p.rights==q.rights&&p.board==q.board&&ep==q.effectiveEp())++n;
        }
        return n;
    }
    bool claimable()const{return current().halfmoves>=100||occurrences(current())>=3;}
    // An announced move is never committed. Show its SAN before confirming.
    std::string claimLabel()const{
        if(claimable())return "Claim draw";
        const auto& p=current();
        if(p.halfmoves<99&&cursor<7)return {};
        std::string label;
        for(int i=0;i<64&&label.empty();i++){
            p.generate(i,[&](Move m){
                if(!label.empty())return;
                Position next=p;next.apply(m);
                if(next.halfmoves>=100||occurrences(next)>=2)label="Claim draw: "+notation(p,m);
            });
        }
        return label;
    }
    // 0 ongoing, 1 checkmate, 2 stalemate, 3 automatic draw.
    int status() const {
        const auto& p=current();
        bool any=false;
        for(int i=0;i<64&&!any;i++)any=!p.legal(i).empty();
        if(!any)return p.check(p.side)?1:2;
        if(insufficientMaterial(p))return 3;
        return p.halfmoves>=150||occurrences(p)>=5?3:0;
    }
    void sample(int which){
        reset();
        const char* a[]={"e2e4","e7e5","g1f3","b8c6","f1c4","g8f6","d2d3","f8c5","c2c3","d7d6","e1g1","e8g8"};
        const char* b[]={"d2d4","d7d5","c2c4","e7e6","b1c3","g8f6","c1g5","f8e7","e2e3","e8g8"};
        for(int i=0;i<(which?10:12);i++){const char* s=which?b[i]:a[i];play({parseSquare(s[0],s[1]),parseSquare(s[2],s[3]),Queen});}
        cursor=0;
    }
};
}
