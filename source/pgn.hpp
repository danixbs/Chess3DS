#pragma once
#include "fen.hpp"
#include <cctype>
#include <cstdio>
namespace premium {
struct PgnGame {
    std::string event="Chess3DS",site="Local",date="????.??.??",round="-";
    std::string white="White",black="Black",fen=chess::initialFen,timeControl;
    int outcome=0;
    std::vector<chess::Move> moves;
};
inline std::string resultText(int n){return n==1?"1-0":n==2?"0-1":n==3?"1/2-1/2":"*";}
inline int resultCode(const std::string& s){
    return s=="1-0"?1:s=="0-1"?2:s=="1/2-1/2"?3:s=="*"?0:-1;
}
inline std::string pgnEscape(const std::string& s){
    std::string r;for(char c:s){if(c=='"'||c=='\\')r+='\\';if(c!='\r'&&c!='\n')r+=c;}return r;
}
inline std::string sanBase(std::string s){
    while(!s.empty()&&(s.back()=='!'||s.back()=='?'||s.back()=='+'||s.back()=='#'))s.pop_back();
    s.erase(std::remove(s.begin(),s.end(),'='),s.end());
    if(s.size()&&s[0]=='0')for(char& c:s)if(c=='0')c='O';
    return s;
}
inline bool parseSan(const chess::Position& p,std::string token,chess::Move& found){
    while(!token.empty()&&(token.back()=='!'||token.back()=='?'))token.pop_back();
    std::string base=sanBase(token);if(base.empty())return false;
    bool castle=base=="O-O"||base=="O-O-O";
    char promotion=base.back();
    int dest=-1;
    if(!castle){
        if(base.size()>=2&&std::string("QRBN").find(base.back())!=std::string::npos)base.pop_back();
        if(base.size()<2)return false;
        char f=base[base.size()-2],r=base.back();
        if(f<'a'||f>'h'||r<'1'||r>'8')return false;
        dest=chess::parseSquare(f,r);
    }
    int matches=0;
    for(int i=0;i<64;i++){
        if(p.board[i]*p.side<=0)continue;
        if(castle&&std::abs(p.board[i])!=chess::King)continue;
        if(!castle){
            char lead=token[0];int type=lead=='K'?chess::King:lead=='Q'?chess::Queen:
                lead=='R'?chess::Rook:lead=='B'?chess::Bishop:lead=='N'?chess::Knight:chess::Pawn;
            if(std::abs(p.board[i])!=type)continue;
        }
        for(auto m:p.legal(i)){
            if(castle){if(m.to!=i+(base=="O-O"?2:-2))continue;}
            else if(m.to!=dest)continue;
            int piece=std::abs(p.board[i]);
            if(piece==chess::Pawn&&(m.to/8==0||m.to/8==7)){
                char promo=promotion;
                m.promotion=promo=='Q'?chess::Queen:promo=='R'?chess::Rook:promo=='B'?chess::Bishop:promo=='N'?chess::Knight:0;
                if(!m.promotion)continue;
            }
            std::string canonical=chess::notation(p,m);
            if(sanBase(canonical)!=sanBase(token))continue;
            if(token.find('#')!=std::string::npos&&(canonical.empty()||canonical.back()!='#'))continue;
            if(token.find('+')!=std::string::npos&&(canonical.empty()||(canonical.back()!='+'&&canonical.back()!='#')))continue;
            found=m;matches++;
        }
    }
    return matches==1;
}
// One game at a time. Variations, comments and NAGs are skipped.
inline bool parsePgn(const std::string& text,PgnGame& out,std::string& error){
    PgnGame g;size_t i=0,n=text.size();int headerResult=-1;
    if(n>=3&&(unsigned char)text[0]==0xef&&(unsigned char)text[1]==0xbb&&(unsigned char)text[2]==0xbf)i=3;
    auto space=[&](){while(i<n&&std::isspace((unsigned char)text[i]))i++;};
    space();
    while(i<n&&text[i]=='['){
        i++;space();size_t start=i;
        while(i<n&&(std::isalnum((unsigned char)text[i])||text[i]=='_'))i++;
        std::string key=text.substr(start,i-start);space();
        if(key.empty()||i>=n||text[i++]!='"'){error="Invalid PGN header";return false;}
        std::string val;bool closed=false;
        while(i<n){char c=text[i++];if(c=='"'){closed=true;break;}
            if(c=='\\'){if(i>=n){error="Invalid header escape";return false;}c=text[i++];}
            if(c=='\n'||c=='\r'||val.size()>=255){error="Invalid header value";return false;}val+=c;
        }
        space();if(!closed||i>=n||text[i++]!=']'){error="Unclosed PGN header";return false;}
        if(key=="Event")g.event=val;else if(key=="Site")g.site=val;else if(key=="Date")g.date=val;
        else if(key=="Round")g.round=val;else if(key=="White")g.white=val;else if(key=="Black")g.black=val;
        else if(key=="FEN")g.fen=val;else if(key=="TimeControl")g.timeControl=val;
        else if(key=="Result"){headerResult=resultCode(val);if(headerResult<0){error="Invalid result header";return false;}}
        space();
    }
    chess::Position pos;int half=0,full=1;
    if(!chess::parseFen(g.fen,pos,half,full,error))return false;
    int result=-1,variation=0,brace=0;bool lineComment=false;
    while(i<n){
        char c=text[i];
        if(lineComment){i++;if(c=='\n')lineComment=false;continue;}
        if(brace){i++;if(c=='{')brace++;else if(c=='}')brace--;continue;}
        if(c=='{'){brace=1;i++;continue;}
        if(c==';'||c=='%'){lineComment=true;i++;continue;}
        if(c=='('){variation++;i++;continue;}
        if(c==')'){if(!variation){error="Unexpected variation end";return false;}variation--;i++;continue;}
        if(variation){i++;continue;}
        if(c=='}'||c=='['||c==']'){error="Unexpected PGN token";return false;}
        if(std::isspace((unsigned char)c)){i++;continue;}
        if(c=='$'){i++;size_t start=i;while(i<n&&std::isdigit((unsigned char)text[i]))i++;
            if(i==start){error="Invalid annotation";return false;}continue;}
        size_t start=i;
        while(i<n&&!std::isspace((unsigned char)text[i])&&std::string("{}();$[]%").find(text[i])==std::string::npos)i++;
        if(i==start){error="Invalid PGN token";return false;}
        std::string token=text.substr(start,i-start);
        size_t d=0;while(d<token.size()&&std::isdigit((unsigned char)token[d]))d++;
        if(d<token.size()&&token[d]=='.'){while(d<token.size()&&token[d]=='.')d++;token.erase(0,d);if(token.empty())continue;}
        if(token=="..."||token=="e.p."||token=="ep")continue;
        int rc=resultCode(token);
        if(rc>=0){if(result!=-1){error="Multiple results";return false;}result=rc;continue;}
        if(result!=-1){error="Moves after result";return false;}
        chess::Move m;if(!parseSan(pos,token,m)){error="Invalid move: "+token.substr(0,40);return false;}
        if(g.moves.size()>=16384){error="Game too long";return false;}
        g.moves.push_back(m);pos.apply(m);
    }
    if(brace||variation){error="Unclosed comment or variation";return false;}
    if(g.moves.empty()&&result<0){error="No moves or result";return false;}
    if(result>=0&&headerResult>=0&&result!=headerResult){error="Conflicting results";return false;}
    g.outcome=result>=0?result:headerResult>=0?headerResult:0;out=std::move(g);return true;
}
inline bool writePgn(FILE* f,const PgnGame& g,std::string& error){
    if(!f)return false;
    chess::Position p;int half=0,full=1;
    if(!chess::parseFen(g.fen,p,half,full,error))return false;
    const char* keys[]={"Event","Site","Date","Round","White","Black","Result"};
    std::string vals[]={g.event,g.site,g.date,g.round,g.white,g.black,resultText(g.outcome)};
    for(int i=0;i<7;i++)if(fprintf(f,"[%s \"%s\"]\n",keys[i],pgnEscape(vals[i]).c_str())<0)return false;
    if(g.fen!=chess::initialFen&&fprintf(f,"[SetUp \"1\"]\n[FEN \"%s\"]\n",pgnEscape(g.fen).c_str())<0)return false;
    if(!g.timeControl.empty()&&fprintf(f,"[TimeControl \"%s\"]\n",pgnEscape(g.timeControl).c_str())<0)return false;
    fputc('\n',f);
    for(size_t i=0;i<g.moves.size();i++){
        auto m=g.moves[i];
        if(m.from<0||m.from>=64||m.to<0||m.to>=64){error="Invalid stored move";return false;}
        auto legal=p.legal(m.from);
        if(std::none_of(legal.begin(),legal.end(),[&](chess::Move x){return x.to==m.to;})||m.promotion<chess::Knight||m.promotion>chess::Queen){error="Invalid stored move";return false;}
        if(p.side==1)fprintf(f,"%d. ",full);else if(i==0)fprintf(f,"%d... ",full);
        std::string san=chess::notation(p,m);fprintf(f,"%s ",san.c_str());
        if(p.side==-1)full++;
        p.apply(m);
    }
    fprintf(f,"%s\n\n",resultText(g.outcome).c_str());return !ferror(f);
}
// Read one game without loading a whole PGN file. A new tag section starts the next game.
inline int readPgnChunk(FILE* f,std::string& chunk,std::string& error){
    chunk.clear();if(!f)return -1;
    bool moves=false;int brace=0,variation=0;
    while(true){
        long offset=ftell(f);std::string line;int c;
        while((c=fgetc(f))!=EOF){line+=char(c);if(line.size()>1048576){error="PGN line too long";return -1;}if(c=='\n')break;}
        if(line.empty()&&c==EOF){if(ferror(f)){error="Cannot read PGN";return -1;}break;}
        if(offset==0&&line.size()>=3&&(unsigned char)line[0]==0xef&&
           (unsigned char)line[1]==0xbb&&(unsigned char)line[2]==0xbf)line.erase(0,3);
        size_t first=line.find_first_not_of(" \t\r\n");
        bool tag=!brace&&!variation&&first!=std::string::npos&&line[first]=='[';
        if(tag&&moves){if(fseek(f,offset,SEEK_SET)!=0){error="Cannot seek PGN";return -1;}break;}
        if(chunk.size()+line.size()>1048576){error="PGN game exceeds 1 MB";return -1;}
        chunk+=line;
        if(!tag){
            bool comment=false;
            for(char ch:line){
                if(comment){if(ch=='\n')comment=false;continue;}
                if(brace){if(ch=='{')brace++;else if(ch=='}')brace--;continue;}
                if(ch=='{'){brace++;continue;}if(ch==';'||ch=='%'){comment=true;continue;}
                if(ch=='('){variation++;continue;}if(ch==')'){if(variation)variation--;continue;}
                if(!variation&&!std::isspace((unsigned char)ch))moves=true;
            }
        }
        if(c==EOF)break;
    }
    return chunk.find_first_not_of(" \t\r\n")==std::string::npos?0:1;
}
}
