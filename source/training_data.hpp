#pragma once
#include "pgn.hpp"
#include "bot.hpp"
#include <sys/stat.h>

namespace training {
enum Difficulty { Beginner, Intermediate, Advanced };
inline constexpr const char* difficulties[]={"Beginner","Intermediate","Advanced"};
enum Goal { Mate, Fork, Pin, Skewer, Capture };

struct Puzzle {
    const char* name;
    const char* fen;
    const char* line;
    const char* hint;
    Difficulty difficulty;
    Goal goal;
};

inline constexpr Puzzle puzzles[]={
    {"Back rank mate","6k1/5ppp/8/8/8/8/8/R5K1 w - - 0 1",
        "Ra8#","The pawns block the king's escape.",Beginner,Mate},
    {"Black on the attack","r5k1/8/8/8/8/8/5PPP/6K1 b - - 0 1",
        "Ra1#","Find a check on the first rank.",Beginner,Mate},
    {"Knight fork","2q1k3/8/8/8/2N5/8/8/K7 w - - 0 1",
        "Nd6+ Kf8 Nxc8","Find a check that also attacks the queen.",Intermediate,Fork},
    {"Pinned defender","2r1k3/4n3/8/8/6B1/8/8/4R2K w - - 0 1",
        "Bxc8","The knight cannot leave the e-file.",Intermediate,Pin},
    {"Win a queen","6k1/8/8/1q6/8/3B4/8/6K1 w - - 0 1",
        "Bxb5","Follow the bishop's long diagonal.",Beginner,Capture},
    {"Back rank deflection","3qr1k1/5ppp/8/4Q3/8/8/8/4R1K1 w - - 0 1",
        "Qxe8+ Qxe8 Rxe8#","Give up the queen to clear the e-file.",Advanced,Mate},
    {"Royal skewer","q7/k7/8/8/8/8/7K/1R6 w - - 0 1",
        "Ra1+ Kb7 Rxa8","Check along the file shared by king and queen.",Advanced,Skewer},
};
struct Opening {const char* name; const char* line; const char* explanation;};
inline constexpr Opening openings[]={
    {"Italian Game","e4 e5 Nf3 Nc6 Bc4 Bc5",
        "Develop the bishop toward f7.               Black develops the bishop in reply."},
    {"Ruy Lopez","e4 e5 Nf3 Nc6 Bb5 a6",
        "The bishop presses the c6 knight.           Black asks it to decide where to go."},
    {"Sicilian Defense","e4 c5 Nf3 d6 d4 cxd4 Nxd4 Nf6",
        "Black challenges the center from c5         and trades the c-pawn for White's d-pawn."},
    {"French Defense","e4 e6 d4 d5 Nc3 Nf6",
        "Black prepares d5 with e6.                  Both sides develop toward the center."},
    {"Queen's Gambit","d4 d5 c4 e6 Nc3 Nf6",
        "White attacks d5 with the c-pawn.           Black supports d5 with e6."},
    {"Caro-Kann Defense","e4 c6 d4 d5 Nc3 dxe4 Nxe4 Bf5",
        "Black prepares d5 with c6, then develops    the light-square bishop outside the chain."},
    {"London System","d4 d5 Nf3 Nf6 Bf4 e6 e3 c5",
        "White develops the bishop before e3.       Black strikes at the center with c5."},
    {"King's Indian Defense","d4 Nf6 c4 g6 Nc3 Bg7 e4 d6",
        "Black fianchettoes the bishop.    White claims space in the center."},
    {"Scandinavian Defense","e4 d5 exd5 Qxd5 Nc3 Qa5",
        "Nc3 develops with tempo.    The queen moves out of the attack."},
    {"English Opening","c4 e5 Nc3 Nf6 g3 d5",
        "White controls d5 from the flank.    Black seeks a central break."},
    {"Sicilian / Dragon","e4 c5 Nf3 d6 d4 cxd4 Nxd4 Nf6 Nc3 g6",
        "The c-pawn leaves a half-open file.    Black prepares a bishop on g7."},
    {"Italian / Two Knights","e4 e5 Nf3 Nc6 Bc4 Nf6",
        "The second knight pressures e4.    Keep an eye on f7."},
    {"French / Advance","e4 e6 d4 d5 e5 c5",
        "White gains space with e5.    Black hits the base of the pawn chain."},
    {"Queen's Gambit Accepted","d4 d5 c4 dxc4 Nf3 Nf6 e3 e6",
        "Black accepts the c-pawn.    White prepares to regain it with Bxc4."}
};
inline constexpr size_t puzzleCount=sizeof(puzzles)/sizeof(*puzzles);
inline constexpr size_t openingCount=sizeof(openings)/sizeof(*openings);

inline bool sameMove(chess::Move a,chess::Move b){
    return a.from==b.from&&a.to==b.to&&a.promotion==b.promotion;
}
inline bool promotes(const chess::Position& p,chess::Move m){
    return std::abs(p.board[m.from])==chess::Pawn&&(m.to<8||m.to>=56);
}
inline std::vector<chess::Move> legalMoves(const chess::Position& p){
    auto list=engine::moves(p);
    size_t count=list.size();
    for(size_t i=0;i<count;i++){
        auto move=list[i];
        if(!promotes(p,move))continue;
        for(int piece=chess::Knight;piece<chess::Queen;piece++){
            move.promotion=piece;
            list.push_back(move);
        }
    }
    return list;
}
inline bool loadLine(const char* fen,const char* san,chess::Game& game){
    chess::Position initial;int half=0,full=0;std::string error;
    if(!chess::parseFen(fen,initial,half,full,error))return false;
    game.reset(initial,full);
    std::istringstream input(san);
    for(std::string token;input>>token;){
        chess::Move move;
        if(!premium::parseSan(game.current(),token,move)||!game.play(move))return false;
    }
    game.cursor=0;
    return !game.moves.empty();
}
inline bool checkmate(const chess::Position& p){
    return p.check(p.side)&&engine::moves(p).empty();
}
inline bool matesNow(const chess::Position& p){
    for(auto move:legalMoves(p)){
        auto after=p;after.apply(move);
        if(checkmate(after))return true;
    }
    return false;
}

enum State { Unseen, Attempted, Solved };
struct Progress {
    std::array<int,puzzleCount> puzzle{};
    std::array<int,openingCount> opening{};
    bool save(const std::string& path)const{
        auto tmp=path+".tmp",bak=path+".bak";
        FILE* file=fopen(tmp.c_str(),"wb");
        if(!file)return false;
        fprintf(file,"CHESS3DS-TRAINING1\n");
        for(int state:puzzle)fprintf(file,"%d ",state);
        fprintf(file,"\n");
        for(int state:opening)fprintf(file,"%d ",state);
        bool ok=!ferror(file);
        if(fclose(file)||!ok){remove(tmp.c_str());return false;}
        struct stat st{};
        bool had=stat(path.c_str(),&st)==0;
        if(had){
            remove(bak.c_str());
            if(rename(path.c_str(),bak.c_str())){remove(tmp.c_str());return false;}
        }
        if(rename(tmp.c_str(),path.c_str())){
            if(had)rename(bak.c_str(),path.c_str());
            remove(tmp.c_str());
            return false;
        }
        return true;
    }
    bool read(const std::string& path){
        FILE* file=fopen(path.c_str(),"rb");
        if(!file)return false;
        Progress next;
        char header[24]{};
        bool ok=fscanf(file,"%23s",header)==1&&std::string(header)=="CHESS3DS-TRAINING1";
        for(auto& state:next.puzzle)ok=ok&&fscanf(file,"%d",&state)==1&&state>=Unseen&&state<=Solved;
        for(size_t i=0;ok&&i<openingCount;i++){
            int state=0;int n=fscanf(file,"%d",&state);
            // The first seven slots keep the order and format used before 0.12.
            if(i==7&&n==EOF&&feof(file))break;
            ok=n==1&&(state==0||state==1);next.opening[i]=state;
        }
        fclose(file);
        if(ok)*this=next;
        return ok;
    }
    bool load(const std::string& path){return read(path)||read(path+".bak");}
};
}
