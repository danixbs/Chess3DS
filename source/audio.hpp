#pragma once
#include <3ds.h>
#include <algorithm>
#include <cstring>
#include "sounds.hpp"
#include "chess.hpp"

extern "C" const unsigned char opendsp_image[], opendsp_image_end[];

namespace audio {
using audio_assets::Effect;
inline Effect moveSound(const chess::Position& before,const chess::Position& after){
    const auto m=after.last;
    const int piece=std::abs(before.board[m.from]);
    if(piece==chess::Pawn&&(m.to<8||m.to>=56))return Effect::Promotion;
    if(piece==chess::King&&std::abs(m.to-m.from)==2)return Effect::Castle;
    if(after.check(after.side))return Effect::Check;
    if(before.board[m.to]||(piece==chess::Pawn&&m.to==before.ep))return Effect::Capture;
    return Effect::Move;
}
inline Effect resultSound(int outcome,int humanSide){
    if(outcome==3)return Effect::Draw;
    return outcome==(humanSide==1?1:2)?Effect::Win:Effect::Loss;
}

class AudioManager {
    static constexpr int channel=0;
    static constexpr unsigned count=unsigned(Effect::Count);
    static_assert(count==sizeof(audio_assets::clips)/sizeof(audio_assets::clips[0]));
    static constexpr unsigned aligned(unsigned bytes){return (bytes+127)&~127u;}
    int16_t* pcm=nullptr;
    unsigned offsets[count]{};
    ndspWaveBuf wave{};
    Effect playing=Effect::Count;
    Effect next=Effect::Count;
    Effect following=Effect::Count;
    int appliedGain=-1;

    bool allowed(Effect effect)const{
        if(!ready||suspended||volume==0||effect==Effect::Count)return false;
        if(effect==Effect::Test)return true;
        if(!enabled)return false;
        if(effect==Effect::Menu)return menu;
        if(effect==Effect::Warning)return warnings;
        return chessSounds;
    }
    void applyGain(int gain){
        if(appliedGain==gain)return;
        float mix[12]={};
        mix[0]=mix[1]=gain/100.f;
        ndspChnSetMix(channel,mix);
        appliedGain=gain;
    }
    void start(Effect effect){
        const unsigned id=unsigned(effect);
        wave={};
        wave.data_pcm16=pcm+offsets[id];
        wave.nsamples=audio_assets::clips[id].count;
        playing=effect;
        applyGain(volume);
        ndspChnWaveBufAdd(channel,&wave);
    }
public:
    bool ready=false, enabled=true,chessSounds=true,menu=true,warnings=true;
    bool suspended=false;
    int volume=60;
    Result initResult=0;
    AudioManager()=default;
    AudioManager(const AudioManager&)=delete;
    ~AudioManager(){close();}
    bool init(){
        if(ready)return true;
        ndspUseComponent(opendsp_image,
            static_cast<u32>(reinterpret_cast<uintptr_t>(opendsp_image_end)-
                             reinterpret_cast<uintptr_t>(opendsp_image)),0xff,0xff);
        initResult=ndspInit();
        if(R_FAILED(initResult))return false;
        unsigned bytes=0;
        for(unsigned i=0;i<count;++i){
            offsets[i]=bytes/sizeof(int16_t);
            bytes+=aligned(audio_assets::clips[i].count*sizeof(int16_t));
        }
        pcm=static_cast<int16_t*>(linearMemAlign(bytes,128));
        if(!pcm){
            initResult=MAKERESULT(RL_PERMANENT,RS_OUTOFRESOURCE,RM_APPLICATION,RD_OUT_OF_MEMORY);
            ndspExit();
            return false;
        }
        std::memset(pcm,0,bytes);
        for(unsigned i=0;i<count;++i){
            const auto& clip=audio_assets::clips[i];
            std::memcpy(pcm+offsets[i],clip.data,clip.count*sizeof(int16_t));
        }
        initResult=DSP_FlushDataCache(pcm,bytes);
        if(R_FAILED(initResult)){
            ndspExit();
            linearFree(pcm);pcm=nullptr;
            return false;
        }
        ndspChnReset(channel);
        ndspChnSetFormat(channel,NDSP_FORMAT_MONO_PCM16);
        ndspChnSetRate(channel,audio_assets::rate);
        ndspChnSetInterp(channel,NDSP_INTERP_LINEAR);
        ready=true;
        return true;
    }
    void update(){
        if(!ready)return;
        if(playing!=Effect::Count&&wave.status==NDSP_WBUF_DONE)playing=Effect::Count;
        if(playing==Effect::Count){
            while(next!=Effect::Count){
                const auto effect=next;
                next=following;
                following=Effect::Count;
                if(allowed(effect)){start(effect);break;}
            }
        }
        applyGain(allowed(playing)?volume:0);
    }
    void play(Effect effect,Effect after=Effect::Count){
        if(!allowed(effect))return;
        update();
        if(playing==Effect::Count){
            start(effect);
            next=after;
        }else if(effect==Effect::Warning){
            if(next==Effect::Count)next=effect;
        }else if(effect!=Effect::Menu){
            // Short queue with latest gameplay event. Never replay a backlog of clicks.
            next=effect;
            following=after;
        }
    }
    bool idle()const{return playing==Effect::Count&&next==Effect::Count;}
    void suspend(bool pause){
        suspended=pause;
        if(!pause||!ready)return;
        next=following=Effect::Count;
        ndspChnWaveBufClear(channel);
        playing=Effect::Count;
        applyGain(0);
    }
    void close(){
        if(!ready)return;
        suspend(true);
        ndspExit();
        linearFree(pcm);
        pcm=nullptr;
        ready=false;suspended=false;appliedGain=-1;
    }
};
}
