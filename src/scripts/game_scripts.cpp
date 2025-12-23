#include "script_registry.h"
#include "builtin_scripts.h"
#include "custom_scripts.h"
#include <stdio.h>

extern "C" {

int RegisterGameScripts(struct ScriptInfo* registry, int max_scripts) {
    printf("Registering game scripts from library...\n");
    
    // Register built-in scripts
    // This will call RegisterScript which adds to the global registry in rami_engine
    RegisterBuiltinScripts();
    RegisterCustomScripts();
    
    return GetRegisteredScriptCount();
}

}
