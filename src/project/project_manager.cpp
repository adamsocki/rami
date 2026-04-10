#define GL_SILENCE_DEPRECATION
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "../../external/cjson/cJSON.h"

#include "project_manager.h"
#include "../level/level_data.h"

#define DEFAULT_LEVEL_NAME "Level 1"
#define DEFAULT_LEVEL_ID "level1"
#define DEFAULT_LEVEL_PATH "levels/level1.json"

static int ResolvePath(const char* input, char* output, size_t outputSize) {
    if (!input || !output || outputSize == 0) return PROJECT_ERR_INVALID;

    errno = 0;
    if (!realpath(input, output)) {
        if (errno == ENAMETOOLONG || errno == ERANGE) return PROJECT_ERR_INVALID;
        return PROJECT_ERR_IO;
    }

    if (strlen(output) >= outputSize) return PROJECT_ERR_INVALID;
    return PROJECT_OK;
}

static void TrimTrailingSlash(char* path) {
    size_t len = 0;

    if (!path) return;
    len = strlen(path);
    while (len > 1 && path[len - 1] == '/') {
        path[len - 1] = '\0';
        len--;
    }
}

static int ExtractDirectory(const char* filePath, char* output, size_t outputSize) {
    const char* lastSlash = NULL;
    size_t len = 0;

    if (!filePath || !output || outputSize == 0) return PROJECT_ERR_INVALID;

    lastSlash = strrchr(filePath, '/');
    if (!lastSlash) return PROJECT_ERR_INVALID;

    len = (lastSlash == filePath) ? 1 : (size_t)(lastSlash - filePath);
    if (len >= outputSize) return PROJECT_ERR_INVALID;

    memcpy(output, filePath, len);
    output[len] = '\0';
    return PROJECT_OK;
}

static int BuildProjectPath(const char* rootPath, const char* relativePath, char* output, size_t outputSize) {
    size_t rootLen = 0;
    int len = 0;

    if (!rootPath || rootPath[0] == '\0' || !relativePath || relativePath[0] == '\0') return PROJECT_ERR_INVALID;
    if (!output || outputSize == 0) return PROJECT_ERR_INVALID;
    if (relativePath[0] == '/') return PROJECT_ERR_INVALID;

    rootLen = strlen(rootPath);
    while (rootLen > 1 && rootPath[rootLen - 1] == '/') {
        rootLen--;
    }

    if (rootLen == 1 && rootPath[0] == '/') {
        len = snprintf(output, outputSize, "/%s", relativePath);
    } else {
        len = snprintf(output, outputSize, "%.*s/%s", (int)rootLen, rootPath, relativePath);
    }

    if (len < 0 || len >= (int)outputSize) return PROJECT_ERR_INVALID;

    if (rootLen > 1) {
        if (strncmp(output, rootPath, rootLen) != 0 || output[rootLen] != '/') return PROJECT_ERR_INVALID;
    } else {
        if (output[0] != '/') return PROJECT_ERR_INVALID;
    }

    return PROJECT_OK;
}

static int CheckDirectoryEmpty(const char* path, int* outEmpty) {
    DIR* dir = NULL;
    struct dirent* entry = NULL;
    int empty = 1;

    if (!path || !outEmpty) return PROJECT_ERR_INVALID;

    dir = opendir(path);
    if (!dir) return PROJECT_ERR_IO;

    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") != 0 &&
            strcmp(entry->d_name, "..") != 0 &&
            strcmp(entry->d_name, ".DS_Store") != 0 &&
            strcmp(entry->d_name, ".localized") != 0) {
            empty = 0;
            break;
        }
    }

    closedir(dir);
    *outEmpty = empty;
    return PROJECT_OK;
}

static int EnsureDirectoryExists(const char* path) {
    struct stat st;

    if (!path || path[0] == '\0') return PROJECT_ERR_INVALID;

    if (stat(path, &st) == 0) {
        if (S_ISDIR(st.st_mode)) return PROJECT_OK;
        return PROJECT_ERR_INVALID;
    }

    if (mkdir(path, 0755) != 0) return PROJECT_ERR_IO;
    return PROJECT_OK;
}

