#include <3ds.h>
#include <cstdio>
#include <sys/stat.h>
#include <vector>
#include "../source/audio.hpp"
#include "../source/fen.hpp"

int main(){
    gfxInitDefault();consoleInit(GFX_TOP,nullptr);
    mkdir("sdmc:/3ds",0777);mkdir("sdmc:/3ds/Chess3DS",0777);
    FILE* log=fopen("sdmc:/3ds/Chess3DS/audio-090.txt","w");
    if(!log)return 1;
    audio::AudioManager audio;
    audio.play(audio::Effect::Move);
    audio.update();
    audio.suspend(true);
    audio.suspend(false);
    audio.close();
    const bool safe=audio.idle();
    const bool ready=audio.init();
    fprintf(log,"NDSP + OpenDSP init=%08lX\n",(unsigned long)audio.initResult);fflush(log);
    if(!ready){fclose(log);gfxExit();return 1;}
    // NDSP copies 160 stereo frames at a time into its capture ring.
    constexpr unsigned frames=160*256;
    std::vector<int16_t> pcm(frames*2);
    ndspWaveBuf capture{};
    capture.data_pcm16=pcm.data();capture.nsamples=frames;
    int passed=0,total=0;
    auto pump=[&](int count){
        for(int i=0;i<count&&aptMainLoop();++i){
            audio.update();gspWaitForVBlank();
        }
    };
    auto record=[&](const char* name,audio::Effect effect,bool expectSound,audio::Effect after=audio::Effect::Count){
        std::fill(pcm.begin(),pcm.end(),0);
        capture.offset=0;
        ndspSetCapture(&capture);
        pump(5);
        audio.play(effect,after);
        pump(after==audio::Effect::Count?36:55);
        ndspSetCapture(nullptr);
        pump(3);
        int peak=0;unsigned nonzero=0;
        for(auto sample:pcm){peak=std::max(peak,std::abs(int(sample)));nonzero+=sample!=0;}
        bool ok=audio.idle()&&(expectSound?peak>100&&nonzero>100:peak==0);
        ++total;passed+=ok;
        fprintf(log,"%s %s (peak %d, nonzero %u, idle %d)\n",ok?"PASS":"FAIL",name,peak,nonzero,audio.idle());fflush(log);
        printf("%s %s\n",ok?"PASS":"FAIL",name);
        return peak;
    };
    auto check=[&](const char* name,bool ok){
        ++total;passed+=ok;
        fprintf(log,"%s %s\n",ok?"PASS":"FAIL",name);
    };
    auto move=[&](const char* fen,chess::Move m,audio::Effect expected){
        chess::Game game;
        if(fen){
            chess::Position p;int half=0,full=0;std::string error;
            if(!chess::parseFen(fen,p,half,full,error))return false;
            game.reset(p,full);
        }
        return game.play(m)&&audio::moveSound(game.positions[0],game.current())==expected;
    };
    check("Disabled device safe before init",safe);
    check("classify legal move",move(nullptr,{52,36},audio::Effect::Move));
    check("classify en passant capture",move("4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1",{28,19},audio::Effect::Capture));
    check("classify check",move("4k3/8/8/8/8/8/3R4/3K4 w - - 0 1",{51,52},audio::Effect::Check));
    check("classify castle",move("4k3/8/8/8/8/8/8/4K2R w K - 0 1",{60,62},audio::Effect::Castle));
    check("classify underpromotion",move("4k3/P7/8/8/8/8/8/4K3 w - - 0 1",{8,0,chess::Knight},audio::Effect::Promotion));
    check("result for either color",audio::resultSound(1,1)==audio::Effect::Win&&
        audio::resultSound(1,-1)==audio::Effect::Loss&&audio::resultSound(3,1)==audio::Effect::Draw);
    record("test tone",audio::Effect::Test,true);
    for(unsigned i=0;i<unsigned(audio::Effect::Test);++i)
        record(audio_assets::clips[i].name,audio::Effect(i),true);
    record("mate then result",audio::Effect::Mate,true,audio::Effect::Win);
    // Locate the actual onset instead of assuming fixed mixer latency.
    // The short RC combination is already over at the old 440 ms cutoff.
    unsigned first=0;
    while(first<frames&&std::abs(int(pcm[2*first]))<100)++first;
    auto length=[](audio::Effect id){
        const auto count=audio_assets::clips[unsigned(id)].count;
        return unsigned((uint64_t(count)*unsigned(NDSP_SAMPLE_RATE)+audio_assets::rate-1)/audio_assets::rate);
    };
    unsigned mateFrames=length(audio::Effect::Mate),winFrames=length(audio::Effect::Win);
    unsigned peak=0,loud=0;
    // The second click of the result must be present in the latter half.
    unsigned begin=first+mateFrames+winFrames/2;
    unsigned end=std::min(frames,first+mateFrames+winFrames+unsigned(NDSP_SAMPLE_RATE/10));
    for(unsigned i=begin;i<end;++i){
        unsigned sample=unsigned(std::abs(int(pcm[2*i])));
        peak=std::max(peak,sample);loud+=sample>100;
    }
    fprintf(log,"Outcome window: onset %u, mate %u, win %u, peak %u, loud %u\n",first,mateFrames,winFrames,peak,loud);
    check("result is audible after the mate clip ends",first<frames&&peak>100&&loud>32);
    audio.enabled=false;record("master mute",audio::Effect::Move,false);
    record("explicit preview with master off",audio::Effect::Test,true);
    audio.enabled=true;audio.chessSounds=false;record("chess switch",audio::Effect::Castle,false);
    audio.chessSounds=true;audio.menu=false;record("menu switch",audio::Effect::Menu,false);
    audio.warnings=false;record("warning switch",audio::Effect::Warning,false);
    audio.volume=0;record("volume zero",audio::Effect::Test,false);
    audio.volume=100;int full=record("volume 100",audio::Effect::Test,true);
    audio.volume=30;int low=record("volume 30",audio::Effect::Test,true);
    bool scaled=full>2*low&&low>0;
    ++total;passed+=scaled;
    fprintf(log,"%s volume scaling\n",scaled?"PASS":"FAIL");
    audio.suspend(true);record("suspended",audio::Effect::Test,false);
    audio.suspend(false);record("resume",audio::Effect::Test,true);
    fprintf(log,"%d/%d passed\n",passed,total);fclose(log);
    audio.close();gfxExit();return passed==total?0:1;
}
