#define GL_SILENCE_DEPRECATION
#include <stddef.h>
#include <string.h>

#include "project_data.h"

static int NormalizeRelativePath(const char* input, char* output, size_t outputSize) {
    size_t outLen = 0;
    size_t segmentLen = 0;
    char segment[PROJECT_PATH_LEN];
    size_t i = 0;

    if (!input || !output || outputSize == 0) return PROJECT_ERR_INVALID;
    if (input[0] == '\0') return PROJECT_ERR_INVALID;
    if (input[0] == '/') return PROJECT_ERR_INVALID;

    for (i = 0; ; ++i) {
        char c = input[i];
        if (c == '\\') {
            return PROJECT_ERR_INVALID;
        }

        if (c == '/' || c == '\0') {
            if (segmentLen > 0) {
                segment[segmentLen] = '\0';
                if (strcmp(segment, ".") == 0) {
                    // Skip current directory segments.
                } else if (strcmp(segment, "..") == 0) {
                    return PROJECT_ERR_INVALID;
                } else {
                    size_t needed = segmentLen + (outLen > 0 ? 1 : 0);
                    if (outLen + needed >= outputSize) return PROJECT_ERR_INVALID;
                    if (outLen > 0) {
                        output[outLen++] = '/';
                    }
                    memcpy(output + outLen, segment, segmentLen);
                    outLen += segmentLen;
                }
                segmentLen = 0;
            }

            if (c == '\0') break;
            continue;
        }

        if (segmentLen + 1 >= sizeof(segment)) return PROJECT_ERR_INVALID;
        segment[segmentLen++] = c;
    }

    if (outLen == 0) {
        output[0] = '\0';
        return PROJECT_ERR_INVALID;
    }

    output[outLen] = '\0';
    return PROJECT_OK;
}

void InitProjectData(struct ProjectData* project) {
    if (!project) return;

    memset(project, 0, sizeof(struct ProjectData));
    strncpy(project->name, "Untitled Project", PROJECT_NAME_LEN - 1);
    project->name[PROJECT_NAME_LEN - 1] = '\0';
    project->version = PROJECT_VERSION;
    project->active_level_index = -1;
}

void ClearProjectData(struct ProjectData* project) {
    if (!project) return;

    memset(project, 0, sizeof(struct ProjectData));
    project->active_level_index = -1;
}

int AddLevelToProject(struct ProjectData* project, const char* name, const char* relative_path) {
    char normalizedPath[PROJECT_PATH_LEN];
    int result = PROJECT_OK;
    int i = 0;
    struct ProjectLevelEntry* entry = NULL;

    if (!project || !name || !relative_path) return PROJECT_ERR_INVALID;
    if (project->level_count < 0 || project->level_count > MAX_PROJECT_LEVELS) return PROJECT_ERR_INVALID;
    if (project->level_count >= MAX_PROJECT_LEVELS) return PROJECT_ERR_FULL;
    if (name[0] == '\0') return PROJECT_ERR_INVALID;
    if (strlen(name) >= PROJECT_NAME_LEN) return PROJECT_ERR_INVALID;

    result = NormalizeRelativePath(relative_path, normalizedPath, sizeof(normalizedPath));
    if (result != PROJECT_OK) return result;

    for (i = 0; i < project->level_count; ++i) {
        if (strcmp(project->levels[i].relative_path, normalizedPath) == 0) {
            return PROJECT_ERR_DUPLICATE;
        }
    }

    entry = &project->levels[project->level_count];
    strncpy(entry->name, name, PROJECT_NAME_LEN - 1);
    entry->name[PROJECT_NAME_LEN - 1] = '\0';
    strncpy(entry->relative_path, normalizedPath, PROJECT_PATH_LEN - 1);
    entry->relative_path[PROJECT_PATH_LEN - 1] = '\0';
    project->level_count++;

    return PROJECT_OK;
}
