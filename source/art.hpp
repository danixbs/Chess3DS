#pragma once
#include <citro2d.h>
#include "chess.hpp"
#include "ui/theme.hpp"
namespace art {
inline u32 rgb(int c){return C2D_Color32(c>>16,(c>>8)&255,c&255,255);}
inline void rect(float x,float y,float w,float h,int c){C2D_DrawRectSolid(x,y,0,w,h,rgb(c));}
inline void circle(float x,float y,float r,int c){C2D_DrawCircleSolid(x,y,0,r,rgb(c));}
inline void round(float x,float y,float w,float h,float r,int c){
    rect(x+r,y,w-2*r,h,c);rect(x,y+r,w,h-2*r,c);
    circle(x+r,y+r,r,c);circle(x+w-r,y+r,r,c);
    circle(x+r,y+h-r,r,c);circle(x+w-r,y+h-r,r,c);
}
}
#include "pieces.hpp"
