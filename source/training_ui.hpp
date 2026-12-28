#pragma once

int moveTypeColor(training::MoveType type){
    constexpr int colors[]={0x728191,0xc88a56,0x8792bb,0x79b737,0x32ad72,0x87a961,
                            0xe8ae23,0xef7934,0xe24250,0xd75c66,0x418fde,0x0ab6a5};
    return colors[static_cast<int>(type)];
}
void reviewLegend(){
    using T=training::MoveType;
    constexpr T grades[]={T::Brilliant,T::Great,T::Best,T::Excellent,T::Good,T::Book,
                          T::Inaccuracy,T::Mistake,T::Blunder,T::Miss,T::Forced,T::None};
    rect(0,0,320,240,bg);
    txt(14,8,.57f,green,"Move symbols");
    for(int i=0;i<12;i++){
        int x=9+(i/6)*153,y=35+(i%6)*29;
        round(x,y,148,26,5,panel);
        ui::reviewIcon(grades[i],x+5,y+3,true);
        fitText(x+31,y+5,113,.43f,white,grades[i]==T::None?"Low depth":training::moveTypeName(grades[i]));
    }
    fitText(12,215,296,.45f,muted,"Tap or press B to close",true);
}
void reviewMarker(const App& app,int bx,int by,int size){
    const auto& result=app.trainer.analyzer.result;
    auto paint=[&](int square,int color){
        if(square<0)return;
        int visual=app.flipped?63-square:square;
        frame(bx+(visual%8)*size+2,by+(visual/8)*size+2,size-4,color,2);
    };
    if(result.compared){
        paint(result.playedMove.from,moveTypeColor(result.type));
        paint(result.playedMove.to,moveTypeColor(result.type));
    }
    if(app.trainer.analysisReturn==training::Board)paint(result.bestMove.to,green);
}
template<class T> void exerciseBoard(const App& app,const T& trainer,int bx,int by,int size,bool focused){
    const auto& position=trainer.lesson.current();
    int selected=focused?trainer.selected:-1;
    auto choices=selected>=0&&app.hints?position.legal(selected):std::vector<chess::Move>{};
    for(int y=0;y<8;y++)for(int x=0;x<8;x++){
        int sq=trainer.screenSquare(x,y);
        int color=((x+y)&1)?(app.theme?teal:dark):light;
        if(sq==position.last.from||sq==position.last.to)color=lastTile;
        if(sq==selected)color=selection;
        int left=bx+x*size,top=by+y*size;
        rect(left,top,size,size,color);
        if(position.board[sq]&&!(size==30&&app.drag.dragging&&sq==app.drag.origin))piece(left+1,top+1,size-2,position.board[sq]);
        if(sq==trainer.hintFrom)frame(left,top,size,0xffdb70,2);
        else if(sq==selected||(focused&&sq==trainer.focus))frame(left,top,size,green,sq==selected?2:1);
        if(std::any_of(choices.begin(),choices.end(),[&](chess::Move m){return sq==m.to;}))
            squareHint(left,top,size,position.board[sq]!=0);
        if(app.coords&&y==7)txt(left+2,top+size-12,.34f,((x+y)&1)?light:0x526d3e,std::string(1,char('a'+sq%8)));
        if(app.coords&&x==0)txt(left+2,top,.34f,((x+y)&1)?light:0x526d3e,std::string(1,char('8'-sq/8)));
    }
}
void lessonBoard(const App& app,int bx,int by,int size,bool focused){
    exerciseBoard(app,app.trainer,bx,by,size,focused);
}
void trainingTop(const App& app){
    const auto& t=app.trainer;
    rect(0,0,400,240,bg);
    round(81,1,238,238,4,edge);
    lessonBoard(app,84,4,29,false);
    logo(10,12,24);
    txt(8,44,.45f,green,t.opening?"Opening":"Puzzle");
    txt(8,66,.43f,white,std::to_string(t.listRow()+1)+" / "+std::to_string(t.total()));
    if(!t.opening&&t.hintFrom>=0){
        std::istringstream hint(training::puzzles[t.index].hint);
        int y=93;
        std::string row;
        for(std::string word;hint>>word;){
            if(!row.empty()&&row.size()+1+word.size()>15){
                fitText(8,y,67,.4f,muted,row);y+=14;row.clear();
            }
            if(!row.empty())row+=" ";
            row+=word;
        }
        if(!row.empty())fitText(8,y,67,.4f,muted,row);
    }
    const auto& g=t.lesson;
    txt(324,17,.47f,green,"TRAIN");
    txt(324,48,.42f,muted,"To move");
    txt(324,70,.49f,white,g.current().side==1?"White":"Black");
    txt(324,106,.43f,muted,"Progress");
    txt(324,127,.51f,white,std::to_string(g.cursor)+" / "+std::to_string(g.moves.size()));
    round(324,149,66,5,2,panel);
    if(!g.moves.empty()&&g.cursor)round(324,149,66*g.cursor/g.moves.size(),5,2,green);
    if(t.replyAt)txt(324,184,.45f,muted,"Reply...");
    else if(t.finished()){
        txt(324,184,.42f,green,t.assisted?"Practiced":"Complete");
    }else if(!t.feedback.empty()){
        txt(324,184,.43f,t.feedback=="Hint shown"?green:0xffcc75,
            t.feedback=="Try another move"||t.feedback=="Choose a legal move"?"Try again":t.feedback=="Try the move in the line"?"Try line":t.feedback);
    }
    if(t.failedSave)txt(7,208,.42f,0xffcc75,"SD error");
}

