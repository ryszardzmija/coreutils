#include "output_writer.h"

#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <stdlib.h>
#include <unistd.h>

#include "filename_escape.h"
#include "str_array.h"
#include "dir_content.h"

#define SINGLE_ROW_SPACING   2  // spacing between file names in single row terminal output
#define MULTIPLE_ROW_SPACING 2  // trailing spacing in columns in multi row terminal output

enum TTYCheckStatus {
    TTY_CHECK_IS_TTY,
    TTY_CHECK_IS_NOT_TTY,
    TTY_CHECK_ERROR,
};

typedef struct {
    enum TTYCheckStatus status;
    int error_code;
} TTYCheckResult;

// Checks whether file descriptor given by STDOUT_FILENO is a terminal.
static TTYCheckResult check_stdout_tty(void) {
    const int res = isatty(STDOUT_FILENO);
    if (res == 1) {
        return (TTYCheckResult) { .status = TTY_CHECK_IS_TTY, .error_code = 0 };
    }

    if (errno == ENOTTY) {
        return (TTYCheckResult) { .status = TTY_CHECK_IS_NOT_TTY, .error_code = 0 };
    }

    return (TTYCheckResult) { .status = TTY_CHECK_ERROR, .error_code = errno };
}

// Assuming that STDOUT_FILENO refers to a terminal device returns the number
// of columns that the kernel sees for the terminal.
static int get_terminal_cols(void) {
    struct winsize sz;
    ioctl(STDOUT_FILENO, TIOCGWINSZ, &sz);
    return sz.ws_col;
}

static bool check_contents_fit_single_row(const StrArray *filenames, int tty_cols) {
    assert(filenames);
    assert(tty_cols > 0);

    if (filenames->size == 0) {
        return true;
    }

    const size_t req_spacing = (filenames->size - 1) * SINGLE_ROW_SPACING;

    if (req_spacing >= tty_cols) {
        return false;
    }

    const size_t max_cum_len = tty_cols - req_spacing;
    size_t cur_len = 0;
    for (int i = 0; i < filenames->size; i++) {
        cur_len += strlen(filenames->arr[i]);
        if (cur_len > max_cum_len) {
            return false;
        }
    }

    return true;
}

// TODO: Escaping filenames should be statistically rare operations since most filenames
// TODO: should not need escaping on systems following Unix conventions. Reusing existing
// TODO: allocation for a filename that does not need escaping would be more efficient, however
// TODO: this complicates the handling of lifetime and ownership. A solution would be an array
// TODO: storing pointers to strings some of which are owned by another array (filenames not needing
// TODO: escaping) and the other would need to be pointers to owned memory and these need to be released.
// TODO: We would need a separate data structure that accomplished this and tracks on an element by element
// TODO: basis whether it needs to free each element. This might be an interesting optimization, but
// TODO: let's leave this code for now as it is less error-prone.
static StrArray *get_escaped_filenames(const StrArray *filenames) {
    assert(filenames);

    StrArray *escaped_filenames = str_array_alloc(filenames->size);
    if (escaped_filenames == NULL) {
        return NULL;
    }

    for (int i = 0; i < filenames->size; i++) {
        char *escaped_filename = get_escaped_filename(filenames->arr[i]);
        if (escaped_filename == NULL) {
            str_array_free(escaped_filenames);
            return NULL;
        }
        if (str_array_push_owned(escaped_filenames, escaped_filename)) {
            str_array_free(escaped_filenames);
            return NULL;
        }
    }

    return escaped_filenames;
}

typedef struct {
    bool succeeded;
    int error_code;
} WriteResult;

static WriteResult write_single_row_contents(const StrArray *escaped_filenames) {
    assert(escaped_filenames);

    const size_t arr_size = escaped_filenames->size;

    if (arr_size == 0) {
        return (WriteResult) { .succeeded = true, .error_code = 0 };
    }

    // Construct format string with appropriate spacing between file names.
    char fmt_str[SINGLE_ROW_SPACING + 3];
    fmt_str[0] = '%';
    fmt_str[1] = 's';
    memset(fmt_str + 2, ' ', SINGLE_ROW_SPACING);
    fmt_str[SINGLE_ROW_SPACING + 2] = '\0';

    for (int i = 0; i < arr_size - 1; i++) {
        if (fprintf(stdout, fmt_str, escaped_filenames->arr[i]) < 0) {
            return (WriteResult) { .succeeded = false, .error_code = errno };
        }
    }

    if (fprintf(stdout, "%s\n", escaped_filenames->arr[arr_size - 1]) < 0) {
        return (WriteResult) { .succeeded = false, .error_code = errno };
    }

    return (WriteResult) { .succeeded = true, .error_code = 0 };
}

static WriteResult write_one_file_per_line_single(const StrArray *escaped_filenames) {
    assert(escaped_filenames);

    for (int i = 0; i < escaped_filenames->size; i++) {
        if (fprintf(stdout, "%s\n", escaped_filenames->arr[i]) < 0) {
            return (WriteResult) { .succeeded = false, .error_code = errno };
        }
    }

    return (WriteResult) { .succeeded = true, .error_code = errno };
}

