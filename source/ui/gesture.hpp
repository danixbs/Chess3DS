#pragma once
#include "layout.hpp"

// Track screen coordinates, never a pointer into a changing game snapshot.
struct BoardGesture {
    int origin=-1, x=0, y=0, startX=0, startY=0, sprite=0, target=-1;
    bool dragging=false, rotated=false;
    static int cell(int x,int y,bool flip){
        if(!ui::board.contains(x,y))return -1;
        int sq=(y-ui::board.y)/ui::touchSize*8+(x-ui::board.x)/ui::touchSize;
        return flip?63-sq:sq;
    }
    void begin(int px,int py,int sq,int value,bool flip){
        origin=sq;sprite=value;rotated=flip;dragging=false;
        x=startX=px;y=startY=py;target=sq;
    }
    void track(int px,int py){
        x=px;y=py;
        int dx=x-startX,dy=y-startY;
        if(dx*dx+dy*dy>=25)dragging=true;
        target=cell(x,y,rotated);
    }
    void cancel(){origin=-1;dragging=false;}
};
