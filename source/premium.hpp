#pragma once
#include <3ds.h>
#include <cmath>
#include <cstring>
#include <cstdint>
#include "clock_core.hpp"
namespace premium {
struct Clock:ClockCore {
    static uint64_t now(){return svcGetSystemTick()/(SYSCLOCK_ARM11/1000);}
    void start(int control){startControl(controls[control],now());}
    int sync(int side,bool running,bool enabled){return syncAt(now(),side,running,enabled);}
};
}
