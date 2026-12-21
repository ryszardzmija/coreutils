#ifndef COREUTILS_LS_DIR_CONTENT_H
#define COREUTILS_LS_DIR_CONTENT_H

#include "str_array.h"
#include "dyn_array.h"
#include "opt_conf.h"

enum GetContentStatus {
    GET_CONTENT_STATUS_SUCCEEDED,
    GET_CONTENT_STATUS_ERROR,
};

typedef struct {
    const char *dir_path;
    StrArray *filenames;
} DirInfo;

typedef struct {
    enum GetContentStatus status;

    union {
        // Stores DirInfo elements in a dynamic array
        // with a set cleanup callback.
        DynArray *dir_contents;
        int error_code;
    };
} GetDirContentResult;

// Retrieve contents of the directories given in the paths according to the conf
// configuration. On success contents of directories, on failure error information.
GetDirContentResult get_dir_contents(const OptConf *conf, const StrArray *paths);

#endif // COREUTILS_LS_DIR_CONTENT_H
