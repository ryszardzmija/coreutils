#ifndef COREUTILS_LS_FILENAME_ESCAPE_H
#define COREUTILS_LS_FILENAME_ESCAPE_H

// Get filename containing arbitrary bytes in an escaped form
// safe to write to terminal. Transfers ownership of a dynamically
// allocated memory holding the escaped filename to the caller.
// If dynamic memory allocation fails returns NULL, otherwise pointer
// to the allocated memory is returned.
// TODO: Try to figure out all the edge cases and implement them.
char *get_escaped_filename(const char *filename);

#endif // COREUTILS_LS_FILENAME_ESCAPE_H