static WriteResult write_one_file_per_line(const DynArray *dirs) {
    assert(dirs);
    assert(dirs->size > 0);

    if (dirs->size == 1) {
        const DirInfo *dir_info = dyn_array_get(dirs, 0);

        StrArray *escaped_filenames = get_escaped_filenames(dir_info->filenames);
        if (escaped_filenames == NULL) {
            return (WriteResult) { .succeeded = false, .error_code = ENOMEM };
        }

        const WriteResult write_result = write_one_file_per_line_single(escaped_filenames);
        str_array_free(escaped_filenames);
        return write_result;
    }

    for (int i = 0; i < dirs->size; i++) {
        const DirInfo *dir_info = dyn_array_get(dirs, i);
        if (fprintf(stdout, "%s:\n", dir_info->dir_path) < 0) {
            return (WriteResult) { .succeeded = false, .error_code = errno };
        }

        StrArray *escaped_filenames = get_escaped_filenames(dir_info->filenames);
        if (escaped_filenames == NULL) {
            return (WriteResult) { .succeeded = false, .error_code = ENOMEM };
        }

        const WriteResult res = write_one_file_per_line_single(escaped_filenames);
        str_array_free(escaped_filenames);

        if (!res.succeeded) {
            return res;
        }
        if (i < dirs->size - 1) {
            if (fprintf(stdout, "%c", '\n') < 0) {
                return (WriteResult) { .succeeded = false, .error_code = errno };
            }
        }
    }

    return (WriteResult) { .succeeded = true, .error_code = 0 };
}

static WriteResult write_multiple_rows_contents(const StrArray *escaped_filenames, int tty_cols) {
    assert(escaped_filenames);
    assert(tty_cols > 0);

    size_t max_esc_len = 0;
    for (int i = 0; i < escaped_filenames->size; i++) {
        const size_t esc_len = strlen(escaped_filenames->arr[i]);
        max_esc_len = esc_len > max_esc_len ? esc_len : max_esc_len;
    }

    // Calculate column width and number of columns.
    const size_t filename_col_width = max_esc_len + MULTIPLE_ROW_SPACING;
    
    // Make sure that at least one column can be output.
    const size_t max_cols = tty_cols >= filename_col_width ? tty_cols / filename_col_width : 1;
    
    char *filename_col_str = malloc(filename_col_width + 1);
    if (filename_col_str == NULL) {
        return (WriteResult) { .succeeded = false, .error_code = ENOMEM };
    }
    
    int col_idx = 0;
    // Print escaped filenames in columns
    for (int i = 0; i < escaped_filenames->size; i++) {
        if (col_idx >= max_cols) {
            if (fprintf(stdout, "%c", '\n') < 0) {
                free(filename_col_str);
                return (WriteResult) { .succeeded = false, .error_code = errno };
            }
            col_idx = 0;
        }
        const size_t cur_len = strlen(escaped_filenames->arr[i]);
        memcpy(filename_col_str, escaped_filenames->arr[i], cur_len);
        memset(filename_col_str + cur_len, ' ', filename_col_width - cur_len);
        filename_col_str[filename_col_width] = '\0';


        if (fprintf(stdout, "%s", filename_col_str) < 0) {
            free(filename_col_str);
            return (WriteResult) { .succeeded = false, .error_code = errno };
        }

        col_idx++;
    }

    if (fprintf(stdout, "%c", '\n') < 0) {
        free(filename_col_str);
        return (WriteResult) { .succeeded = false, .error_code = errno };
    }

    free(filename_col_str);
    return (WriteResult) { .succeeded = true, .error_code = 0 };
}

// TODO: Decide whether to keep this. May be overengineering, but dispatch
// TODO: using switch is more readable than if statements.
enum OutputMode {
    OUTPUT_MODE_SINGLE_ROW,
    OUTPUT_MODE_MULTI_ROW,
};

static enum OutputMode get_output_mode(const StrArray *filenames, int tty_cols) {
    assert(filenames);
    assert(tty_cols > 0);

    if (check_contents_fit_single_row(filenames, tty_cols)) {
        return OUTPUT_MODE_SINGLE_ROW;
    }

    return OUTPUT_MODE_MULTI_ROW;
}

