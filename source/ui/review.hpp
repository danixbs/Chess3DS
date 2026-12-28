#pragma once
#include "review_data.hpp"

namespace ui {
inline C2D_SpriteSheet reviewSheet=nullptr;
inline bool loadReviewIcons(){
    reviewSheet=C2D_SpriteSheetLoadFromMem(reviewData,sizeof(reviewData));
    if(!reviewSheet)return false;
    auto image=C2D_SpriteSheetGetImage(reviewSheet,0);
    C3D_TexSetFilter(image.tex,GPU_NEAREST,GPU_NEAREST);
    return true;
}
inline void reviewIcon(training::MoveType type,int x,int y,bool small=false){
    if(!reviewSheet){
        txt(x,y,.4f,art::white,"?");
        return;
    }
    const int id=static_cast<int>(type);
    const int left=2+38*(id%6);
    const int top=small?78+26*(id/6):2+38*(id/6);
    const unsigned short size=small?20:32;
    static Tex3DS_SubTexture regions[2][12]{};
    auto& tile=regions[small][id];
    tile={size,size,left/256.f,1-top/128.f,(left+size)/256.f,1-(top+size)/128.f};
    auto image=C2D_SpriteSheetGetImage(reviewSheet,0);
    image.subtex=&tile;
    C2D_DrawImageAt(image,x,y,0);
}
}
