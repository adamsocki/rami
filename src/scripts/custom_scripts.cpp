#include "custom_scripts.h"
#include "script_registry.h"
#include "../log.h"

// [AUTO-GENERATED] Registration prototypes
void Register_TestScript(void);

void RegisterCustomScripts(void) {
    LOG_SYSTEM("Registering custom scripts...\n");
    Register_TestScript();
}
