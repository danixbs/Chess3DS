#pragma once
#include "tactics_format.hpp"
#include <vector>
#include <algorithm>
#include <sys/stat.h>

namespace tactics {
using std::string;
// Rating-sorted records: only the 4-byte theme masks stay in RAM.
class Bank {
    FILE* file=nullptr;
    Header info{};
    std::vector<uint32_t> masks;
public:
    Bank()=default;
    Bank(const Bank&)=delete;
    ~Bank(){close();}
    void close(){
        if(file)fclose(file);
        file=nullptr;info={};masks.clear();
    }
    bool open(const string& path){
        close();file=fopen(path.c_str(),"rb");if(!file)return false;
        if(fread(&info,sizeof(info),1,file)!=1||memcmp(info.magic,"C3TACT01",8)||
           !info.count||info.count>maxCount||!info.themes||info.themes>128||
           fseek(file,0,SEEK_END)||ftell(file)!=long(sizeof(Header)+100*info.count)||
           fseek(file,sizeof(Header),SEEK_SET)){close();return false;}
        for(unsigned i=0;i<info.themes;i++)
            if(!memchr(info.names[i],0,sizeof(info.names[i]))){close();return false;}
        masks.resize(info.count);
        if(fread(masks.data(),4,masks.size(),file)!=masks.size()||
           hashBytes(masks.data(),masks.size()*4)!=info.checksum){close();return false;}
        return true;
    }
    int size()const{return int(info.count);}
    uint32_t version()const{return info.version;}
    uint32_t tags(int row)const{return masks[row];}
    bool read(int row,Record& r)const{
        if(row<0||row>=size())return false;
        long at=sizeof(Header)+4*info.count+sizeof(Record)*row;
        return !fseek(file,at,SEEK_SET)&&fread(&r,sizeof(r),1,file)==1&&r.crc==checksum(r);
    }
    int lower(int rating)const{
        int a=0,b=size();
        while(a<b){
            int i=(a+b)/2;Record r;
            if(!read(i,r))return -1;
            if(r.rating<rating)a=i+1;else b=i;
        }
        return a;
    }
    string themes(const Record& r)const{
        string s;
        for(unsigned i=0;i<info.themes;i++)if(has(r,i)){
            if(!s.empty())s+=" ";
            s+=info.names[i];
        }
        return s;
    }
};

inline bool put(const string& path,const void* bytes,size_t len){
    const auto temp=path+".tmp",bak=path+".bak";
    FILE* f=fopen(temp.c_str(),"wb");if(!f)return false;
    bool ok=fwrite(bytes,1,len,f)==len;
    if(fclose(f)||!ok){remove(temp.c_str());return false;}
    struct stat st{};
    bool had=stat(path.c_str(),&st)==0;
    if(had){
        remove(bak.c_str());
        if(rename(path.c_str(),bak.c_str())){remove(temp.c_str());return false;}
    }
    if(!rename(temp.c_str(),path.c_str()))return true;
    if(had)rename(bak.c_str(),path.c_str());
    return false;
}
inline string fetchFile(const string& path,size_t limit){
    FILE* f=fopen(path.c_str(),"rb");if(!f)return {};
    string data;
    if(!fseek(f,0,SEEK_END)){
        long size=ftell(f);
        if(size>0&&size<=long(limit)&&!fseek(f,0,SEEK_SET)){
            data.resize(size);if(fread(data.data(),1,size,f)!=size_t(size))data.clear();
        }
    }
    fclose(f);return data;
}
enum Mode { Adaptive, Range, Theme, Sprint, Review, Official, Local, Remote };
struct DailyStats {
    uint32_t attempts=0,wins=0,streak=0,best=0,lastDay=0;
    string ids,attemptId;
    unsigned currentAttempts=0;
    bool solved(const string& id)const{
        for(size_t i=0;i+5<=ids.size();i+=5)if(!ids.compare(i,5,id))return true;
        return false;
    }
    bool add(const string& id,unsigned day){
        if(!day||!validId(id)||solved(id)||day<=lastDay)return false;
        ids+=id;wins++;streak=lastDay&&day==lastDay+1?streak+1:1;
        lastDay=day;best=std::max(streak,best);return true;
    }
    unsigned current(unsigned day)const{return day>lastDay+1?0:streak;}
};
struct Stats {
    int rating=1200;
    unsigned attempted=0,solved=0,failed=0,high=0,seed=15485863;
    std::vector<uint8_t> states;
    DailyStats official,local;
    // Minimise SD writes: a completed journal entry commits one action.
    // Replaying the same journal updates the same id, even with repeated daily responses.
    uint32_t random(){
        seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;
    }
    void reset(unsigned n){*this=Stats{};states.resize(n);}
    enum Event { Wrong, Correct, Clear, DayTry, DayWin, RecordScore };
    struct Entry {
        uint32_t day=0;
        int32_t row=-1;
        uint16_t value=0;
        uint8_t event=0,local=0;
        char id[5]{};
        uint8_t padding=0;
        uint16_t crc=0;
    };
    static_assert(sizeof(Entry)==20);
    // Daily IDs are independent of the installed bank. Progress rows are not.
    string journal,dayPath;
    bool dirty=false;
    std::vector<Entry> pending;
    int validBytes=0,dayBytes=0;
    std::vector<Entry> dayPending;
    void apply(const Entry& e){
        if(e.event==RecordScore){high=std::max(high,unsigned(e.value));return;}
        if(e.event==DayTry||e.event==DayWin){
            auto& d=e.local?local:official;
            if(e.event==DayTry){
                const string id(e.id,5);
                if(id!=d.attemptId){d.attemptId=id;d.currentAttempts=0;}
                ++d.currentAttempts;++d.attempts;
            }
            else d.add(string(e.id,5),e.day);
            return;
        }
        auto& state=states[e.row];
        if(e.event==Clear){if(state==1){state=2;solved++;failed--;}return;}
        if(state==2)return;
        if(state==1&&e.event==Wrong)return;
        if(!state)attempted++;
        if(e.event==Wrong&&state==0){failed++;state=1;}
        if(e.event==Correct){
            if(state==1)--failed;
            ++solved;state=2;
        }
        int expected=std::clamp(50+(rating-int(e.value))/12,5,95);
        rating=std::clamp(rating+((e.event==Correct?100:0)-expected)*32/100,400,3200);
    }
    void replay(const string& path,int& offset,bool days){
        FILE* file=fopen(path.c_str(),"rb");if(!file)return;
        Entry e;
        while(fread(&e,sizeof(e),1,file)==1){
            if(e.crc!=uint16_t(hashBytes(&e,sizeof(e)-2))||e.event>RecordScore||
               (e.event<=Clear&&(e.row<0||e.row>=int(states.size())))||
               (e.event==DayWin&&!validId(string(e.id,5)))||
               (e.event==DayTry||e.event==DayWin)!=days)break;
            apply(e);offset+=sizeof(e);
        }
        fclose(file);
    }
    void restore(const string& base,const Bank& bank){
        reset(bank.size());
        journal=base+"progress-"+std::to_string(bank.version())+".bin";
        dayPath=base+"daily-progress.bin";
        replay(journal,validBytes,false);
        replay(dayPath,dayBytes,true);
    }
    static bool commit(const string& path,int& offset,std::vector<Entry>& entries){
        if(entries.empty())return true;
        FILE* f=fopen(path.c_str(),offset?"r+b":"wb");
        if(!f)return false;
        bool good=!fseek(f,offset,SEEK_SET)&&fwrite(entries.data(),sizeof(Entry),entries.size(),f)==entries.size();
        if(fclose(f)||!good)return false;
        offset+=entries.size()*sizeof(Entry);entries.clear();return true;
    }
    void flush(){
        bool rows=commit(journal,validBytes,pending);
        dirty=!commit(dayPath,dayBytes,dayPending)||!rows;
    }
    void push(Event what,int row=-1,int value=0,unsigned day=0,bool offline=false,const string& id=""){
        Entry e{};e.day=day;e.row=row;e.value=value;e.event=what;e.local=offline;
        if(id.size()==5)memcpy(e.id,id.data(),5);
        e.crc=uint16_t(hashBytes(&e,sizeof(e)-2));
        apply(e);
        auto& queue=(e.event==DayTry||e.event==DayWin)?dayPending:pending;
        queue.push_back(e);flush();
    }
};
}
