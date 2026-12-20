#include "dir_content.h"

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static GetDirContentResult get_dir_stream_open_failure_result(const char *path) {
    GetDirContentResult result = { .succeeded = false, .err_msg = NULL, .filenames = NULL };

    const char *fmt_str = "error: could not open directory %s";
    // Take into account the fact that %s is replaced by path in the format string in the calculation.
    char *err_msg = malloc(strlen(path) + strlen(fmt_str) - 1);
    if (err_msg == NULL) {
        return result;
    }

    sprintf(err_msg, fmt_str, path);
    result.err_msg = err_msg;

    return result;
}

static GetDirContentResult get_oom_result() {
    GetDirContentResult result = { .succeeded = false, .err_msg = NULL, .filenames = NULL };

    // Make sure that the error message is dynamically allocated such that
    // it can be released using free().
    const char *err_msg_content = "error: out of memory";
    char *err_msg = malloc(strlen(err_msg_content) + 1);
    if (err_msg == NULL) {
        return result;
    }

    strcpy(err_msg, err_msg_content);
    result.err_msg = err_msg;

    return result;
}

static GetDirContentResult get_dir_stream_read_failure_result(int error) {
    GetDirContentResult result = { .succeeded = false, .err_msg = NULL, .filenames = NULL };
    char *err_msg_content;
    if (error == EBADF) {
        err_msg_content = "error: invalid directory stream descriptor";
    } else {
        err_msg_content = "error: unknown error";
    }

    char *err_msg = malloc(strlen(err_msg_content) + 1);
    if (err_msg == NULL) {
        return result;
    }

    strcpy(err_msg, err_msg_content);
    result.err_msg = err_msg;

    return result;
}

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

GetDirContentResult get_dir_contents(const OptConf *conf, const char *path) {
    DIR *dir_stream = opendir(path);
    if (dir_stream == NULL) {
        return get_dir_stream_open_failure_result(path);
    }

    StrArray *filename_arr = str_array_alloc(1);
    if (filename_arr == NULL) {
        closedir(dir_stream);
        return get_oom_result();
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

        if (str_array_push_copy(filename_arr, entry->d_name)) {
            closedir(dir_stream);
            str_array_free(filename_arr);
            return get_oom_result();
        }
    }

    if (errno) {
        const int error = errno;
        closedir(dir_stream);
        str_array_free(filename_arr);
        return get_dir_stream_read_failure_result(error);
    }

    // Best-effort closure of the directory stream.
    closedir(dir_stream);

    return (GetDirContentResult) { .succeeded = true, .err_msg = NULL, .filenames = filename_arr };
}

void dir_contents_free_result(GetDirContentResult *content_result) {
    if (content_result) {
        if (content_result->err_msg) {
            free(content_result->err_msg);
            content_result->err_msg = NULL;
        }
    }
}
