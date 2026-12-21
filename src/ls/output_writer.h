#ifndef COREUTILS_LS_OUTPUT_WRITER_H
#define COREUTILS_LS_OUTPUT_WRITER_H

#include "opt_conf.h"
#include "dyn_array.h"

enum WriteDirContentStatus {
    WRITE_DIR_CONTENT_SUCCEEDED,
    WRITE_DIR_CONTENT_ERROR,
};

typedef struct {
    enum WriteDirContentStatus status;
    int error_code;
} WriteDirContentResult;

// Write the contents of provided directories to stdout.
WriteDirContentResult write_dir_content(const OptConf *conf, const DynArray *dirs);

#endif // COREUTILS_LS_OUTPUT_WRITER_H
