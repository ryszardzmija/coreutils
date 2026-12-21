#include "dir_content.h"

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Checks whether a string is a dot ref ('.' or '..') under
// the assumption that it has at least one non-null character,
// and it begins with a dot.
static bool is_dot_ref(const char *str) {
    const size_t size = strlen(str);
    if (size > 2) {
        return false;
    }

    if (size == 2) {
        return str[1] == '.';
    }

    if (size == 1) {
        return true;
    }

    return false;
}

static void free_dir_info(void *p) {
    DirInfo *dir_info = p;
    free((void *) dir_info->dir_path);
    str_array_free(dir_info->filenames);
}

enum ReadEntriesStatus {
    READ_ENTRIES_SUCCEEDED,
    READ_ENTRIES_ERROR,
};

typedef struct {
    enum ReadEntriesStatus status;

    union {
        DirInfo entries;
        int error_code;
    };
} ReadEntriesResult;

static ReadEntriesResult read_entries(const OptConf *conf, const char *path) {
    DIR *dir_stream = opendir(path);
    if (dir_stream == NULL) {
        return (ReadEntriesResult) { .status = READ_ENTRIES_ERROR, .error_code = ENOMEM };
    }

    StrArray *filenames = str_array_alloc(1);
    if (filenames == NULL) {
        closedir(dir_stream);
        return (ReadEntriesResult) { .status = READ_ENTRIES_ERROR, .error_code = ENOMEM };
    }

    errno = 0;  // Set errno to zero to distinguish between end-of-stream and failure.
    struct dirent *entry;
    while ((entry = readdir(dir_stream)) != NULL) {
        if (entry->d_name[0] == '.') {
            if (conf->hfd == HIDDEN_FILES_IGNORE_ALL) {
                continue;
            }
            if (conf->hfd == HIDDEN_FILES_IGNORE_DOT_REFS) {
                if (is_dot_ref(entry->d_name)) {
                    continue;
                }
            }
        }

        if (str_array_push_copy(filenames, entry->d_name)) {
            closedir(dir_stream);
            str_array_free(filenames);
            return (ReadEntriesResult) { .status = READ_ENTRIES_ERROR, .error_code = ENOMEM };
        }
    }

    if (errno) {
        const int error_code = errno;
        closedir(dir_stream);
        str_array_free(filenames);
        return (ReadEntriesResult) { .status = READ_ENTRIES_ERROR, .error_code = error_code };
    }

    // Ignore return value, because regardless we are
    // returning the successful result.
    closedir(dir_stream);

    // Decouple dependence on knowing the lifetime of the string passed as an argument.
    char *path_cpy = malloc(strlen(path) + 1);
    if (path_cpy == NULL) {
        str_array_free(filenames);
        return (ReadEntriesResult) { .status = READ_ENTRIES_ERROR, .error_code = ENOMEM };
    }
    strcpy(path_cpy, path);

    return (ReadEntriesResult) { .status = READ_ENTRIES_SUCCEEDED, .entries = { .dir_path = path_cpy, .filenames = filenames} };
}

GetDirContentResult get_dir_contents(const OptConf *conf, const StrArray *paths) {
    assert(conf);
    assert(paths);

    DynArray *dir_contents = dyn_array_alloc(paths->size, sizeof(DirInfo));
    if (dir_contents == NULL) {
        return (GetDirContentResult) { .status = GET_CONTENT_STATUS_ERROR, .error_code = ENOMEM };
    }
    dyn_array_set_free_callback(dir_contents, free_dir_info);

    if (paths->size == 0) {
        const ReadEntriesResult res = read_entries(conf, ".");
        switch (res.status) {
            case READ_ENTRIES_SUCCEEDED:
                if (dyn_array_push(dir_contents, &res.entries)) {
                    dyn_array_free(dir_contents);
                    return (GetDirContentResult) {
                        .status = GET_CONTENT_STATUS_ERROR,
                        .error_code = ENOMEM,
                    };
                }
                return (GetDirContentResult) {
                    .status = GET_CONTENT_STATUS_SUCCEEDED,
                    .dir_contents = dir_contents,
                };
            case READ_ENTRIES_ERROR:
                dyn_array_free(dir_contents);
                return (GetDirContentResult) {
                    .status = GET_CONTENT_STATUS_ERROR,
                    .error_code = res.error_code,
                };
            default:
                assert(false && "Invalid enum value.");
                abort();
        }
    }

    for (int i = 0; i < paths->size; i++) {
        ReadEntriesResult res = read_entries(conf, paths->arr[i]);
        switch (res.status) {
            case READ_ENTRIES_SUCCEEDED:
                if (dyn_array_push(dir_contents, &res.entries)) {
                    dyn_array_free(dir_contents);
                    return (GetDirContentResult) {
                        .status = GET_CONTENT_STATUS_ERROR,
                        .error_code = ENOMEM,
                    };
                }
                break;
            case READ_ENTRIES_ERROR:
                dyn_array_free(dir_contents);
                return (GetDirContentResult) {
                    .status = GET_CONTENT_STATUS_ERROR,
                    .error_code = res.error_code,
                };
            default:
                assert(false && "Invalid enum value.");
                abort();
        }
    }

    return (GetDirContentResult) { .status = GET_CONTENT_STATUS_SUCCEEDED, .dir_contents = dir_contents };
}
