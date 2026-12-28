#pragma once
// Shared identity and SD locations. Never derive paths from the display name.
#ifndef C3_LICHESS_ONLY
#define C3_LICHESS_ONLY 1
#endif
#define C3_VERSION "1.0.0-rc.6"
#define C3_APP "Chess3DS"
#define C3_FULL_ROOT "sdmc:/3ds/Chess3DS"
#define C3_LI_ROOT "sdmc:/3ds/Chess3DS-Lichess"

#define C3_ROOT C3_LI_ROOT
#define C3_OTHER_ROOT C3_FULL_ROOT
#define C3_EDITION "Lichess Edition"





#ifdef CHESS_BOARD_FIXTURES
#undef C3_ROOT
#undef C3_OTHER_ROOT

#define C3_ROOT "sdmc:/3ds/Chess3DS/qa-rc6-li"



#define C3_OTHER_ROOT C3_ROOT "/peer"
#endif
#define C3_AGENT C3_APP "/" C3_VERSION
