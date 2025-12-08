#include "rami.h"




int main() {


    InitRami(800, 600, "Rami Game");
    
    while (!rami->shouldClose) {
        RamiUpdate();
        
        rami->backgroundColor[0] = 0.2f;
        rami->backgroundColor[1] = 0.3f;
        rami->backgroundColor[2] = 0.8f;
    }
    
    RamiCleanup();
    return 0;
}