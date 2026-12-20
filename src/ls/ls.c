#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "dir_content.h"
#include "opt_parser.h"
#include "str_array.h"
#include "output_writer.h"

int main(int argc, char **argv) {
    const CmdArgsParseResult parse_result = parse_cmd_args(argc, argv);
    OptConf conf;
    StrArray *paths;
    switch (parse_result.status) {
        case PARSE_STATUS_FAILED_UNRECOGNIZED_OPT:
            fprintf(stderr, "error: unexpected argument '-%c' found\n", parse_result.failed_opt);
            return EXIT_FAILURE;
        case PARSE_STATUS_FAILED_MISSING_REQ_ARG:
            fprintf(stderr, "error: a value is required for '-%c' but none was supplied\n", parse_result.failed_opt);
            return EXIT_FAILURE;
        case PARSE_STATUS_SUCCEEDED:
            conf = parse_result.parsed_input.conf;
            paths = parse_result.parsed_input.paths;
            break;
        case PARSE_STATUS_FAILED_OOM:
            fprintf(stderr, "%s\n", "error: out of memory");
            return EXIT_FAILURE;
        default:
            assert(false && "Invalid enum value.");
            abort();
    }

    const char *dir_path = paths->size == 0 ? "." : paths->arr[0];
    GetDirContentResult dir_content_result = get_dir_contents(&conf, dir_path);
    // TODO: Remove dynamic memory allocation from the error message.
    // TODO: This passing of ownership needs to be simplified.
    if (!dir_content_result.succeeded) {
        if (dir_content_result.err_msg) {
            fprintf(stderr, "%s\n", dir_content_result.err_msg);
            dir_contents_free_result(&dir_content_result);
        } else {
            fprintf(stderr, "%s\n", "error: unknown error occurred");
        }
        return EXIT_FAILURE;
    }

    StrArray *filenames = dir_content_result.filenames;

    str_array_lexicographic_sort(filenames);

    const WriteDirContentsResult write_result = write_dir_contents(filenames, &conf);
    if (!write_result.succeeded) {
        fprintf(stderr, "error: %s\n", strerror(write_result.error_code));
        str_array_free(filenames);
        return EXIT_FAILURE;
    }

    str_array_free(filenames);
    return EXIT_SUCCESS;
}
