#ifndef COREUTILS_LS_OPT_PARSER_H
#define COREUTILS_LS_OPT_PARSER_H

#include <stdbool.h>

#include "opt_conf.h"

typedef struct CmdArgsParseResult_ {
    bool parse_succeeded;
    char *err_msg;
    OptConf conf;
} CmdArgsParseResult;

CmdArgsParseResult parse_cmd_args(int argc, char **argv);

void parse_cmd_free_result(CmdArgsParseResult *parse_result);

#endif // COREUTILS_LS_OPT_PARSER_H
