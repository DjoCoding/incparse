#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32
#   include <windows.h>
#endif

char *fcontent(char *filepath) {

#ifdef LINUX
   
    FILE *file = fopen(filepath, "r");
    if(file == NULL) {
        perror("fopen failed");
        return NULL;
    }

    if(fseek(file, 0, SEEK_END) < 0) {
        fclose(file);
        perror("fseek failed");
        return NULL;
    }

    long int size = ftell(file);
    if(size < 0) {
        fclose(file);
        perror("ftell failed");
        return NULL;
    }
    size_t len = (size_t)size;

    if(fseek(file, 0, SEEK_SET) < 0) {
        fclose(file);
        perror("fseek failed");
        return NULL;
    }

    char *content = malloc(sizeof(char) * (len + 1));
    if(content == NULL) {
        fclose(file);
        perror("malloc failed");
        return NULL;
    }
    content[len] = 0;
    
    size_t n = fread(content, sizeof(char) * len, 1, file);
    if(n < 1) {
        fclose(file);
        free(content);
        perror("fread failed");
        return NULL;
    }

    fclose(file);
    return content;

#elifdef _WIN32

    HANDLE file = CreateFileA(
        filepath,
        GENERIC_READ,
        FILE_SHARE_READ,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (file == INVALID_HANDLE_VALUE) {
        printf("Failed to open file\n");
        return NULL;
    }

    DWORD size = GetFileSize(file, NULL);

    char *buffer = malloc(size + 1);
    if (!buffer) {
        CloseHandle(file);
        return NULL;
    }

    DWORD bytesRead;
    if (!ReadFile(file, buffer, size, &bytesRead, NULL)) {
        printf("Failed to read file\n");
        free(buffer);
        CloseHandle(file);
        return NULL;
    }

    buffer[bytesRead] = '\0';

    CloseHandle(file);
    return buffer;

#endif
}