static WriteResult write_content_terminal(const OptConf *conf, const DynArray *dirs) {
    assert(conf);
    assert(dirs);
    assert(dirs->size > 0);

    if (conf->one_file_per_line) {
        return write_one_file_per_line(dirs);
    }

    const int tty_cols = get_terminal_cols();

    // Style is chosen separately for each directory based on the entries.
    if (dirs->size == 1) {
        const DirInfo *dir_info = dyn_array_get(dirs, 0);
        StrArray *escaped_filenames = get_escaped_filenames(dir_info->filenames);
        if (escaped_filenames == NULL) {
            return (WriteResult) { .succeeded = false, .error_code = ENOMEM };
        }

        WriteResult write_result;
        switch (get_output_mode(escaped_filenames, tty_cols)) {
            case OUTPUT_MODE_SINGLE_ROW:
                write_result = write_single_row_contents(escaped_filenames);
                break;
            case OUTPUT_MODE_MULTI_ROW:
                write_result = write_multiple_rows_contents(escaped_filenames, tty_cols);
                break;
            default:
                assert(false && "Invalid enum value.");
                abort();
        }

        str_array_free(escaped_filenames);
        return write_result;
    }

    for (int i = 0; i < dirs->size; i++) {
        const DirInfo *dir_info = dyn_array_get(dirs, i);
        StrArray *escaped_filenames = get_escaped_filenames(dir_info->filenames);
        if (escaped_filenames == NULL) {
            return (WriteResult) { .succeeded = false, .error_code = ENOMEM };
        }

        if (fprintf(stdout, "%s:\n", dir_info->dir_path) < 0) {
            return (WriteResult) { .succeeded = false, .error_code = errno };
        }

        WriteResult res;
        switch (get_output_mode(escaped_filenames, tty_cols)) {
            case OUTPUT_MODE_SINGLE_ROW:
                res = write_single_row_contents(escaped_filenames);
                break;
            case OUTPUT_MODE_MULTI_ROW:
                res = write_multiple_rows_contents(escaped_filenames, tty_cols);
                break;
            default:
                assert(false && "Invalid enum value.");
                abort();
        }

        str_array_free(escaped_filenames);

        if (!res.succeeded) {
            return res;
        }

        if (i < dirs->size - 1) {
            if (fprintf(stdout, "%c", '\n') < 0) {
                return (WriteResult) { .succeeded = false, .error_code = errno };
            }
        }
    }

    return (WriteResult) { .succeeded = true, .error_code = 0 };
}

// Note: Some of this functionality duplicates code executed for -1 option for a terminal stdout.
// It might be valuable to keep these separate as coupling terminal and non-terminal output code might be confusing.
static WriteResult write_content_other_single(const OptConf *conf, const StrArray *filenames) {
    assert(filenames);
    assert(conf);

    for (int i = 0; i < filenames->size; i++) {
        if (fprintf(stdout, "%s\n", filenames->arr[i]) < 0) {
            return (WriteResult) { .succeeded = false, .error_code = errno };
        }
    }

    return (WriteResult) { .succeeded = true, .error_code = 0 };
}

static WriteResult write_content_other(const OptConf *conf, const DynArray *dirs) {
    assert(conf);
    assert(dirs);
    assert(dirs->size > 0);

    if (dirs->size == 1) {
        const DirInfo *dir_info = dyn_array_get(dirs, 0);
        return write_content_other_single(conf, dir_info->filenames);
    }

    for (int i = 0; i < dirs->size; i++) {
        const DirInfo *dir_info = dyn_array_get(dirs, i);
        if (fprintf(stdout, "%s:\n", dir_info->dir_path) < 0) {
            return (WriteResult) { .succeeded = false, .error_code = errno };
        }
        const WriteResult res = write_content_other_single(conf, dir_info->filenames);
        if (!res.succeeded) {
            return res;
        }
        if (i < dirs->size - 1) {
            if (fprintf(stdout, "%c", '\n') < 0) {
                return (WriteResult) { .succeeded = false, .error_code = errno };
            }
        }
    }

    return (WriteResult) { .succeeded = true, .error_code = 0 };
}

WriteDirContentResult write_dir_content(const OptConf *conf, const DynArray *dirs) {
    assert(conf);
    assert(dirs);
    assert(dirs->size > 0);

    const TTYCheckResult tty_check_result = check_stdout_tty();
    switch (tty_check_result.status) {
        case TTY_CHECK_IS_TTY: {
            const WriteResult write_result = write_content_terminal(conf, dirs);
            if (!write_result.succeeded) {
                return (WriteDirContentResult) {
                    .status = WRITE_DIR_CONTENT_ERROR,
                    .error_code = write_result.error_code,
                };
            }

            return (WriteDirContentResult) {
                .status = WRITE_DIR_CONTENT_SUCCEEDED,
                .error_code = 0,
            };
        }
        case TTY_CHECK_IS_NOT_TTY: {
            const WriteResult write_result = write_content_other(conf, dirs);
            if (!write_result.succeeded) {
                return (WriteDirContentResult) {
                    .status = WRITE_DIR_CONTENT_ERROR,
                    .error_code = write_result.error_code,
                };
            }

            return (WriteDirContentResult) {
                .status = WRITE_DIR_CONTENT_SUCCEEDED,
                .error_code = 0,
            };
        }
        case TTY_CHECK_ERROR:
            return (WriteDirContentResult) {
                .status = WRITE_DIR_CONTENT_ERROR,
                .error_code = tty_check_result.error_code,
            };
    }

    // Invalid enum value in debug and release builds should abort
    // process execution because such situation must not happen
    // in a correct program.
    assert(false && "Invalid enum value.");
    abort();
}
