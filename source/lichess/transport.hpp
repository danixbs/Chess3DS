#include "../edition.hpp"
#include "../english.hpp"
#pragma once
#include "../online.hpp"
#include <array>
namespace lichess {
using std::string;
using Ms=uint64_t;
inline Ms nowMs(){auto t=svcGetSystemTick();return t/SYSCLOCK_ARM11*1000+(t%SYSCLOCK_ARM11)*1000/SYSCLOCK_ARM11;}
inline void clearBytes(void* ptr,size_t n){auto p=static_cast<volatile unsigned char*>(ptr);while(n--)*p++=0;}
inline void wipe(string& s){if(!s.empty())clearBytes(&s[0],s.size());s.clear();}
struct Lines {
    string tail;
    template<class Emit> bool feed(const char* p,size_t n,Emit emit){
        while(n){
            auto e=static_cast<const char*>(memchr(p,'\n',n));
            size_t k=e?size_t(e-p):n;
            if(k>24576-tail.size())return false;
            tail.append(p,k);p+=k;n-=k;
            if(e){
                ++p;--n;
                if(!tail.empty()&&tail.back()=='\r')tail.pop_back();
                if(!tail.empty()&&!emit(std::move(tail)))return false;
                tail.clear();
            }
        }
        return true;
    }
};
enum class Job {None,Account,Exchange,Profile,History,Playing,Events,Game,Seek,Invite,Accept,Decline,Move,Draw,Resign,Abort,AI,Cancel,Takeback,ClaimWin,ClaimDraw,Service,Solve,Watch,Ratings,Summary,Status,Schedule,Standings,EventGames,Leaders,SwissResults,Spectate};
// Public tournament exports contain ongoing games first. Filter on the
// worker so the UI never buffers the whole event or parses every game.
inline bool replayCandidate(json_t* p){
    string status=online::str(p,"status"),variant=online::str(p,"variant");
    if(status.empty()||status=="started"||status=="created"||status=="noStart"||status=="aborted")return false;
    auto pgn=online::get(p,"pgn");
    if(!json_is_string(pgn)||!json_string_length(pgn))return false;
    return variant=="standard"||(variant=="fromPosition"&&strstr(json_string_value(pgn),"[FEN \""));
}
struct Pipe {
    // One writer and one reader. A full inbox forces a fresh snapshot, never a partial game.
    std::array<string,12> inbox;
    std::array<Ms,12> arrived{};
    Ms received=0;
    std::atomic<unsigned> head{0},tail{0};
    std::atomic<bool> stop{false},opened{false};
    online::Client* client=nullptr;
    // Each lane owns its worker and TLS connection cache. A blocking NDJSON
    // stream must never occupy the socket used to send a move.
    Thread thread=nullptr;
    LightEvent wake{};
    std::atomic<bool> done{false},closing{false};
    bool running=false;
    CURL* handle=nullptr;
    struct Timing {
        long connections=0;
        Ms handshake=0,total=0;
        bool measured=false;
        void readFrom(CURL* c){
            curl_off_t tcp=0,tls=0,elapsed=0;
            curl_easy_getinfo(c,CURLINFO_NUM_CONNECTS,&connections);
            curl_easy_getinfo(c,CURLINFO_CONNECT_TIME_T,&tcp);
            curl_easy_getinfo(c,CURLINFO_APPCONNECT_TIME_T,&tls);
            curl_easy_getinfo(c,CURLINFO_TOTAL_TIME_T,&elapsed);
            handshake=tls>tcp?(tls-tcp)/1000:0;
            total=elapsed/1000;
            measured=true;
        }
    } timing;
#ifdef CHESS_BOARD_FIXTURES
    bool simulate=false,fixtureBusy=false;
#endif
    Job job=Job::None;
    string path,form,auth,body,error;
    Lines lines;
    int64_t serverUtc=0;
    unsigned records=0,scanned=0;
    bool exportLimit()const{return records>=12||scanned>=96;}
    long code=0;
    bool stream=false,scopesSeen=false,boardScope=false,puzzleRead=false,puzzleWrite=false;
    Ms beat=0;
    static constexpr Ms heartbeatWindow=23000;
    static constexpr Ms openingWindow=35000;
    Pipe()=default;
    Pipe(const Pipe&)=delete;
    ~Pipe(){shutdown();scrub();}
    void shutdown(){
        if(!thread)return;
        cancel();closing=true;LightEvent_Signal(&wake);
        threadJoin(thread,UINT64_MAX);threadFree(thread);
        thread=nullptr;running=false;
    }
    void worker(){
        for(;;){
            LightEvent_Wait(&wake);
            if(closing)break;
            if(!stop)run();
            done.store(true,std::memory_order_release);
        }
        if(handle){curl_easy_cleanup(handle);handle=nullptr;}
    }
    void scrub(){wipe(auth);wipe(form);wipe(body);}
    bool busy()const{
#ifdef CHESS_BOARD_FIXTURES
        if(simulate)return fixtureBusy;
#endif
        return running;
    }
    bool push(string&& s){
        auto h=head.load(),next=(h+1)%unsigned(inbox.size());
        if(next==tail.load())return false;
        arrived[h]=nowMs();inbox[h]=std::move(s);head=next;return true;
    }
    bool pop(string& s){
        auto t=tail.load();if(t==head.load())return false;
        received=arrived[t];s=std::move(inbox[t]);tail=(t+1)%inbox.size();return true;
    }
    static size_t headers(char* bytes,size_t sz,size_t count,void* arg){
        auto& self=*static_cast<Pipe*>(arg);
        size_t n=sz*count;string line(bytes,n);
        if(line.rfind("HTTP/",0)==0){
            auto i=line.find(' ');if(i!=string::npos)self.code=atoi(line.c_str()+i+1);
        }else if(n>6&&!strncasecmp(bytes,"Date:",5)){
            auto t=curl_getdate(line.c_str()+5,nullptr);if(t>0)self.serverUtc=int64_t(t)*1000;
        }else if(n>=15&&!strncasecmp(bytes,"X-OAuth-Scopes:",15)){
            self.scopesSeen=true;
            size_t i=15;
            while((i=line.find_first_not_of(" ,\t\r\n",i))!=string::npos){
                size_t j=line.find_first_of(" ,\t\r\n",i);
                auto scope=line.substr(i,j-i);
                if(scope=="board:play")self.boardScope=true;
                if(scope=="puzzle:read")self.puzzleRead=true;
                if(scope=="puzzle:write")self.puzzleWrite=true;
                i=j;
            }
        }else if(line=="\r\n"&&self.code==200){
            self.beat=nowMs();
            self.opened=true;
        }
        return n;
    }
    static size_t write(char* data,size_t sz,size_t count,void* arg){
        auto& self=*static_cast<Pipe*>(arg);
        size_t n=sz*count;
        if(self.stop)return 0;
        self.beat=nowMs();
        if(self.code!=200)return n;
        if(self.job==Job::Seek)return n;
        if(self.job==Job::EventGames){
            // The public export is unbounded. Only retain complete records.
            if(!self.lines.feed(data,n,[&](string&& s){
                if(self.exportLimit())return false;
                ++self.scanned;
                auto row=online::parse(s);
                if(!row){self.error="Invalid game export";return false;}
                if(!replayCandidate(row.get()))return true;
                self.body+=s; self.body+='\n'; ++self.records;return true;
            }))return 0;
            return self.exportLimit()?0:n;
        }
        if(self.stream){
            if(!self.lines.feed(data,n,[&](string&& s){
                if(self.job==Job::Spectate){
                    // The initial burst can include the entire history.
                    while(!self.stop){
                        if(self.push(std::move(s)))return true;
                        svcSleepThread(5000000);
                    }
                    return false;
                }
                return self.push(std::move(s));
            })){
                self.error=en::msg_stream_too_large;return 0;
            }
        }else{
            size_t limit=self.job==Job::Schedule?512*1024:self.job==Job::Ratings||self.job==Job::History||self.job==Job::Service?256*1024:64*1024;
            if(n>limit-self.body.size()){self.error=en::msg_response_too_large;return 0;}
            self.body.append(data,n);
        }
        return n;
    }
    bool expired(Ms now) const{
        // Board games normally receive keep-alives about every seven seconds.
        // Leave the previous tolerance for other streams and connection setup.
        const Ms silence=job==Job::Game&&opened?heartbeatWindow:openingWindow;
        return stream&&now>beat&&now-beat>silence;
    }
    static int progress(void* arg,curl_off_t,curl_off_t,curl_off_t,curl_off_t){
        auto& p=*static_cast<Pipe*>(arg);
        if(p.stop)return 1;
        if(p.expired(nowMs())){p.error=en::msg_connection_lost;return 1;}
        return 0;
    }
    void run(){
        if(!client||!client->prepareNetwork()){error=en::msg_wi_fi_unavailable;return;}
        if(!handle)handle=curl_easy_init();
        CURL* c=handle;
        if(!c){error=en::msg_https_unavailable;return;}
        curl_slist* hs=nullptr;
        auto add=[&](const char* h){auto list=curl_slist_append(hs,h);if(list)hs=list;return list!=nullptr;};
        const bool explorer=job==Job::Service&&path.rfind("/explore/",0)==0;
        const bool table=job==Job::Service&&path.rfind("/table/",0)==0;
        if(table&&!auth.empty()){error="Unexpected credentials";return;}
        string url=table?"https://tablebase.lichess.ovh/"+path.substr(7):explorer?"https://explorer.lichess.org/"+path.substr(9):"https://lichess.org"+path;
        curl_blob ca{const_cast<char*>(chessRoots),sizeof(chessRoots),CURL_BLOB_NOCOPY};
        beat=nowMs();
        // Keep the command connection through normal thinking pauses. The TLS
        // and DNS caches also survive a dropped socket. No synthetic pings.
        const bool move=job==Job::Move;
        bool post=job==Job::Exchange||(job>=Job::Seek&&job<=Job::ClaimDraw)||job==Job::Solve;
        if(job==Job::Solve&&!add("Content-Type: application/json")){error="Header";return;}
        if(job==Job::Solve)curl_easy_setopt(c,CURLOPT_FRESH_CONNECT,1L);
#ifdef CHESS_BOARD_FIXTURES
        // Public profile lookup by ID accepts POST and has no gameplay effects.
        if(job==Job::Profile&&path=="/api/users"&&!form.empty()){
            post=true;
            if(!add("Content-Type: text/plain")){error="Header";return;}
        }
#endif
        if(!add(job==Job::Leaders?"Accept: application/vnd.lichess.v3+json":(job==Job::Service&&path.rfind("/api/study/",0)==0)?"Accept: application/x-chess-pgn":stream||job==Job::History||job==Job::EventGames||job==Job::SwissResults||(job==Job::Service&&path.find("/api/puzzle/activity")==0)?"Accept: application/x-ndjson":"Accept: application/json")||
           (!auth.empty()&&!add(auth.c_str()))||
           curl_easy_setopt(c,CURLOPT_URL,url.c_str())||
           curl_easy_setopt(c,CURLOPT_CAINFO_BLOB,&ca)||
           curl_easy_setopt(c,CURLOPT_SSL_VERIFYPEER,1L)||
           curl_easy_setopt(c,CURLOPT_SSL_VERIFYHOST,2L)||
           curl_easy_setopt(c,CURLOPT_PROTOCOLS_STR,"https")||
           curl_easy_setopt(c,CURLOPT_FOLLOWLOCATION,0L)||
           curl_easy_setopt(c,CURLOPT_USERAGENT,C3_AGENT " (Nintendo 3DS human Board client)")||
           curl_easy_setopt(c,CURLOPT_HTTPHEADER,hs)||
           curl_easy_setopt(c,CURLOPT_TCP_NODELAY,1L)||
           curl_easy_setopt(c,CURLOPT_DNS_CACHE_TIMEOUT,300L)||
           curl_easy_setopt(c,CURLOPT_CONNECTTIMEOUT,12L)||
           curl_easy_setopt(c,CURLOPT_TIMEOUT,stream?0L:move?15L:22L)||
           curl_easy_setopt(c,CURLOPT_NOSIGNAL,1L)||
           curl_easy_setopt(c,CURLOPT_HEADERFUNCTION,headers)||
           curl_easy_setopt(c,CURLOPT_HEADERDATA,this)||
           curl_easy_setopt(c,CURLOPT_WRITEFUNCTION,write)||
           curl_easy_setopt(c,CURLOPT_WRITEDATA,this)||
           curl_easy_setopt(c,CURLOPT_XFERINFOFUNCTION,progress)||
           curl_easy_setopt(c,CURLOPT_XFERINFODATA,this)||
           curl_easy_setopt(c,CURLOPT_NOPROGRESS,0L)||
           (post&&curl_easy_setopt(c,CURLOPT_POSTFIELDS,form.c_str())))error=en::msg_https_setup_failed;
        else if(!stop){
            auto rc=curl_easy_perform(c);
            timing.readFrom(c);
            curl_easy_getinfo(c,CURLINFO_RESPONSE_CODE,&code);
            if(job==Job::EventGames&&exportLimit()&&rc==CURLE_WRITE_ERROR&&code==200)rc=CURLE_OK;
            if(code==429){
                curl_off_t after=0;curl_easy_getinfo(c,CURLINFO_RETRY_AFTER,&after);
                online::pauseLichess(after);error="Rate limit. Please wait";
            }
            else if(code==401)error=en::msg_invalid_login;
            else if(code==403&&(job==Job::Invite||job==Job::Accept))error="Challenge not allowed";
            else if(code==403)error=(job==Job::Service||job==Job::Solve)?"Permission denied":en::msg_access_denied_check_board_play;
            else if(code==404)error=en::msg_not_found;
            else if(code==400)error=en::msg_request_rejected;
            else if(rc==CURLE_OPERATION_TIMEDOUT)error="Request timed out";
            else if(code>=500)error="Server unavailable";
            else if(code&&code!=200)error="Lichess HTTP "+std::to_string(code);
            else if(rc==CURLE_PEER_FAILED_VERIFICATION)error=en::msg_tls_check_date;
            else if(!stop&&error.empty()&&(rc!=CURLE_OK||code!=200))error=en::msg_check_wi_fi_and_connection;
        }
        // Drop request pointers before freeing their storage. reset preserves
        // live connections but clears the bearer header and POST configuration.
        curl_easy_reset(c);curl_slist_free_all(hs);wipe(auth);wipe(form);
    }
    void cancel(){stop=true;}
    bool join(){
#ifdef CHESS_BOARD_FIXTURES
        if(simulate&&fixtureBusy&&(stop||code)){fixtureBusy=false;return true;}
#endif
        if(!running||!done.load(std::memory_order_acquire))return false;
        // The last line can arrive between pop() and the completion signal.
        if(!stop&&head.load()!=tail.load())return false;
        running=false;return true;
    }
    bool start(Job type,const string& endpoint,const string& token={},const string& payload={}){
        if(busy())return false;
        scrub();serverUtc=0;records=scanned=0;timing={};job=type;path=endpoint;form=payload;stream=type==Job::Game||type==Job::Seek||type==Job::Events||type==Job::Watch||type==Job::Spectate;
        head=0;tail=0;lines.tail.clear();opened=false;stop=false;code=0;scopesSeen=boardScope=puzzleRead=puzzleWrite=false;error.clear();
        if(online::lichessPaused()){error=en::msg_rate_limited_please_wait;scrub();return false;}
#ifdef CHESS_BOARD_FIXTURES
        if(simulate){fixtureBusy=true;return true;}
#endif
        if(type==Job::Service&&endpoint.rfind("/explore/",0)==0&&endpoint.find("..")!=string::npos)return false;
        if(!token.empty()&&endpoint.rfind("/table/",0)==0)return false;
        if(!token.empty())auth="Authorization: Bearer "+token;
        done=false;
        if(!thread){
            closing=false;
            LightEvent_Init(&wake,RESET_ONESHOT);
            thread=threadCreate([](void* ptr){static_cast<Pipe*>(ptr)->worker();},
                                this,128*1024,0x30,-2,false);
            if(!thread){error=en::msg_network_worker_unavailable;scrub();return false;}
        }
        running=true;
        LightEvent_Signal(&wake);
        return true;
    }
};
}