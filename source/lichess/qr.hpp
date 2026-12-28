#pragma once
#include "credentials.hpp"
#include "../vendor/qrcodegen.h"
#include "../vendor/quirc/quirc.h"
namespace lichess {
struct Matrix {
    u8 bits[qrcodegen_BUFFER_LEN_FOR_VERSION(16)]{};
    int size=0;
    bool make(const string& url){
        u8 temp[sizeof(bits)];
        size=0;
        if(!qrcodegen_encodeText(url.c_str(),temp,bits,qrcodegen_Ecc_LOW,1,16,qrcodegen_Mask_AUTO,true))return false;
        size=qrcodegen_getSize(bits);return true;
    }
    bool dark(int x,int y)const{return qrcodegen_getModule(bits,x,y);}
};
inline string decodeFrame(quirc* reader,const u8* yuv){
    int w,h;auto pixels=quirc_begin(reader,&w,&h);
    for(int i=0;i<w*h;i++)pixels[i]=yuv[2*i];
    quirc_end(reader);
    for(int i=0;i<quirc_count(reader);++i){
        quirc_code code{};quirc_data data{};
        quirc_extract(reader,i,&code);
        if(!quirc_decode(&code,&data)&&data.payload_len>=5&&data.payload_len<=240&&
           !memcmp(data.payload,"C3L1:",5))return string((char*)data.payload,data.payload_len);
    }
    return {};
}
struct Camera {
    Thread worker=nullptr;
    std::atomic<bool> stop{false};
    string result;
    ~Camera(){stop=true;if(worker){threadJoin(worker,UINT64_MAX);threadFree(worker);}}
    bool start(){
        if(worker)return false;
        stop=false;result.clear();
        worker=threadCreate([](void* p){static_cast<Camera*>(p)->run();},this,128*1024,0x33,-2,false);
        return worker;
    }
    bool poll(){
        if(!worker||threadJoin(worker,0)!=0)return false;
        threadFree(worker);worker=nullptr;
        if(stop)wipe(result);
        return true;
    }
    void run(){
        if(R_FAILED(camInit()))return;
        constexpr int w=320,h=240,len=w*h*2;
        auto yuv=static_cast<u8*>(linearAlloc(len));
        auto reader=quirc_new();u32 bytes=0;
        bool good=yuv&&reader&&!quirc_resize(reader,w,h)&&
            R_SUCCEEDED(CAMU_SetSize(SELECT_OUT1,SIZE_QVGA,CONTEXT_A))&&
            R_SUCCEEDED(CAMU_SetOutputFormat(SELECT_OUT1,OUTPUT_YUV_422,CONTEXT_A))&&
            R_SUCCEEDED(CAMU_GetMaxBytes(&bytes,w,h))&&
            R_SUCCEEDED(CAMU_SetTransferBytes(PORT_CAM1,bytes,w,h))&&
            R_SUCCEEDED(CAMU_Activate(SELECT_OUT1))&&R_SUCCEEDED(CAMU_ClearBuffer(PORT_CAM1))&&
            R_SUCCEEDED(CAMU_StartCapture(PORT_CAM1));
        Ms end=nowMs()+90000;
        while(good&&!stop&&nowMs()<end){
            Handle event=0;
            if(R_FAILED(CAMU_SetReceiving(&event,yuv,PORT_CAM1,len,s16(bytes))))break;
            bool got=false;
            for(int i=0;!stop&&i<40;i++)if(R_SUCCEEDED(svcWaitSynchronization(event,50000000))){got=true;break;}
            svcCloseHandle(event);if(!got)break;
            GSPGPU_InvalidateDataCache(yuv,len);
            result=decodeFrame(reader,yuv);if(!result.empty())break;
        }
        CAMU_StopCapture(PORT_CAM1);CAMU_ClearBuffer(PORT_CAM1);CAMU_Activate(SELECT_NONE);camExit();
        if(reader)quirc_destroy(reader);
        if(yuv){clearBytes(yuv,len);linearFree(yuv);}
    }
};
}