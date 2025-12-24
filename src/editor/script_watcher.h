#ifndef SCRIPT_WATCHER_H
#define SCRIPT_WATCHER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_WATCHED_FILES 64

struct ScriptWatcher {
    char file_paths[MAX_WATCHED_FILES][256];
    int64_t last_modified[MAX_WATCHED_FILES];
    int file_count;
    int reload_required;
};

// Script watcher API
void InitScriptWatcher(struct ScriptWatcher* watcher);
void UpdateScriptWatcher(struct ScriptWatcher* watcher);
int IsReloadRequired(const struct ScriptWatcher* watcher);
void ClearReloadRequired(struct ScriptWatcher* watcher);
int ScanScriptsDirectory(struct ScriptWatcher* watcher);

#ifdef __cplusplus
}
#endif

#endif // SCRIPT_WATCHER_H
