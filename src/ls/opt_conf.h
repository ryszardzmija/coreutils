#ifndef COREUTILS_LS_OPT_CONF_H
#define COREUTILS_LS_OPT_CONF_H

#include <stdbool.h>

typedef enum HiddenFileDisplay_ {
    HIDDEN_FILES_IGNORE_ALL,       // do not display any hidden files
    HIDDEN_FILES_IGNORE_DOT_REFS,  // display all hidden files but dot refs ('.' and '..')
    HIDDEN_FILES_IGNORE_NONE,      // display all hidden files
} HiddenFileDisplay;

typedef struct OptConf_ {
    HiddenFileDisplay hfd;
    bool one_file_per_line;
} OptConf;

#endif // COREUTILS_LS_OPT_CONF_H
