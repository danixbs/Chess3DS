#include "edition.hpp"
#include "english.hpp"
#pragma once
#include <3ds.h>
#include <malloc.h>
#include <atomic>
#include <curl/curl.h>
#include "roots.hpp"
#include "online_data.hpp"

namespace online {
inline std::atomic<u32> pauseStart{0};
inline std::atomic<u32> pauseTime{65000};
inline void pauseLichess(int64_t seconds=65){pauseTime=u32(std::clamp<int64_t>(seconds,65,2147483)*1000);pauseStart=u32(osGetTime())|1u;}
inline bool lichessPaused(){auto t=pauseStart.load();return t&&u32((u32(osGetTime())|1u)-t)<pauseTime.load();}
enum class Request {



    Daily };
class Client {
    Thread worker=nullptr;
    u32* sockets=nullptr;
    bool ssl=false,ready=false;

    string body;
    std::atomic<bool> stop{false};









    std::atomic_flag starting=ATOMIC_FLAG_INIT;
    bool init(){
        if(ready)return true;
        constexpr size_t size=1024*1024;
        auto mem=static_cast<u32*>(memalign(4096,size));
        if(!mem){error="Not enough memory";return false;}
        if(R_FAILED(socInit(mem,size))){free(mem);error="3DS network unavailable";return false;}
        sockets=mem;
        ssl=R_SUCCEEDED(sslcInit(0));
        if(!ssl||curl_global_init(CURL_GLOBAL_DEFAULT)!=CURLE_OK){
            error="Cannot start HTTPS";shutdown();return false;
        }
        ready=true;return true;
    }
    void shutdown(){
        if(ready)curl_global_cleanup();
        if(ssl)sslcExit();
        if(sockets){socExit();free(sockets);}
        sockets=nullptr;ready=ssl=false;
    }
    static int progress(void* arg,curl_off_t,curl_off_t,curl_off_t,curl_off_t){
        return static_cast<Client*>(arg)->stop.load()?1:0;
    }
    static size_t receive(char* data,size_t size,size_t count,void* arg){
        auto& self=*static_cast<Client*>(arg);
        size_t n=size*count;
        if(self.stop.load())return 0;






        {
            if(n>(self.type==Request::Daily?65536u:262144u)-self.body.size()){self.error="Response too large";return 0;}
            self.body.append(data,n);
        }
        self.received+=n;return n;
    }
    bool fetch(CURL* c,const string& suffix,int phase){
        if(stop)return false;
        step=phase;body.clear();received=0;
        string url="https://lichess.org/api/puzzle/daily";



        (void)suffix;

        curl_blob ca{const_cast<char*>(chessRoots),sizeof(chessRoots),CURL_BLOB_NOCOPY};
        char detail[CURL_ERROR_SIZE]{};
        if(curl_easy_setopt(c,CURLOPT_URL,url.c_str())||
           curl_easy_setopt(c,CURLOPT_CAINFO_BLOB,&ca)||
           curl_easy_setopt(c,CURLOPT_SSL_VERIFYPEER,1L)||
           curl_easy_setopt(c,CURLOPT_SSL_VERIFYHOST,2L)||
           curl_easy_setopt(c,CURLOPT_PROTOCOLS_STR,"https")||
           curl_easy_setopt(c,CURLOPT_FOLLOWLOCATION,0L)||
           curl_easy_setopt(c,CURLOPT_USERAGENT,C3_AGENT " (Nintendo 3DS)")||
           curl_easy_setopt(c,CURLOPT_ACCEPT_ENCODING,"gzip")||
           curl_easy_setopt(c,CURLOPT_CONNECTTIMEOUT,12L)||
           curl_easy_setopt(c,CURLOPT_TIMEOUT,type==Request::Daily?18L:60L)||
           curl_easy_setopt(c,CURLOPT_NOSIGNAL,1L)||
           curl_easy_setopt(c,CURLOPT_WRITEFUNCTION,receive)||
           curl_easy_setopt(c,CURLOPT_WRITEDATA,this)||
           curl_easy_setopt(c,CURLOPT_XFERINFOFUNCTION,progress)||
           curl_easy_setopt(c,CURLOPT_XFERINFODATA,this)||
           curl_easy_setopt(c,CURLOPT_NOPROGRESS,0L)||
           curl_easy_setopt(c,CURLOPT_ERRORBUFFER,detail)){
            error="Cannot configure HTTPS";return false;
        }
        auto rc=curl_easy_perform(c);
        curl_easy_setopt(c,CURLOPT_ERRORBUFFER,nullptr);
        long code=0;curl_easy_getinfo(c,CURLINFO_RESPONSE_CODE,&code);
        diagnostic=detail;
        if(type==Request::Daily&&code==429)pauseLichess();
        if(stop)return false;
        if(type==Request::Daily && code && code!=200)error=code==429?"Rate limit. Please wait":"Lichess HTTP "+std::to_string(code);






        else if(rc==CURLE_COULDNT_RESOLVE_HOST)error="DNS failed. Check Wi-Fi";
        else if(rc==CURLE_COULDNT_CONNECT)error="Cannot connect. Check Wi-Fi";
        else if(rc==CURLE_OPERATION_TIMEDOUT)error="Connection timed out";
        else if(rc==CURLE_PEER_FAILED_VERIFICATION)error="TLS failed. Check system date";
        else if(rc==CURLE_SSL_CONNECT_ERROR)error="Secure connection failed";
        else if(rc!=CURLE_OK&&error.empty())error="Network error "+std::to_string(rc);
        else if(!code)error="No response";
        return error.empty();
    }
    void run(CURL* c){
        if(type==Request::Daily){fetch(c,"",5);return;}








































    }
    static void entry(void* arg){
        auto& self=*static_cast<Client*>(arg);
        if(self.stop||!self.prepareNetwork())return;
        auto c=curl_easy_init();
        if(!c){self.error="Cannot start connection";return;}
        self.run(c);curl_easy_cleanup(c);
    }
public:
    bool prepareNetwork(){
        while(starting.test_and_set(std::memory_order_acquire))svcSleepThread(1000000);
        bool ok=init();starting.clear(std::memory_order_release);return ok;
    }
    // Only the atomics are read by the UI before the worker has joined.
    std::atomic<unsigned> received{0};
    std::atomic<int> step{0};
    const string& dailyResponse()const{return body;}
    Request type=Request::Daily;
    string error,diagnostic;









    ~Client(){
        cancel();if(worker){threadJoin(worker,UINT64_MAX);threadFree(worker);}
        shutdown();



    }
    bool start(Request what,const string& user,const string& selected=""){
        if(worker)return false;
        if(what==Request::Daily&&lichessPaused()){error="Rate limit. Please wait";return false;}
        type=what;

        (void)user;(void)selected;




        error.clear();diagnostic.clear();step=0;received=0;stop=false;
        worker=threadCreate(entry,this,128*1024,0x31,-2,false);
        if(!worker)error="Cannot start network task";
        return worker!=nullptr;
    }
    void cancel(){stop=true;}
    bool busy()const{return worker!=nullptr;}
    bool poll(){
        if(!worker||threadJoin(worker,0)!=0)return false;
        threadFree(worker);worker=nullptr;
        if(stop)error="Cancelled";













        return true;
    }
};
}
