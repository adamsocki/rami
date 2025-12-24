#import <Cocoa/Cocoa.h>
#include "file_dialog.h"
#include <string.h>

int ShowOpenFileDialog(char* out_path, int max_len,
                       const char* filter_desc,
                       const char** extensions, int ext_count) {
    @autoreleasepool {
        NSOpenPanel* panel = [NSOpenPanel openPanel];
        [panel setCanChooseFiles:YES];
        [panel setCanChooseDirectories:NO];
        [panel setAllowsMultipleSelection:NO];

        if (filter_desc) {
            [panel setMessage:[NSString stringWithUTF8String:filter_desc]];
        }

        if (ext_count > 0 && extensions) {
            NSMutableArray* types = [NSMutableArray arrayWithCapacity:ext_count];
            for (int i = 0; i < ext_count; i++) {
                [types addObject:[NSString stringWithUTF8String:extensions[i]]];
            }
            [panel setAllowedFileTypes:types];
        }

        if ([panel runModal] == NSModalResponseOK) {
            NSURL* url = [[panel URLs] firstObject];
            const char* path = [[url path] UTF8String];
            strncpy(out_path, path, max_len - 1);
            out_path[max_len - 1] = '\0';
            return 1;
        }
    }
    return 0;
}

int ShowOpenDirectoryDialog(char* out_path, int max_len,
                            const char* title) {
    @autoreleasepool {
        NSOpenPanel* panel = [NSOpenPanel openPanel];
        [panel setCanChooseFiles:NO];
        [panel setCanChooseDirectories:YES];
        [panel setAllowsMultipleSelection:NO];
        [panel setCanCreateDirectories:YES];

        if (title) {
            [panel setMessage:[NSString stringWithUTF8String:title]];
        }

        if ([panel runModal] == NSModalResponseOK) {
            NSURL* url = [[panel URLs] firstObject];
            const char* path = [[url path] UTF8String];
            strncpy(out_path, path, max_len - 1);
            out_path[max_len - 1] = '\0';
            return 1;
        }
    }
    return 0;
}

int ShowSaveFileDialog(char* out_path, int max_len,
                       const char* default_name,
                       const char* filter_desc) {
    @autoreleasepool {
        NSSavePanel* panel = [NSSavePanel savePanel];

        if (default_name) {
            [panel setNameFieldStringValue:[NSString stringWithUTF8String:default_name]];
        }

        if (filter_desc) {
            [panel setMessage:[NSString stringWithUTF8String:filter_desc]];
        }

        [panel setAllowedFileTypes:@[@"json"]];
        [panel setAllowsOtherFileTypes:NO];

        if ([panel runModal] == NSModalResponseOK) {
            NSURL* url = [panel URL];
            const char* path = [[url path] UTF8String];
            strncpy(out_path, path, max_len - 1);
            out_path[max_len - 1] = '\0';
            return 1;
        }
    }
    return 0;
}

int ShowConfirmDialog(const char* title, const char* message) {
    @autoreleasepool {
        NSAlert* alert = [[NSAlert alloc] init];
        [alert setMessageText:[NSString stringWithUTF8String:title]];
        [alert setInformativeText:[NSString stringWithUTF8String:message]];
        [alert addButtonWithTitle:@"Discard"];
        [alert addButtonWithTitle:@"Cancel"];
        [alert setAlertStyle:NSAlertStyleWarning];

        return ([alert runModal] == NSAlertFirstButtonReturn) ? 1 : 0;
    }
}