static char* ReadFileContents(const char* path) {
    FILE* file = NULL;
    char* buffer = NULL;
    long size = 0;
    size_t bytesRead = 0;

    if (!path) return NULL;

    file = fopen(path, "rb");
    if (!file) return NULL;

    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return NULL;
    }

    size = ftell(file);
    if (size < 0) {
        fclose(file);
        return NULL;
    }

    if (fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return NULL;
    }

    buffer = (char*)malloc((size_t)size + 1);
    if (!buffer) {
        fclose(file);
        return NULL;
    }

    bytesRead = fread(buffer, 1, (size_t)size, file);
    buffer[bytesRead] = '\0';
    fclose(file);
    return buffer;
}

int LoadProject(const char* path, struct ProjectData* project) {
    struct stat st;
    char manifestPath[PROJECT_FULL_PATH_LEN];
    char resolvedRoot[PROJECT_PATH_LEN];
    char resolvedManifest[PROJECT_PATH_LEN];
    char* content = NULL;
    cJSON* root = NULL;
    cJSON* name = NULL;
    cJSON* version = NULL;
    cJSON* levels = NULL;
    cJSON* activeLevel = NULL;
    cJSON* levelItem = NULL;
    struct ProjectData temp;
    int activeIndex = -1;
    int result = PROJECT_OK;

    if (!path || !project) return PROJECT_ERR_INVALID;

    if (stat(path, &st) != 0) return PROJECT_ERR_IO;

    if (S_ISDIR(st.st_mode)) {
        result = ResolvePath(path, resolvedRoot, sizeof(resolvedRoot));
        if (result != PROJECT_OK) return result;
        TrimTrailingSlash(resolvedRoot);

        result = BuildProjectPath(resolvedRoot, "project.json", manifestPath, sizeof(manifestPath));
        if (result != PROJECT_OK) return result;
    } else if (S_ISREG(st.st_mode)) {
        result = ResolvePath(path, resolvedManifest, sizeof(resolvedManifest));
        if (result != PROJECT_OK) return result;
        result = ExtractDirectory(resolvedManifest, resolvedRoot, sizeof(resolvedRoot));
        if (result != PROJECT_OK) return result;
        TrimTrailingSlash(resolvedRoot);
        strncpy(manifestPath, resolvedManifest, sizeof(manifestPath) - 1);
        manifestPath[sizeof(manifestPath) - 1] = '\0';
    } else {
        return PROJECT_ERR_INVALID;
    }

    content = ReadFileContents(manifestPath);
    if (!content) return PROJECT_ERR_IO;

    root = cJSON_Parse(content);
    free(content);
    if (!root) return PROJECT_ERR_PARSE;
    if (!cJSON_IsObject(root)) {
        cJSON_Delete(root);
        return PROJECT_ERR_PARSE;
    }

    name = cJSON_GetObjectItem(root, "name");
    version = cJSON_GetObjectItem(root, "version");
    levels = cJSON_GetObjectItem(root, "levels");
    activeLevel = cJSON_GetObjectItem(root, "active_level");

    if (!name || !cJSON_IsString(name)) {
        cJSON_Delete(root);
        return PROJECT_ERR_PARSE;
    }
    if (!version || !cJSON_IsNumber(version)) {
        cJSON_Delete(root);
        return PROJECT_ERR_PARSE;
    }
    if (!levels || !cJSON_IsArray(levels)) {
        cJSON_Delete(root);
        return PROJECT_ERR_PARSE;
    }
    if (version->valuedouble < 0.0) {
        cJSON_Delete(root);
        return PROJECT_ERR_INVALID;
    }
    if (strlen(name->valuestring) >= PROJECT_NAME_LEN) {
        cJSON_Delete(root);
        return PROJECT_ERR_INVALID;
    }

    InitProjectData(&temp);
    strncpy(temp.name, name->valuestring, PROJECT_NAME_LEN - 1);
    temp.name[PROJECT_NAME_LEN - 1] = '\0';
    temp.version = (int)version->valuedouble;
    strncpy(temp.root_path, resolvedRoot, PROJECT_PATH_LEN - 1);
    temp.root_path[PROJECT_PATH_LEN - 1] = '\0';

    cJSON_ArrayForEach(levelItem, levels) {
        cJSON* levelName = cJSON_GetObjectItem(levelItem, "name");
        cJSON* levelPath = cJSON_GetObjectItem(levelItem, "path");
        char fullPath[PROJECT_FULL_PATH_LEN];

        if (!levelName || !cJSON_IsString(levelName) || !levelPath || !cJSON_IsString(levelPath)) {
            cJSON_Delete(root);
            return PROJECT_ERR_PARSE;
        }

        result = AddLevelToProject(&temp, levelName->valuestring, levelPath->valuestring);
        if (result != PROJECT_OK) {
            cJSON_Delete(root);
            return result;
        }

        result = BuildProjectPath(temp.root_path, temp.levels[temp.level_count - 1].relative_path,
                                  fullPath, sizeof(fullPath));
        if (result != PROJECT_OK) {
            cJSON_Delete(root);
            return result;
        }
    }

    if (activeLevel && cJSON_IsNumber(activeLevel)) {
        activeIndex = (int)activeLevel->valuedouble;
    }

    if (activeIndex < 0 || activeIndex >= temp.level_count) {
        activeIndex = -1;
    }
    temp.active_level_index = activeIndex;

    cJSON_Delete(root);
    *project = temp;
    return PROJECT_OK;
}

