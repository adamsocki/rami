#ifndef PROJECT_DATA_H
#define PROJECT_DATA_H

#include <limits.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef PATH_MAX
#define PATH_MAX 1024
#endif

#define PROJECT_NAME_LEN 64
#define PROJECT_PATH_LEN PATH_MAX
#define PROJECT_FULL_PATH_LEN (PROJECT_PATH_LEN * 2 + 2)
#define MAX_PROJECT_LEVELS 64

#define PROJECT_OK 0
#define PROJECT_ERR_INVALID -1
#define PROJECT_ERR_FULL -2
#define PROJECT_ERR_DUPLICATE -3
#define PROJECT_ERR_IO -4
#define PROJECT_ERR_PARSE -5

#define PROJECT_VERSION 1

struct ProjectLevelEntry {
    char name[PROJECT_NAME_LEN];
    char relative_path[PROJECT_PATH_LEN];
};

struct ProjectData {
    char name[PROJECT_NAME_LEN];
    int version;

    // Project root directory (absolute, resolved with realpath, no trailing slash)
    char root_path[PROJECT_PATH_LEN];

    // List of levels in the project
    struct ProjectLevelEntry levels[MAX_PROJECT_LEVELS];
    int level_count;

    // Currently active level index (-1 if none)
    int active_level_index;
};

void InitProjectData(struct ProjectData* project);
void ClearProjectData(struct ProjectData* project);
int AddLevelToProject(struct ProjectData* project, const char* name, const char* relative_path);

#ifdef __cplusplus
}
#endif

#endif // PROJECT_DATA_H
