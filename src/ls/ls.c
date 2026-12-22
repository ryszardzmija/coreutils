#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dir_content.h"
#include "opt_parser.h"
#include "output_writer.h"
#include "str_array.h"

int main(int argc, char **argv) {
    const CmdArgsParseResult parse_result = parse_cmd_args(argc, argv);
    OptConf conf;
    StrArray *paths;
    switch (parse_result.status) {
        case PARSE_STATUS_SUCCEEDED:
            conf = parse_result.parsed_input.conf;
            paths = parse_result.parsed_input.paths;
            break;
        case PARSE_STATUS_ERROR_UNRECOGNIZED_OPT:
            fprintf(stderr, "error: unexpected argument '-%c' found\n", parse_result.failed_opt);
            return EXIT_FAILURE;
        case PARSE_STATUS_ERROR_MISSING_REQ_ARG:
            fprintf(stderr, "error: a value is required for '-%c' but none was supplied\n", parse_result.failed_opt);
            return EXIT_FAILURE;
        case PARSE_STATUS_ERROR:
            fprintf(stderr, "error: %s\n", strerror(parse_result.error_code));
            return EXIT_FAILURE;
        default:
            assert(false && "Invalid enum value.");
            abort();
    }

    const GetDirContentResult dir_content_result = get_dir_contents(&conf, paths);
    str_array_free(paths);
    DynArray *dir_contents;
    switch (dir_content_result.status) {
        case GET_CONTENT_STATUS_SUCCEEDED:
            dir_contents = dir_content_result.dir_contents;
            break;
        case GET_CONTENT_STATUS_ERROR:
            fprintf(stderr, "error: %s\n", strerror(dir_content_result.error_code));
            return EXIT_FAILURE;
        default:
            assert(false && "Invalid enum value.");
            abort();
    }

    // Sort entries in all directories.
    for (int i = 0; i < dir_contents->size; i++) {
        const DirInfo *dir_info = dyn_array_get(dir_contents, i);
        str_array_lexicographic_sort(dir_info->filenames);
    }

    const WriteDirContentResult write_result = write_dir_content(&conf, dir_contents);
    if (write_result.status == WRITE_DIR_CONTENT_ERROR) {
        fprintf(stderr, "error: %s\n", strerror(write_result.error_code));
        dyn_array_free(dir_contents);
        return EXIT_FAILURE;
    }

    dyn_array_free(dir_contents);
    return EXIT_SUCCESS;
}