int SaveProject(const struct ProjectData* project) {
    char manifestPath[PROJECT_FULL_PATH_LEN];
    char tempPath[PROJECT_FULL_PATH_LEN];
    cJSON* root = NULL;
    cJSON* levels = NULL;
    char* jsonStr = NULL;
    FILE* file = NULL;
    size_t jsonLen = 0;
    int activeIndex = -1;
    int i = 0;
    int result = PROJECT_OK;

    if (!project) return PROJECT_ERR_INVALID;
    if (project->root_path[0] == '\0') return PROJECT_ERR_INVALID;
    if (project->name[0] == '\0') return PROJECT_ERR_INVALID;
    if (project->level_count < 0 || project->level_count > MAX_PROJECT_LEVELS) return PROJECT_ERR_INVALID;
    if (project->version <= 0) return PROJECT_ERR_INVALID;

    result = BuildProjectPath(project->root_path, "project.json", manifestPath, sizeof(manifestPath));
    if (result != PROJECT_OK) return result;
    result = BuildProjectPath(project->root_path, "project.json.tmp", tempPath, sizeof(tempPath));
    if (result != PROJECT_OK) return result;

    root = cJSON_CreateObject();
    if (!root) return PROJECT_ERR_IO;

    cJSON_AddStringToObject(root, "name", project->name);
    cJSON_AddNumberToObject(root, "version", project->version);

    levels = cJSON_CreateArray();
    if (!levels) {
        cJSON_Delete(root);
        return PROJECT_ERR_IO;
    }
    cJSON_AddItemToObject(root, "levels", levels);

    for (i = 0; i < project->level_count; ++i) {
        const struct ProjectLevelEntry* entry = &project->levels[i];
        cJSON* level = NULL;

        if (entry->name[0] == '\0' || entry->relative_path[0] == '\0') {
            cJSON_Delete(root);
            return PROJECT_ERR_INVALID;
        }

        level = cJSON_CreateObject();
        if (!level) {
            cJSON_Delete(root);
            return PROJECT_ERR_IO;
        }

        cJSON_AddStringToObject(level, "name", entry->name);
        cJSON_AddStringToObject(level, "path", entry->relative_path);
        cJSON_AddItemToArray(levels, level);
    }

    activeIndex = project->active_level_index;
    if (activeIndex < 0 || activeIndex >= project->level_count) activeIndex = -1;
    cJSON_AddNumberToObject(root, "active_level", activeIndex);

    jsonStr = cJSON_Print(root);
    cJSON_Delete(root);
    if (!jsonStr) return PROJECT_ERR_IO;

    jsonLen = strlen(jsonStr);
    file = fopen(tempPath, "w");
    if (!file) {
        free(jsonStr);
        return PROJECT_ERR_IO;
    }

    if (fwrite(jsonStr, 1, jsonLen, file) != jsonLen) {
        fclose(file);
        remove(tempPath);
        free(jsonStr);
        return PROJECT_ERR_IO;
    }

    fclose(file);
    free(jsonStr);

    if (rename(tempPath, manifestPath) != 0) {
        remove(tempPath);
        return PROJECT_ERR_IO;
    }

    return PROJECT_OK;
}

