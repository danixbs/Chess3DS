#pragma once
#include "icon_data.hpp"
#include "navigation.hpp"
namespace ui {
inline C2D_SpriteSheet sheet=nullptr;
inline Tex3DS_SubTexture region[3][Count];
inline bool loadIcons(){
    sheet=C2D_SpriteSheetLoadFromMem(iconData,sizeof(iconData));
    if(!sheet)return false;
    auto image=C2D_SpriteSheetGetImage(sheet,0);
    C3D_TexSetFilter(image.tex,GPU_NEAREST,GPU_NEAREST);
    for(int r=0;r<3;r++)for(int i=0;i<Count;i++){
        unsigned short z=16+r*8;
        int x=i%6*40+4,y=(r*4+i/6)*40+4;
        region[r][i]={z,z,x/256.f,1-y/512.f,(x+z)/256.f,1-(y+z)/512.f};
    }
    return true;
}
inline void icon(Icon id,int x,int y,int z=iconSize){
    if(!sheet){
        C2D_DrawRectSolid(x+z/4,y+z/4,0,z/2,z/2,rgb(art::green));
        return;
    }
    auto img=C2D_SpriteSheetGetImage(sheet,0);
    img.subtex=&region[z<=16?0:z<=24?1:2][id];
    float scale=float(z)/img.subtex->width;
    C2D_ImageTint tint;C2D_PlainImageTint(&tint,rgb(art::green),.56f);
    C2D_DrawImageAt(img,x,y,0,art::cool?&tint:nullptr,scale,scale);
}
}
