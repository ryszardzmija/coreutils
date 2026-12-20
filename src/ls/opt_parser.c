#include "opt_parser.h"

#include <unistd.h>
#include <assert.h>
#include <stdbool.h>
#include <stdlib.h>

#include "opt_conf.h"

static void apply_hidden_file_display(OptConf *conf, char opt) {
    switch (opt) {
        case 'a':
            conf->hfd = HIDDEN_FILES_IGNORE_NONE;
            break;
        case 'A':
            if (conf->hfd == HIDDEN_FILES_IGNORE_ALL) {
                conf->hfd = HIDDEN_FILES_IGNORE_DOT_REFS;
            }
            break;
        default:
            assert(false && "Invalid switch argument.");
            abort();
    }
}

CmdArgsParseResult parse_cmd_args(int argc, char **argv) {
    OptConf conf = {
        .hfd = HIDDEN_FILES_IGNORE_ALL,
        .one_file_per_line = false,
    };

    const char *recognized_opts = ":aA1";
    int opt;
    while ((opt = getopt(argc, argv, recognized_opts)) != -1) {
        switch (opt) {
            case '?':
                return (CmdArgsParseResult) {
                    .status = PARSE_STATUS_FAILED_UNRECOGNIZED_OPT,
                    .failed_opt = (char) optopt,
                };
            case ':':
                return (CmdArgsParseResult) {
                    .status = PARSE_STATUS_FAILED_MISSING_REQ_ARG,
                    .failed_opt = (char) optopt,
                };
            case 'a':
            case 'A':
                apply_hidden_file_display(&conf, (char) opt);
                break;
            case '1':
                conf.one_file_per_line = true;
                break;
            default:
                assert(false && "Unhandled switch argument returned by getopt().");
                abort();
        }
    }

    const int path_ind = optind;
    // There are arc - path_ind arguments following the options.
    StrArray *paths = str_array_alloc(argc - path_ind);
    if (paths == NULL) {
        return (CmdArgsParseResult) {
            .status = PARSE_STATUS_FAILED_OOM,
        };
    }

    for (int i = path_ind; i < argc; i++) {
        str_array_push_copy(paths, argv[i]);
    }

    return (CmdArgsParseResult) {
        .status = PARSE_STATUS_SUCCEEDED,
        .parsed_input = { .conf = conf, .paths = paths },
    };
}
