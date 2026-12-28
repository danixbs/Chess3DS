#pragma once
namespace art {
inline C2D_SpriteSheet pieceSheet=nullptr;
inline Tex3DS_SubTexture pieceUV[12];
inline bool initPieces(const void* data,size_t n){
    pieceSheet=C2D_SpriteSheetLoadFromMem(data,n);
    if(!pieceSheet)return false;
    auto img=C2D_SpriteSheetGetImage(pieceSheet,0);
    C3D_TexSetFilter(img.tex,GPU_LINEAR,GPU_LINEAR);
    for(int i=0;i<12;i++){
        float l=(i%4)*0.25f,top=1-(i/4)*0.25f;
        pieceUV[i]={64,64,l,top,l+0.25f,top-0.25f};
    }
    return true;
}
inline void piece(float x,float y,float size,int p){
    if(!p)return;
    if(!pieceSheet){
        // A contrasting pip pattern keeps the position playable on allocation failure.
        const int border=p>0?ink:white;
        circle(x+size/2,y+size/2,size*.44f,border);
        circle(x+size/2,y+size/2,size*.38f,p>0?white:ink);
        for(int i=0;i<std::abs(p);i++)
            circle(x+size*(.32f+.18f*(i%3)),y+size*(.40f+.19f*(i/3)),size*.069f,border);
        return;
    }
    int i=std::abs(p)-1+(p<0?6:0);
    C2D_Image img=C2D_SpriteSheetGetImage(pieceSheet,0);
    img.subtex=&pieceUV[i];
    C2D_DrawImageAt(img,x,y,0,nullptr,size/64,size/64);
}
}
