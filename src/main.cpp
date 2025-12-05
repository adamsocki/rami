#include "rami.h"




int main() {


    InitRami(800, 600, "Rami Game");
    
    while (!rami->should_close) {
        RamiUpdate();
        
        rami->background_color[0] = 0.2f;
        rami->background_color[1] = 0.3f;
        rami->background_color[2] = 0.8f;
    }
    
    RamiCleanup();
    return 0;
}