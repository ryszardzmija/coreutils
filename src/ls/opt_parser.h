#ifndef COREUTILS_LS_OPT_PARSER_H
#define COREUTILS_LS_OPT_PARSER_H

#include "opt_conf.h"
#include "str_array.h"

// TODO: Consider having a generic error status
// TODO: where error is reported by setting error
// TODO: code to ENOMEM.
enum ParseStatus {
    PARSE_STATUS_SUCCEEDED,
    PARSE_STATUS_ERROR_MISSING_REQ_ARG,
    PARSE_STATUS_ERROR_UNRECOGNIZED_OPT,
    PARSE_STATUS_ERROR,
};

typedef struct {
    OptConf conf;
    StrArray *paths;
} ParsedInput;

// Tagged union representing the result of command line arguments parsing.
typedef struct {
    enum ParseStatus status;

    union {
        ParsedInput parsed_input;
        char failed_opt;
        int error_code;
    };
} CmdArgsParseResult;

CmdArgsParseResult parse_cmd_args(int argc, char **argv);

#endif // COREUTILS_LS_OPT_PARSER_H
