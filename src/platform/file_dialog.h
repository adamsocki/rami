#ifndef FILE_DIALOG_H
#define FILE_DIALOG_H

#ifdef __cplusplus
extern "C" {
#endif

// Returns 1 on success (path selected), 0 on cancel/failure
// out_path: buffer to receive the selected file path
// max_len: size of out_path buffer (typically 256)
int ShowOpenFileDialog(char* out_path, int max_len,
                       const char* filter_desc,
                       const char** extensions, int ext_count);

int ShowOpenDirectoryDialog(char* out_path, int max_len,
                            const char* title);

int ShowSaveFileDialog(char* out_path, int max_len,
                       const char* default_name,
                       const char* filter_desc);

// Returns 1 for Yes/OK, 0 for No/Cancel
int ShowConfirmDialog(const char* title, const char* message);

#ifdef __cplusplus
}
#endif

#endif // FILE_DIALOG_H
