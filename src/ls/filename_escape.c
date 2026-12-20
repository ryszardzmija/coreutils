#include "filename_escape.h"

#include <ctype.h>
#include <stdlib.h>
#include <stdbool.h>
#include <assert.h>
#include <string.h>

static bool contains_whitespace(const char *str) {
    while (*str != '\0') {
        // cast to unsigned char to make sure the input is nonnegative
        if (isspace((unsigned char) *str)) {
            return true;
        }
        str++;
    }

    return false;
}

// TODO: We need more sophisticated handling of various contents of filenames
// TODO: as they could contain any bytes except for 00H and 2FH.
char *get_escaped_filename(const char *filename) {
    assert(filename);
    const size_t filename_len = strlen(filename);

    if (contains_whitespace(filename)) {
        char *escaped_filename = malloc(filename_len + 3);
        if (escaped_filename == NULL) {
            return NULL;
        }
        escaped_filename[0] = '\'';
        memcpy(escaped_filename + 1, filename, filename_len);
        escaped_filename[filename_len + 1] = '\'';
        escaped_filename[filename_len + 2] = '\0';
        return escaped_filename;
    }

    char *escaped_filename = malloc(filename_len + 1);
    if (escaped_filename == NULL) {
        return NULL;
    }

    strcpy(escaped_filename, filename);
    return escaped_filename;
}
