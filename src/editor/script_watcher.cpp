#include "script_watcher.h"
#include "../log.h"
#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <time.h>
#include <string.h>

struct ScriptWatcher g_script_watcher = {0};

#define MAX_CUSTOM_SCRIPTS 64
#define CUSTOM_SCRIPT_NAME_LEN 64

struct CustomScriptEntry {
    char name[CUSTOM_SCRIPT_NAME_LEN];
    char path[256];
};

static int IsValidScriptName(const char* name) {
    if (!name || !name[0]) return 0;
    if (!(isalpha((unsigned char)name[0]) || name[0] == '_')) return 0;
    for (int i = 1; name[i] != '\0'; i++) {
        if (!(isalnum((unsigned char)name[i]) || name[i] == '_')) {
            return 0;
        }
    }
    return 1;
}

static int HasCppExtension(const char* name) {
    size_t len = name ? strlen(name) : 0;
    if (len < 4) return 0;
    return strcmp(name + len - 4, ".cpp") == 0;
}

static void AddScriptWatcherFile(struct ScriptWatcher* watcher, const char* path) {
    if (!watcher || !path || !path[0]) return;
    if (watcher->file_count >= MAX_WATCHED_FILES) {
        LOG_ERROR("Script watcher capacity reached, skipping: %s\n", path);
        return;
    }
    for (int i = 0; i < watcher->file_count; i++) {
        if (strcmp(watcher->file_paths[i], path) == 0) {
            return;
        }
    }
    strncpy(watcher->file_paths[watcher->file_count], path, 255);
    watcher->file_paths[watcher->file_count][255] = '\0';
    watcher->file_count++;
}

static void AddDefaultScriptWatcherFiles(struct ScriptWatcher* watcher) {
    AddScriptWatcherFile(watcher, "src/scripts/builtin_scripts.cpp");
    AddScriptWatcherFile(watcher, "src/scripts/script_registry.cpp");
    AddScriptWatcherFile(watcher, "src/scripts/script_library.cpp");
    AddScriptWatcherFile(watcher, "src/scripts/custom_scripts.cpp");
    AddScriptWatcherFile(watcher, "cartridges/cube_garden_cartridge.cpp");
    AddScriptWatcherFile(watcher, "cartridges/duck_cartridge.cpp");
}

static void AddCustomScriptEntry(struct CustomScriptEntry* entries, int* entryCount, int maxEntries,
                                 const char* name, const char* path) {
    if (!entries || !entryCount || !name || !path) return;
    if (*entryCount >= maxEntries) {
        LOG_ERROR("Too many custom scripts, skipping: %s\n", path);
        return;
    }
    for (int i = 0; i < *entryCount; i++) {
        if (strcmp(entries[i].name, name) == 0) {
            LOG_ERROR("Duplicate custom script name '%s', skipping: %s\n", name, path);
            return;
        }
    }
    strncpy(entries[*entryCount].name, name, CUSTOM_SCRIPT_NAME_LEN - 1);
    entries[*entryCount].name[CUSTOM_SCRIPT_NAME_LEN - 1] = '\0';
    strncpy(entries[*entryCount].path, path, 255);
    entries[*entryCount].path[255] = '\0';
    (*entryCount)++;
}

static void ScanCustomScriptsRecursive(const char* dirPath, struct CustomScriptEntry* entries, int* entryCount, int maxEntries) {
    DIR* dir = opendir(dirPath);
    if (!dir) {
        LOG_ERROR("Failed to open scripts directory: %s\n", dirPath);
        return;
    }
    
    struct dirent* entry = NULL;
    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        
        char fullPath[512];
        snprintf(fullPath, sizeof(fullPath), "%s/%s", dirPath, entry->d_name);
        
        struct stat st;
        if (stat(fullPath, &st) != 0) {
            continue;
        }
        
        if (S_ISDIR(st.st_mode)) {
            ScanCustomScriptsRecursive(fullPath, entries, entryCount, maxEntries);
            continue;
        }
        
        if (!S_ISREG(st.st_mode) || !HasCppExtension(entry->d_name)) {
            continue;
        }
        
        size_t nameLen = strlen(entry->d_name);
        if (nameLen <= 4) continue;
        char scriptName[CUSTOM_SCRIPT_NAME_LEN];
        size_t baseLen = nameLen - 4;
        if (baseLen >= CUSTOM_SCRIPT_NAME_LEN) {
            baseLen = CUSTOM_SCRIPT_NAME_LEN - 1;
        }
        strncpy(scriptName, entry->d_name, baseLen);
        scriptName[baseLen] = '\0';
        
        if (!IsValidScriptName(scriptName)) {
            LOG_ERROR("Invalid script name '%s' from file: %s\n", scriptName, fullPath);
            continue;
        }
        
        AddCustomScriptEntry(entries, entryCount, maxEntries, scriptName, fullPath);
    }
    
    closedir(dir);
}

