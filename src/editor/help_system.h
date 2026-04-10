#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#define HELP_TOPIC_ID_LEN  64
#define HELP_MAX_SHORTCUTS 12

struct HelpShortcut {
    const char* keys;
    const char* description;
};

struct HelpTopic {
    const char* topic_id;
    const char* title;
    const char* body;
    struct HelpShortcut shortcuts[HELP_MAX_SHORTCUTS];
    int shortcut_count;
    const char* doc_ref;
};

struct HelpSystemState {
    char open_topic_id[HELP_TOPIC_ID_LEN];
    int  modal_open_requested;
};

void InitHelpSystem(void);
void HelpButton(const char* topic_id);
void OpenHelpTopic(const char* topic_id);
void RenderHelpModal(void);
const struct HelpTopic* FindHelpTopic(const char* topic_id);

#ifdef __cplusplus
}
#endif
