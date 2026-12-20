#include "output_writer.h"

#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <stdlib.h>
#include <unistd.h>

#include "filename_escape.h"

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
static int get_terminal_cols() {
    struct winsize sz;
    ioctl(STDOUT_FILENO, TIOCGWINSZ, &sz);
    return sz.ws_col;
}

static bool check_contents_fit_single_row(const StrArray *filenames, int cols) {
    if (filenames->size == 0) {
        return true;
    }

    const size_t req_spacing = (filenames->size - 1) * SINGLE_ROW_SPACING;

    if (req_spacing >= cols) {
        return false;
    }

    const size_t max_cum_len = cols - req_spacing;
    size_t cur_len = 0;
    for (int i = 0; i < filenames->size; i++) {
        cur_len += strlen(filenames->arr[i]);
        if (cur_len > max_cum_len) {
            return false;
        }
    }

    return true;
}

typedef struct {
    bool succeeded;
    int error_code;
} WriteResult;

static WriteResult write_single_row_contents(const StrArray *filenames) {
    assert(filenames);

    const size_t arr_size = filenames->size;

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
        if (fprintf(stdout, fmt_str, filenames->arr[i]) < 0) {
            return (WriteResult) { .succeeded = false, .error_code = errno };
        }
    }

    if (fprintf(stdout, "%s\n", filenames->arr[arr_size - 1]) < 0) {
        return (WriteResult) { .succeeded = false, .error_code = errno };
    }

    return (WriteResult) { .succeeded = true, .error_code = 0 };
}

static WriteResult write_one_file_per_line(const StrArray *filenames) {
    assert(filenames);

    for (int i = 0; i < filenames->size; i++) {
        if (fprintf(stdout, "%s\n", filenames->arr[i]) < 0) {
            return (WriteResult) { .succeeded = false, .error_code = errno };
        }
    }

    return (WriteResult) { .succeeded = true, .error_code = errno };
}

static WriteResult write_multiple_rows_contents(const StrArray *filenames, int tty_cols) {
    assert(filenames);
    assert(tty_cols > 0);
    
    StrArray *escaped_filenames = str_array_alloc(filenames->size);
    if (escaped_filenames == NULL) {
        return (WriteResult) { .succeeded = false, .error_code = ENOMEM };
    }

    // Get escaped filenames and find the longest one.
    size_t max_esc_len = 0;
    for (int i = 0; i < filenames->size; i++) {
        char *esc_name = get_escaped_filename(filenames->arr[i]);
        if (esc_name == NULL) {
            str_array_free(escaped_filenames);
            return (WriteResult) { .succeeded = false, .error_code = ENOMEM };
        }
        const size_t esc_len = strlen(esc_name);
        max_esc_len = esc_len > max_esc_len ? esc_len : max_esc_len;
        str_array_push_owned(escaped_filenames, esc_name);
    }

    // Calculate column width and number of columns.
    const size_t filename_col_width = max_esc_len + MULTIPLE_ROW_SPACING;
    
    // Make sure that at least one column can be output.
    const size_t max_cols = tty_cols >= filename_col_width ? tty_cols / filename_col_width : 1;
    
    char *filename_col_str = malloc(filename_col_width + 1);
    if (filename_col_str == NULL) {
        str_array_free(escaped_filenames);
        return (WriteResult) { .succeeded = false, .error_code = ENOMEM };
    }
    
    int col_idx = 0;
    // Print escaped filenames in columns
    for (int i = 0; i < escaped_filenames->size; i++) {
        if (col_idx >= max_cols) {
            if (fprintf(stdout, "%c", '\n') < 0) {
                free(filename_col_str);
                str_array_free(escaped_filenames);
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
            str_array_free(escaped_filenames);
            return (WriteResult) { .succeeded = false, .error_code = errno };
        }

        col_idx++;
    }
    
    free(filename_col_str);
    str_array_free(escaped_filenames);
    return (WriteResult) { .succeeded = true, .error_code = 0 };
}

static WriteResult write_content_terminal(const StrArray *filenames, const OptConf *conf) {
    if (conf->one_file_per_line) {
        return write_one_file_per_line(filenames);
    }

    const int tty_cols = get_terminal_cols();
    if (check_contents_fit_single_row(filenames, tty_cols)) {
        return write_single_row_contents(filenames);
    }

    return write_multiple_rows_contents(filenames, tty_cols);
}

static WriteResult write_content_other(const StrArray *filenames, const OptConf *conf) {
    for (int i = 0; i < filenames->size; i++) {
        if (fprintf(stdout, "%s\n", filenames->arr[i]) < 0) {
            return (WriteResult) { .succeeded = false, .error_code = errno };
        }
    }

    return (WriteResult) { .succeeded = true, .error_code = 0 };
}

WriteDirContentsResult write_dir_contents(const StrArray *filenames, const OptConf *conf) {
    const TTYCheckResult tty_check_result = check_stdout_tty();
    switch (tty_check_result.status) {
        case TTY_CHECK_IS_TTY: {
            const WriteResult write_result = write_content_terminal(filenames, conf);
            return (WriteDirContentsResult) {
                .succeeded = write_result.succeeded,
                .error_code = write_result.error_code,
            };
        }
        case TTY_CHECK_IS_NOT_TTY: {
            const WriteResult write_result = write_content_other(filenames, conf);
            return (WriteDirContentsResult) {
                .succeeded = write_result.succeeded,
                .error_code = write_result.error_code,
            };
        }
        case TTY_CHECK_ERROR:
            return (WriteDirContentsResult) {
            .succeeded = false,
            .error_code = tty_check_result.error_code,
            };
    }

    // Invalid enum value in debug and release builds should abort
    // process execution because such situation must not happen
    // in a correct program.
    assert(false && "Invalid enum value.");
    abort();
}