void trainingButton(int x,int y,int width,int h,const char* label,bool accented=false){
    round(x,y,width,h,5,accented?primaryActive:panel);
    fitText(x+3,y+(h-16)/2,width-6,.43f,white,label,true);
}
void trainingScreen(const App& a){
    const auto& t=a.trainer;
    if(a.page==training::Board){
        lessonBoard(a,40,0,30,true);
        trainingButton(2,2,36,41,"Back");
        trainingButton(2,54,36,41,"Hint");
        trainingButton(2,103,36,41,t.opening?"Line":"Solve");
        trainingButton(282,55,36,41,"Reset");
        trainingButton(282,106,36,41,"Next",t.finished());
        trainingButton(282,157,36,41,"Eval");
        return;
    }
    if(a.page==training::Analysis){
        const auto& r=t.analyzer.result;
        bool busy=t.analyzer.busy()||t.reviewQueued;
        bool game=t.analysisReturn!=training::Board;
        if(t.showLegend){reviewLegend();return;}
        txt(14,45,.55f,green,game?"Game Review":"Position analysis");
        txt(14,64,.4f,muted,r.stockfish?"Stockfish 8  /  Local":game?"X   Move symbols":"Local engine");
        if(game&&a.replay.cursor){
            size_t ply=a.replay.cursor-1;
            std::string move=std::to_string(a.replay.moveNumber(ply))+
                (a.replay.whiteMove(ply)?". ":"... ")+a.replay.moves[ply];
            round(158,43,150,37,7,panel);
            fitText(162,51,106,.55f,white,move,true);
            if(r.compared)ui::reviewIcon(r.type,271,46);
            else if(busy)txt(278,50,.48f,muted,"...");
        }else if(game)fitText(166,53,138,.44f,muted,"Start position",true);
        rect(14,88,292,8,0x444c43);
        if(r.depth){
            int share=std::clamp(training::reviewValue(r.displayedScore())*292/1000,0,292);
            if(share>0)rect(14,88,share,8,light);
            if(share<292)rect(14+share,88,292-share,8,0x111513);
        }
        rect(159,87,2,10,green);
        txt(14,100,.42f,white,r.depth?"White score  "+training::Analyzer::scoreText(r.displayedScore()):
            !t.analysisNotice.empty()?t.analysisNotice:busy?"Calculating...":"Select Analyze");
        if(r.depth){
            txt(251,101,.37f,muted,"Depth "+std::to_string(r.depth));
            if(r.terminal)txt(14,130,.43f,muted,r.displayedScore()?"Checkmate":"Drawn position");
            else if(r.compared){
                round(12,118,296,27,5,panel);
                fitText(20,123,278,.45f,white,"Played   "+r.playedLine);
                round(12,149,296,27,5,panel);
                fitText(20,154,278,.45f,green,"Best   "+r.line);
            }else if(!game){
                round(12,118,296,27,5,panel);
                fitText(20,123,278,.45f,green,"Best   "+r.line);
            }else txt(14,130,.43f,muted,"Next >  to review the first move");
        }
        if(game&&a.liReplay&&a.replay.cursor&&!a.li.restricted()){
            for(const auto& h:a.li.history){
                if(lichess::localId(h.id)!=a.chosen.meta.id||h.analysis.size()!=a.replay.moves.size())continue;
                const auto& node=h.analysis[a.replay.cursor-1];
                if(!node.variation.empty()){
                    round(12,149,296,27,5,panel);
                    fitText(20,154,278,.45f,green,"Lichess   "+node.variation);
                }
            }
        }
        if(a.li.enabled&&game&&t.allowed(a)){
            trainingButton(12,181,172,29,busy?"Cancel":"Analyze",true);
            trainingButton(191,181,117,29,"Y   Cloud");
        }else menuButton(181,29,busy?"Cancel":"Analyze",true);
        trainingButton(12,216,90,23,"< Back");
        if(t.analysisReturn!=training::Board){
            trainingButton(112,216,90,23,"< Prev");
            trainingButton(208,216,100,23,"Next >");
        }
        return;
    }
    if(a.page==training::PuzzleList||a.page==training::OpeningList){
        txt(14,43,.5f,green,t.opening?"Opening Trainer":"Puzzles");
        int first=a.setting/7*7;
        if(t.opening){
            round(184,40,124,22,5,panel);
            fitText(186,42,120,.44f,green,"L / R    "+std::to_string(first/7+1)+" of 2",true);
        }
        for(int i=first;i<std::min(first+7,t.total());i++){
            auto b=ui::lesson(i-first);int y=b.y;int item=t.itemAt(i);
            bool finished=t.opening?t.progress.opening[item]!=0:t.progress.puzzle[item]==training::Solved;
            round(b.x,y,b.w,b.h,5,a.setting==i?activePanel:panel);
            fitText(21,y+1,167,.46f,white,t.opening?training::openings[item].name:training::puzzles[item].name);
            const char* status=finished?(t.opening?"Trained":"Solved"):
                t.opening?"":training::difficulties[training::puzzles[item].difficulty];
            fitText(191,y+2,105,.43f,finished?green:muted,status,true);
        }
        backFooter();return;
    }
    if(a.page==training::Statistics){
        int attempts=0,solved=0,byLevel[3]{},openings=0;
        for(size_t i=0;i<t.progress.puzzle.size();i++){
            int status=t.progress.puzzle[i];
            if(status>=training::Attempted)attempts++;
            if(status==training::Solved){solved++;byLevel[training::puzzles[i].difficulty]++;}
        }
        for(int checked:t.progress.opening)openings+=checked;
        txt(14,47,.56f,green,"Training Statistics");
        txt(14,72,.45f,white,"Tried  "+std::to_string(attempts)+"     Solved  "+std::to_string(solved));
        txt(14,94,.45f,white,"Success  "+(attempts?std::to_string(100*solved/attempts)+"%":"-"));
        round(14,115,292,5,2,panel);
        if(attempts&&solved)round(14,115,292*solved/attempts,5,2,green);
        for(int i=0;i<3;i++)
            txt(14,126+i*16,.43f,muted,std::string(training::difficulties[i])+"   "+std::to_string(byLevel[i]));
        txt(14,183,.46f,green,"Openings trained  "+std::to_string(openings)+" / "+std::to_string(training::openingCount));
        trainingButton(12,216,90,23,"< Back");return;
    }
    if(a.page==training::Promotion){
        txt(14,48,.56f,green,"Promote pawn");
        const int types[]={chess::Queen,chess::Rook,chess::Bishop,chess::Knight};
        for(int i=0;i<4;i++){
            auto b=ui::promotion(i);
            round(b.x,b.y,b.w,b.h,7,i==a.setting?primaryActive:panel);
            piece(b.x+5,b.y+10,60,t.lesson.current().side*types[i]);
        }
        backFooter();return;
    }
    txt(14,47,.55f,green,t.title());
    bool reveal=a.page==training::Solution;
    if(t.opening||reveal){
        fitText(14,79,291,.47f,white,t.line());
        if(t.opening){
            if(!reveal){
                const char* sides[]={"Both sides","White","Black"};
                trainingButton(12,146,296,25,(std::string("X    Practice as    ")+sides[t.practiceSide]).c_str());
            }
            std::string explanation=training::openings[t.index].explanation;
            size_t sep=explanation.find("  ");
            fitText(14,109,292,.42f,muted,explanation.substr(0,sep));
            if(sep!=std::string::npos)
                fitText(14,127,292,.42f,muted,explanation.substr(explanation.find_first_not_of(' ',sep)));
        }else txt(14,108,.44f,muted,"Follow this line on the board.");
    }else{
        const char* goals[]={t.lesson.moves.size()==1?"Mate in one":"Mate in two",
            "Fork king and queen","Exploit the pin","Skewer the queen","Capture the queen"};
        txt(14,76,.49f,white,goals[training::puzzles[t.index].goal]);
        txt(14,99,.42f,muted,t.flipped()?"Black to move":"White to move");
        txt(14,119,.44f,green,training::difficulties[training::puzzles[t.index].difficulty]);
    }
    menuButton(174,34,reveal?"Return to board":"Start",true,true);backFooter();
}
