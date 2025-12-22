#ifndef PROJECT_MANAGER_H
#define PROJECT_MANAGER_H

#include "project_data.h"

#ifdef __cplusplus
extern "C" {
#endif

int LoadProject(const char* path, struct ProjectData* project);
int SaveProject(const struct ProjectData* project);
int CreateNewProject(const char* name, const char* path, struct ProjectData* project);

#ifdef __cplusplus
}
#endif

#endif // PROJECT_MANAGER_H
