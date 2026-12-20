#include "opt_parser.h"

#include "opt_conf.h"

#include <unistd.h>
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
            assert(false && "Unknown option for hidden file display modification.");
    }
}

static void apply_failure_with_error_message(CmdArgsParseResult *parse_result, const char *fmt_str) {
    parse_result->parse_succeeded = false;

    char *err_msg = malloc(strlen(fmt_str) + 2);  // Handle null and option character.
    if (err_msg == NULL) {
        // Mark err_msg as missing such that deallocation logic
        // can disambiguate this case.
        parse_result->err_msg = NULL;
        return;
    }

    sprintf(err_msg, fmt_str, (char) optopt);
    parse_result->err_msg = err_msg;
}

static void apply_unrecognized_option(CmdArgsParseResult *parse_result) {
    apply_failure_with_error_message(parse_result, "error: unexpected argument '-%c' found");
}

static void apply_missing_required_arg(CmdArgsParseResult *parse_result) {
    apply_failure_with_error_message(parse_result, "error: a value is required for '-%c' but none was supplied");
}

CmdArgsParseResult parse_cmd_args(int argc, char **argv) {
    CmdArgsParseResult result = {
        .parse_succeeded = true,
        .err_msg = NULL,
        .conf = { .hfd = HIDDEN_FILES_IGNORE_ALL, .one_file_per_line = false, }
    };

    const char *recognized_opts = ":aA1";
    int opt;
    bool finished = false;
    while (!finished && (opt = getopt(argc, argv, recognized_opts)) != -1) {
        switch (opt) {
            case '?':
                apply_unrecognized_option(&result);
                finished = true;
                break;
            case ':':
                apply_missing_required_arg(&result);
                finished = true;
                break;
            case 'a':
            case 'A':
                apply_hidden_file_display(&result.conf, (char) opt);
                break;
            case '1':
                result.conf.one_file_per_line = true;
                break;
            default:
                assert(false && "Unhandled getopt() return value.");
        }
    }

    return result;
}

void parse_cmd_free_result(CmdArgsParseResult *parse_result) {
    if (parse_result->err_msg) {
        free(parse_result->err_msg);
        parse_result->err_msg = NULL;
    }
}
