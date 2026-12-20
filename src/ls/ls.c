#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dir_content.h"
#include "opt_parser.h"
#include "str_array.h"
#include "output_writer.h"

int main(int argc, char **argv) {
    // TODO: Remove dynamic memory allocation from the error message.
    // TODO: This passing of ownership needs to be simplified.
    CmdArgsParseResult parse_result = parse_cmd_args(argc, argv);
    if (!parse_result.parse_succeeded) {
        if (parse_result.err_msg) {
            fprintf(stderr, "%s\n", parse_result.err_msg);
            parse_cmd_free_result(&parse_result);
        } else {
            fprintf(stderr, "%s\n", "error: unknown error occurred");
        }
        return EXIT_FAILURE;
    }
    const OptConf conf = parse_result.conf;

    GetDirContentResult dir_content_result = get_dir_contents(&conf, ".");
    // TODO: Same as above.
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
