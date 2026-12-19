#include "utils.h"
#include <stdlib.h>
#include <errno.h>
#include <stddef.h>
#include <stdint.h>

ptrdiff_t portable_getline(char **lineptr, size_t *n, FILE *stream) {
    if (!lineptr || !n || !stream) {
        errno = EINVAL;
        return -1;
    }

    int c = fgetc(stream);
    if (c == EOF) return -1;

    if (*lineptr == NULL || *n == 0) {
        size_t init_size = (*n > 0) ? *n : 128;
        char *new_ptr = realloc(*lineptr, init_size);
        if (!new_ptr) return -1;
        *lineptr = new_ptr;
        *n = init_size;
    }

    size_t pos = 0;
    while (c != EOF) {
        if (pos + 1 >= *n) {
            if (*n > SIZE_MAX / 2) {
                errno = EOVERFLOW;
                return -1;
            }
            size_t new_size = (*n == 0) ? 128 : *n * 2;
            char *new_ptr = realloc(*lineptr, new_size);
            if (!new_ptr) return -1;
            *n = new_size;
            *lineptr = new_ptr;
        }

        if (pos >= (size_t)PTRDIFF_MAX) {
            errno = EOVERFLOW;
            return -1;
        }

        (*lineptr)[pos++] = (char)c;
        if (c == '\n') break;
        c = fgetc(stream);
    }

    (*lineptr)[pos] = '\0';
    return (ptrdiff_t)pos;
}