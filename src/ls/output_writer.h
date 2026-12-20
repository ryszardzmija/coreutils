#ifndef COREUTILS_LS_OUTPUT_WRITER_H
#define COREUTILS_LS_OUTPUT_WRITER_H

#include "opt_conf.h"
#include "str_array.h"

typedef struct {
    bool succeeded;
    int error_code;
} WriteDirContentsResult;

// Writes the directory contents to stdout.
WriteDirContentsResult write_dir_contents(const StrArray *filenames, const OptConf *conf);

#endif // COREUTILS_LS_OUTPUT_WRITER_H
