// Host-only CSV importer. Never link the candidate pools into the 3DS game.
#include "../source/tactics_format.hpp"
#include <algorithm>
#include <charconv>
#include <iostream>
#include <map>
#include <random>
#include <set>
#include <sstream>
#include <unordered_set>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
using namespace tactics;
using namespace std;
static bool number(const string& s,int& n){
    auto r=from_chars(s.data(),s.data()+s.size(),n);
    return r.ec==errc()&&r.ptr==s.data()+s.size();
}
static vector<string> columns(const string& line){
    vector<string> parts(1);bool quoted=false;
    for(size_t i=0;i<line.size();++i){
        char ch=line[i];
        if(ch=='"'){
            if(quoted&&i+1<line.size()&&line[i+1]=='"'){parts.back()+='"';++i;}
            else quoted=!quoted;
        }else if(ch==','&&!quoted)parts.emplace_back();
        else if(ch!='\r')parts.back()+=ch;
    }
    if(quoted)parts.clear();
    return parts;
}
struct Pool {
    vector<Record> items;
    uint32_t seen=0;
};
int main(int argc,char** argv){
    if(argc!=3)return 1;
    int count=0;if(!number(argv[2],count)||count<1||count>int(maxCount))return 2;
#ifdef _WIN32
    _setmode(_fileno(stdin),_O_BINARY);
#endif
    ios::sync_with_stdio(false);cin.tie(nullptr);
    string row;
    if(!getline(cin,row))return 3;
    auto keys=columns(row);
    map<string,size_t> ix;for(size_t i=0;i<keys.size();i++)ix[keys[i]]=i;
    for(string k:{"PuzzleId","FEN","Moves","Rating","Popularity","NbPlays","RatingDeviation","Themes"})
        if(!ix.count(k)){cerr<<"Missing column "<<k;return 4;}
    Header head{};memcpy(head.magic,"C3TACT01",8);
    // These shared tags can be filtered without a scan of all board records.
    vector<string> filters={"mateIn1","mateIn2","mateIn3","mateIn4","mateIn5","fork","pin","discoveredAttack","sacrifice","endgame","skewer","promotion","backRankMate","deflection","hangingPiece","middlegame","opening","doubleCheck","intermezzo","quietMove","attraction","defensiveMove","trappedPiece","clearance","exposedKing","kingsideAttack","advancedPawn","castling","enPassant","underPromotion","mate"};
    map<string,int> tags;
    auto tag=[&](const string& s){
        auto it=tags.find(s);if(it!=tags.end())return it->second;
        if(head.themes>=128||s.empty()||s.size()>30)return -1;
        int i=int(head.themes++);memcpy(head.names[i],s.data(),s.size());tags[s]=i;return i;
    };
    for(auto& s:filters)tag(s);
    // Keep a deterministic, bounded reservoir per level, motif and popularity.
    Pool pools[4][8][3];
    mt19937 gen(781655);
    int scanned=0,invalid=0,candidates=0;
    while(getline(cin,row)){
        scanned++;
        if(row.size()>4096){invalid++;continue;}
        auto fields=columns(row);if(fields.size()<keys.size()){invalid++;continue;}
        auto val=[&](const char* k)->const string&{return fields[ix.at(k)];};
        int rating,pop,plays,dev;
        if(!validId(val("PuzzleId"))||!number(val("Rating"),rating)||rating<1||rating>5000||
           !number(val("Popularity"),pop)||pop<65||pop>100||!number(val("NbPlays"),plays)||plays<30||
           !number(val("RatingDeviation"),dev)||dev<1||dev>115)continue;
        Record item;
        memcpy(item.id,val("PuzzleId").data(),5);item.popularity=pop;item.rating=rating;
        istringstream words(val("Themes"));bool ok=true;
        for(string word;words>>word;){
            int bit=tag(word);if(bit<0){cerr<<"Unexpected theme "<<word;return 5;}
            item.tags[bit/8]|=1<<(bit%8);
        }
        int level=(rating>=1200)+(rating>=1600)+(rating>=2000);
        int theme=has(item,0)?0:has(item,1)?1:(has(item,2)||has(item,3)||has(item,4))?2:
            has(item,7)?3:has(item,6)?4:has(item,8)?5:has(item,5)?6:7;
        auto& pool=pools[level][theme][(pop>=85)+(pop>=95)];
        unsigned cap=std::max(16,count/24);
        unsigned pick=pool.items.size()<cap?unsigned(pool.items.size()):gen()%(pool.seen+1);
        pool.seen++;
        if(pick>=cap)continue;
        chess::Position p;string why;int half,full;
        if(!chess::parseFen(val("FEN"),p,half,full,why)||half>255||full>65535||
           (p.ep>=0&&p.board[p.ep-8*p.side])){invalid++;continue;}
        pack(item,p,half,full);
        istringstream tokens(val("Moves"));
        for(string u;tokens>>u;){
            chess::Move m;
            if(item.count>=maxLine||!uci(p,u,m)){ok=false;break;}
            item.moves[item.count++]=encode(m);p.apply(m);
        }
        if(!ok||item.count<2||item.count%2||(has(item,0)&&item.count!=2)||
           (has(item,30)&&!mate(p))){invalid++;continue;}
        item.crc=checksum(item);
        if(pick>=pool.items.size())pool.items.push_back(item);else pool.items[pick]=item;
        candidates++;
    }
    if(!cin.eof())return 6;
    for(auto& band:pools)for(auto& theme:band)for(auto& pool:theme)shuffle(pool.items.begin(),pool.items.end(),gen);
    vector<Record> selected;
    unordered_set<string> ids;
    // Prefer well-liked puzzles, with some room for less-played themes.
    const int preference[]={2,2,1,2,1,0,2,1,2,2};
    for(int pass=0;int(selected.size())<count;++pass){
        auto before=selected.size();
        for(auto& band:pools)for(auto& theme:band){
            if(int(selected.size())==count)break;
            for(int tier:{preference[pass%10],2,1,0}){
                auto& v=theme[tier].items;
                while(!v.empty()&&ids.count(string(v.back().id,5)))v.pop_back();
                if(v.empty())continue;
                ids.emplace(v.back().id,5);selected.push_back(v.back());v.pop_back();break;
            }
            if(int(selected.size())==count)break;
        }
        if(before==selected.size()){cerr<<"Not enough eligible puzzles: "<<selected.size();return 7;}
    }
    sort(selected.begin(),selected.end(),[](const Record& a,const Record& b){
        return a.rating!=b.rating?a.rating<b.rating:memcmp(a.id,b.id,5)<0;
    });
    vector<uint32_t> index;int counts[4]{},types[32]{},popSum=0;
    uint32_t h=hashBytes(head.names,sizeof(head.names));
    for(auto& r:selected){
        chess::Game game;
        if(!line(r,game)){cerr<<"Readback failed "<<string(r.id,5);return 8;}
        h=hashBytes(&r,sizeof(r),h);
        uint32_t mask=0;for(int i=0;i<31;i++)if(has(r,i)){mask|=1u<<i;types[i]++;}
        index.push_back(mask);popSum+=r.popularity;counts[(r.rating>=1200)+(r.rating>=1600)+(r.rating>=2000)]++;
    }
    head.count=selected.size();head.version=h;head.checksum=hashBytes(index.data(),index.size()*4);
    FILE* f=fopen(argv[1],"wb");if(!f)return 9;
    bool ok=fwrite(&head,sizeof(head),1,f)==1&&fwrite(index.data(),4,index.size(),f)==index.size()&&
        fwrite(selected.data(),sizeof(Record),selected.size(),f)==selected.size();
    if(fclose(f)||!ok)return 10;
    cout<<"Read "<<scanned<<", rejected "<<invalid<<" invalid/unsupported candidates. Sampled "<<candidates
        <<", verified "<<head.count<<" unique lines. Fingerprint "<<h<<".\n";
    cout<<"Rating "<<selected.front().rating<<" - "<<selected.back().rating<<", average popularity "<<double(popSum)/count<<"\n";
    for(int n:counts)cout<<n<<" ";
    for(int i=0;i<31;i++)cout<<"\n"<<head.names[i]<<" "<<types[i];
    cout<<"\n";
}
