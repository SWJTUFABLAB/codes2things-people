#pragma once
#include <stdint.h>

namespace td {
enum class Mode { Boot, Ready, Startle, Hold, Sulk, Recover, Fault };
struct Pose { float yaw, pitch, light; }; // relative degrees, normalized brightness
struct Logic {
    Mode mode=Mode::Boot;
    Pose pose{0,0,0}, from=pose, target=pose;
    uint32_t elapsed=0, duration=0, clock=0, lastGood=0, now=0;
    bool begun=false, wasNear=false, wasFar=false, armed=false, away=false, frozen=false;
    int side=1, count=0;
    uint32_t stamps[3]={}, nearMs=0, farMs=0;
    void move(Mode m, Pose goal, uint32_t ms) {
        mode=m; from=pose; target=goal; duration=ms; elapsed=0;
    }
    void approach() {
        armed=false; away=false;
        int keep=0;
        for(int i=0;i<count;i++) if(now-stamps[i]<=10000) stamps[keep++]=stamps[i];
        count=keep; stamps[count++]=now;
        if(count==3) {count=0; move(Mode::Sulk,{0,-20,0},700);}
        else {move(Mode::Startle,{float(side*25),-10,0.3f},650); side=-side;}
    }
    // Call frequently. -1=no new frame, -2=invalid, positive=valid mm.
    void tick(uint32_t t, int mm=-1) {
        if(mode==Mode::Fault) return;
        if(!begun){begun=true;clock=lastGood=t;}
        now=t;
        uint32_t dt=t-clock, gap=t-lastGood; clock=t;
        if(gap>=2000){mode=Mode::Fault;pose.light=0;return;}
        if(gap>=500){frozen=true;away=false;}
        if(gap>120 || mm==-2 || mm==0){nearMs=farMs=0;wasNear=wasFar=away=false;}
        if(mm>0){
            if(frozen){dt=0;frozen=false;}
            lastGood=t;
            if(mm<=350) away=false;
            nearMs=mm<220 && wasNear ? nearMs+gap : 0;
            farMs=mm>350 && wasFar ? farMs+gap : 0;
            wasNear=mm<220; wasFar=mm>350;
            if(nearMs>100) nearMs=100;
            if(farMs>=500){farMs=500;armed=away=true;}
            if(nearMs>=100 && armed){
                armed=false;
                if(mode!=Mode::Sulk && mode!=Mode::Boot){approach();dt=0;}
            }
        }
        if(frozen) return;
        if(mode==Mode::Boot){
            if(away){mode=Mode::Ready;pose={0,0,1};}
            return;
        }
        if(mode==Mode::Ready) return;
        if(elapsed<5000) elapsed+=dt;
        if(duration){
            uint32_t delayMs=mode==Mode::Startle ? 150 : 0;
            float u=elapsed<=delayMs?0:elapsed>=duration?1:float(elapsed-delayMs)/(duration-delayMs);
            float s=u*u*(3-2*u);
            pose={from.yaw+s*(target.yaw-from.yaw),from.pitch+s*(target.pitch-from.pitch),from.light+s*(target.light-from.light)};
        }
        if(mode==Mode::Startle && elapsed>=650)mode=Mode::Hold;
        if((mode==Mode::Hold || (mode==Mode::Sulk && elapsed>=3700)) && away)
            move(Mode::Recover,{0,0,1},2000);
        if(mode==Mode::Recover && elapsed>=2000)mode=Mode::Ready;
    }
};
}
