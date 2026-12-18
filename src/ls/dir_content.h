#ifndef COREUTILS_LS_DIR_CONTENT_H
#define COREUTILS_LS_DIR_CONTENT_H

#include "str_array.h"
#include "opt_conf.h"

#include <stdbool.h>

typedef struct GetDirContentResult_ {
    bool succeeded;        // Whether retrieval of directory contents succeeded.
    char *err_msg;         // Dynamically allocated string containing the error message.
    StrArray *file_names;  // Names of files in the directory.
} GetDirContentResult;

// Caller should take ownership of the pointer to the directory contents data
// since it is not released by the free_dir_contents_result() function. If succeed
// is false it is guaranteed that pointer to directory contents is NULL.
GetDirContentResult get_dir_contents(const OptConf *conf, const char *path);

// Releases error message stored in GetDirContentResult.
void dir_contents_free_result(GetDirContentResult *content_result);

#endif // COREUTILS_LS_DIR_CONTENT_H
