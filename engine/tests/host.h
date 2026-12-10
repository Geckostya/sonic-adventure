/* What the engine's tests take of POSIX that Windows' C runtime lacks or
 * spells otherwise, and the directory a test makes its files under. A test
 * includes it after the system's headers, as its mkdir is a macro there */
#ifndef ENGINE_TESTS_HOST_H
#define ENGINE_TESTS_HOST_H
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <direct.h>
#include <io.h>
/* a mode means nothing to Windows' directories */
#define mkdir(path, mode) _mkdir(path)
#endif

/* the directory a test makes its own under: TMPDIR, or on Windows TEMP,
 * where TMPDIR is unset or empty, or else /tmp */
static inline const char *test_temporary_root(void)
{
    const char *tmp = getenv("TMPDIR");
#ifdef _WIN32
    if (tmp == NULL || *tmp == '\0') {
        tmp = getenv("TEMP");
    }
#endif
    return tmp != NULL && *tmp != '\0' ? tmp : "/tmp";
}
#endif