int CreateNewProject(const char* name, const char* path, struct ProjectData* project) {
    struct stat st;
    char resolvedRoot[PROJECT_PATH_LEN];
    char levelsDir[PROJECT_FULL_PATH_LEN];
    char assetsDir[PROJECT_FULL_PATH_LEN];
    char levelPath[PROJECT_FULL_PATH_LEN];
    int dirEmpty = 0;
    int result = PROJECT_OK;

    if (!name || !path || !project) return PROJECT_ERR_INVALID;
    if (name[0] == '\0' || strlen(name) >= PROJECT_NAME_LEN) return PROJECT_ERR_INVALID;

    if (stat(path, &st) == 0) {
        if (!S_ISDIR(st.st_mode)) return PROJECT_ERR_INVALID;
        result = CheckDirectoryEmpty(path, &dirEmpty);
        if (result != PROJECT_OK) return result;
        if (!dirEmpty) return PROJECT_ERR_INVALID;
    } else {
        if (mkdir(path, 0755) != 0) return PROJECT_ERR_IO;
    }

    result = ResolvePath(path, resolvedRoot, sizeof(resolvedRoot));
    if (result != PROJECT_OK) return result;
    TrimTrailingSlash(resolvedRoot);

    result = BuildProjectPath(resolvedRoot, "levels", levelsDir, sizeof(levelsDir));
    if (result != PROJECT_OK) return result;
    result = EnsureDirectoryExists(levelsDir);
    if (result != PROJECT_OK) return result;

    result = BuildProjectPath(resolvedRoot, "assets", assetsDir, sizeof(assetsDir));
    if (result != PROJECT_OK) return result;
    result = EnsureDirectoryExists(assetsDir);
    if (result != PROJECT_OK) return result;

    InitProjectData(project);
    strncpy(project->name, name, PROJECT_NAME_LEN - 1);
    project->name[PROJECT_NAME_LEN - 1] = '\0';
    project->version = PROJECT_VERSION;
    strncpy(project->root_path, resolvedRoot, PROJECT_PATH_LEN - 1);
    project->root_path[PROJECT_PATH_LEN - 1] = '\0';

    result = AddLevelToProject(project, DEFAULT_LEVEL_NAME, DEFAULT_LEVEL_PATH);
    if (result != PROJECT_OK) return result;
    project->active_level_index = 0;

    result = BuildProjectPath(project->root_path, project->levels[0].relative_path, levelPath, sizeof(levelPath));
    if (result != PROJECT_OK) return result;

    struct LevelData* level = (struct LevelData*)malloc(sizeof(struct LevelData));
    if (!level) return PROJECT_ERR_IO;
    // Zero out the struct so FreeComponentArrays in InitLevelData sees NULL pointers
    memset(level, 0, sizeof(struct LevelData));

    InitLevelData(level);
    SetLevelName(level, DEFAULT_LEVEL_NAME);
    SetLevelId(level, DEFAULT_LEVEL_ID);
    if (!SaveLevel(level, levelPath)) {
        FreeComponentArrays(&level->components);
        free(level);
        return PROJECT_ERR_IO;
    }

    FreeComponentArrays(&level->components);
    free(level);

    result = SaveProject(project);
    if (result != PROJECT_OK) return result;

    return PROJECT_OK;
}
