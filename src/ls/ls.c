#include <stdio.h>
#include <stdlib.h>

#include "dir_content.h"
#include "opt_parser.h"
#include "str_array.h"

int main(int argc, char **argv) {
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
    OptConf conf = parse_result.conf;
    // not strictly necessary, but good contract to make sure to logically free the result
    parse_cmd_free_result(&parse_result);

    GetDirContentResult dir_content_result = get_dir_contents(&conf, ".");
    if (!dir_content_result.succeeded) {
        if (dir_content_result.err_msg) {
            fprintf(stderr, "%s\n", dir_content_result.err_msg);
            dir_contents_free_result(&dir_content_result);
        } else {
            fprintf(stderr, "%s\n", "error: unknown error occurred");
        }
        return EXIT_FAILURE;
    }

    StrArray *file_names = dir_content_result.file_names;

    str_array_lexicographic_sort(file_names);

    for (int i = 0; i < file_names->size; i++) {
        printf("%s  ", file_names->arr[i]);
    }

    printf("%c", '\n');

    // TODO: Find a better way to manage the lifetime of memory storing
    // TODO: the directory contents.
    // Release strings allocated for file names.
    for (int i = 0; i < file_names->size; i++) {
        free((void *) file_names->arr[i]);
    }

    str_array_free(file_names);
    return EXIT_SUCCESS;;
}
