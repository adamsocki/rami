#define GL_SILENCE_DEPRECATION

#include <stdio.h>

#include "camera/camera_module_tests.h"

int main(void) {
    printf("=== Rami Test Runner ===\n");
    RunCameraModuleTests();
    printf("=== Tests Completed ===\n");
    return 0;
}
