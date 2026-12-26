// Host tests only. This test cannot send input to the device.
#include <assert.h>
#include "../ir/wipe_guard.h"

int main(void) {
    WipeGuard g = {0};
    assert(wipe_step(&g,19,0,10)==ARMED);
    for (int i=0; i<15; i++) assert(wipe_step(&g,80,1,100+i*100)==ARMED);
    assert(wipe_step(&g,25,0,2000)==CANCELLED);
    assert(wipe_step(&g,80,0,2100)==CANCELLED);
    assert(wipe_step(&g,19,0,3000)==ARMED);
    assert(wipe_step(&g,19,0,3300)==CANCELLED);
    for(int pass=0; pass<3; pass++){
        int start=5000+pass*10000;
        assert(wipe_step(&g,19,0,start)==ARMED);
        for(int i=1;i<=3;i++) assert(wipe_step(&g,80,0,start+i*350)==1+i);
        assert(wipe_step(&g,19,1,start+1200)==CONFIRM);
        if(pass==0) assert(wipe_step(&g,25,0,start+1300)==CANCELLED);
        if(pass==1) assert(wipe_step(&g,19,0,start+9000)!=SWIPE);
        if(pass==2) assert(wipe_step(&g,19,0,start+1300)==SWIPE);
        g.stage=0;
    }
    return 0;
}