static int CompareCustomScriptEntries(const void* a, const void* b) {
    const struct CustomScriptEntry* entryA = (const struct CustomScriptEntry*)a;
    const struct CustomScriptEntry* entryB = (const struct CustomScriptEntry*)b;
    return strcmp(entryA->name, entryB->name);
}

static int WriteCustomScriptsFile(const struct CustomScriptEntry* entries, int entryCount) {
    const char* outputPath = "src/scripts/custom_scripts.cpp";
    FILE* file = fopen(outputPath, "w");
    if (!file) {
        fprintf(stderr, "Failed to write %s\n", outputPath);
        return 0;
    }
    
    fprintf(file, "#include \"custom_scripts.h\"\n");
    fprintf(file, "#include \"script_registry.h\"\n");
    fprintf(file, "#include \"../log.h\"\n\n");
    fprintf(file, "// [AUTO-GENERATED] Registration prototypes\n");
    for (int i = 0; i < entryCount; i++) {
        fprintf(file, "void Register_%s(void);\n", entries[i].name);
    }
    fprintf(file, "\nvoid RegisterCustomScripts(void) {\n");
    fprintf(file, "    LOG_SYSTEM(\"Registering custom scripts...\\n\");\n");
    if (entryCount == 0) {
        fprintf(file, "    LOG_SYSTEM(\"No custom scripts found\\n\");\n");
    }
    for (int i = 0; i < entryCount; i++) {
        fprintf(file, "    Register_%s();\n", entries[i].name);
    }
    fprintf(file, "}\n");
    
    fclose(file);
    return 1;
}

void InitScriptWatcher(struct ScriptWatcher* watcher) {
    if (!watcher) return;
    
    int scanResult = ScanScriptsDirectory(watcher);
    if (scanResult < 0) {
        memset(watcher, 0, sizeof(struct ScriptWatcher));
        AddDefaultScriptWatcherFiles(watcher);
        UpdateScriptWatcher(watcher);
        ClearReloadRequired(watcher);
    }
    
    LOG_SYSTEM("Script watcher initialized with %d files\n", watcher->file_count);
}

void UpdateScriptWatcher(struct ScriptWatcher* watcher) {
    if (!watcher) return;
    
    for (int i = 0; i < watcher->file_count; i++) {
        struct stat st;
        if (stat(watcher->file_paths[i], &st) == 0) {
            if (st.st_mtime > watcher->last_modified[i]) {
                watcher->last_modified[i] = st.st_mtime;
                watcher->reload_required = 1;
                LOG_SYSTEM("Script file modified: %s\n", watcher->file_paths[i]);
            }
        }
    }
}

int IsReloadRequired(const struct ScriptWatcher* watcher) {
    return watcher ? watcher->reload_required : 0;
}

void ClearReloadRequired(struct ScriptWatcher* watcher) {
    if (watcher) {
        watcher->reload_required = 0;
    }
}

int ScanScriptsDirectory(struct ScriptWatcher* watcher) {
    struct CustomScriptEntry entries[MAX_CUSTOM_SCRIPTS];
    int entryCount = 0;
    
    ScanCustomScriptsRecursive("src/scripts/custom", entries, &entryCount, MAX_CUSTOM_SCRIPTS);
    if (entryCount > 1) {
        qsort(entries, entryCount, sizeof(struct CustomScriptEntry), CompareCustomScriptEntries);
    }
    
    if (!WriteCustomScriptsFile(entries, entryCount)) {
        return -1;
    }
    
    if (watcher) {
        memset(watcher, 0, sizeof(struct ScriptWatcher));
        AddDefaultScriptWatcherFiles(watcher);
        for (int i = 0; i < entryCount; i++) {
            AddScriptWatcherFile(watcher, entries[i].path);
        }
        UpdateScriptWatcher(watcher);
        ClearReloadRequired(watcher);
    }
    
    LOG_SYSTEM("Script scan complete: %d custom scripts\n", entryCount);
    return entryCount;
}
