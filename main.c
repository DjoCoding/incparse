#include "fcontent.c"
#include "parsing.c"

char *FILENAME = "file.txt";

#ifdef LINUX

#include <sys/inotify.h>
#include <unistd.h>
#include <stdio.h>
#include <limits.h>
#include <string.h>

int main() {
    char *content = fcontent(FILENAME);
    if(content == NULL) return 1;

    TokenList old_tokens = lex(sv_from_cstr(content));
    if(haserror()) {
        fprintf(stderr, "%s\n", geterror());
        free(content);
        return 1;
    }
    free(content);

    Expression *old = NULL;

    if(old_tokens.len != 0) {
        old = parse(old_tokens, 0, old_tokens.len);
        if(haserror()) {
            fprintf(stderr, "%s\n", geterror());
            arrfree(old_tokens);
            return 1;
        }

        number value = expr_eval(old);
        printf("value=%.2f\n", value);
    }

    int fd = inotify_init();
    if (fd < 0) {
        perror("inotify_init");
        return 1;
    }

    int wd = inotify_add_watch(fd, FILENAME,
        IN_MODIFY | IN_CLOSE_WRITE | IN_MOVE_SELF | IN_DELETE_SELF);

    if (wd < 0) {
        perror("inotify_add_watch");
        return 1;
    }

    printf("Watching file.txt...\n");

    char buffer[4096];

    while (1) {
        int length = read(fd, buffer, sizeof(buffer));
        if (length < 0) {
            perror("read");
            return 1;
        }

        int i = 0;
        while (i < length) {
            struct inotify_event *event =
                (struct inotify_event *)&buffer[i];

            if (event->mask & (IN_MODIFY | IN_CLOSE_WRITE)) {

                usleep(50000); // 🔥 50ms (same as Sleep)

                char *new_content = NULL;

                // 🔁 retry logic (same as Windows)
                for (int j = 0; j < 5; j++) {
                    new_content = fcontent(FILENAME);
                    if (new_content) break;
                    usleep(10000);
                }

                if (new_content == NULL) {
                    i += sizeof(struct inotify_event) + event->len;
                    continue;
                }

                printf("new_content: %s\n", new_content);

                clearerror();

                TokenList new_tokens = lex(sv_from_cstr(new_content));
                if(haserror() || new_tokens.len == 0) {
                    fprintf(stderr, "%s\n", geterror());
                    free(new_content);
                    i += sizeof(struct inotify_event) + event->len;
                    continue;
                }
                free(new_content);

                size_t start = 0;
                size_t end   = 0;

                tokens_diff(old_tokens, new_tokens, &start, &end);
                tokens_find_safe_boundaries(new_tokens, &start, &end);

                Expression *new_part = parse(new_tokens, start, end);
                if(haserror()) {
                    fprintf(stderr, "%s\n", geterror());
                    arrfree(new_tokens);
                    i += sizeof(struct inotify_event) + event->len;
                    continue;
                }

                Expression *new = expr_find_range_and_replace(old, new_part, start, end);

                if(old_tokens.size != 0) {
                    arrfree(old_tokens);
                }

                old_tokens = new_tokens;
                old = new;

                number value = expr_eval(old);
                printf("value=%.2f\n", value);
            }

            // 🔥 file replaced → re-watch (CRITICAL)
            if (event->mask & (IN_MOVE_SELF | IN_DELETE_SELF)) {
                printf("file replaced, re-watching...\n");

                inotify_rm_watch(fd, wd);
                wd = inotify_add_watch(fd, FILENAME,
                    IN_MODIFY | IN_CLOSE_WRITE | IN_MOVE_SELF | IN_DELETE_SELF);
            }

            i += sizeof(struct inotify_event) + event->len;
        }
    }

    close(fd);
    if(old != NULL) expr_free(old);

    return 0;
}

#elif defined(_WIN32)

#include <windows.h>
#include <stdio.h>

int main() {
    char *content = fcontent(FILENAME);
    if(content == NULL) return 1;

    TokenList old_tokens = lex(sv_from_cstr(content));
    if(haserror()) {
        fprintf(stderr, "%s\n", geterror());
        free(content);
        return 1;
    }
    free(content);


    Expression *old = NULL;

    if(old_tokens.len != 0) {
        old = parse(old_tokens, 0, old_tokens.len);
        if(haserror()) {
            fprintf(stderr, "%s\n", geterror());
            arrfree(old_tokens);
            return 1;
        }

        number value = expr_eval(old);
        printf("value=%.2f\n", value);
    }

    HANDLE dir = CreateFileA(
        ".",                              // directory
        FILE_LIST_DIRECTORY,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL,
        OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS,
        NULL
    );

    if (dir == INVALID_HANDLE_VALUE) {
        printf("Failed to open directory\n");
        return 1;
    }

    char buffer[1024];
    DWORD bytesReturned;

    printf("Watching file.txt...\n");

    while (1) {
        if (ReadDirectoryChangesW(
                dir,
                buffer,
                sizeof(buffer),
                FALSE, // no subdirectories
                FILE_NOTIFY_CHANGE_LAST_WRITE,
                &bytesReturned,
                NULL,
                NULL
            )) {

            FILE_NOTIFY_INFORMATION *info = (FILE_NOTIFY_INFORMATION*)buffer;

            do {
                // convert filename (wide char → normal)
                char filename[MAX_PATH];
                int len = WideCharToMultiByte(
                    CP_UTF8,
                    0,
                    info->FileName,
                    info->FileNameLength / sizeof(WCHAR),
                    filename,
                    MAX_PATH,
                    NULL,
                    NULL
                );
                filename[len] = '\0';

                if (strcmp(filename, FILENAME) == 0) {
                    Sleep(50); // 50 ms

                    char *new_content = fcontent(FILENAME);
                    printf("new_content: %s\n", new_content);
                    if(new_content == NULL) break;

                    clearerror();

                    TokenList new_tokens = lex(sv_from_cstr(new_content));
                    if(haserror() || new_tokens.len == 0) {
                        fprintf(stderr, "%s\n", geterror());
                        free(new_content);
                        break;
                    }
                    free(new_content);

                    size_t start = 0;
                    size_t end   = 0;

                    tokens_diff(old_tokens, new_tokens, &start, &end);
                    tokens_find_safe_boundaries(new_tokens, &start, &end);
                    
                    Expression *new_part = parse(new_tokens, start, end);
                    if(haserror()) {
                        fprintf(stderr, "%s\n", geterror());
                        arrfree(new_tokens);
                        break;
                    }

                    Expression *new = expr_find_range_and_replace(old, new_part, start, end);
                    
                    if(old_tokens.size != 0) {
                        arrfree(old_tokens);
                    }

                    old_tokens = new_tokens;
                    
                    old = new;

                    number value = expr_eval(old);
                    printf("value=%.2f\n", value);

                    break;
                }

                if (info->NextEntryOffset == 0)
                    break;

                info = (FILE_NOTIFY_INFORMATION*)((char*)info + info->NextEntryOffset);

            } while (1);
        }
    }

    CloseHandle(dir);
    if(old != NULL) expr_free(old);

    return 0;
}

#endif

