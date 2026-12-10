/* Force-included (-include) into the vendored host tools on Windows, whose
 * sources stay byte for byte as tools/SHA256SUMS pins them. It maps the few
 * POSIX calls they make onto the C runtime's, opens every file descriptor in
 * binary mode, as POSIX does, and gives struct stat the st_ctim that
 * tools/gdi reads. Windows has no status-change time, so st_ctim holds the
 * modification time, which a write to the file changes too. The C runtime
 * gives every file st_ino 0, and tools/shckit takes two files of one st_dev
 * and st_ino for one, so st_dev and st_ino hold the volume's serial number
 * and the file's index, which name a file as POSIX's do */
#ifndef POSIX_COMPAT_H
#define POSIX_COMPAT_H
#ifdef _WIN32
#include <direct.h>
#include <fcntl.h>
#include <io.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#ifndef O_NONBLOCK
#define O_NONBLOCK 0
#endif
#ifndef O_CLOEXEC
#define O_CLOEXEC _O_BINARY
#endif

struct posix_compat_stat {
    unsigned int st_dev;
    unsigned long long st_ino;
    unsigned short st_mode;
    long long st_size;
    struct timespec st_ctim;
};

static inline void posix_compat_fill(struct posix_compat_stat *out, const struct _stat64 *in)
{
    out->st_dev = in->st_dev;
    out->st_ino = in->st_ino;
    out->st_mode = in->st_mode;
    out->st_size = in->st_size;
    out->st_ctim.tv_sec = in->st_mtime;
    out->st_ctim.tv_nsec = 0;
}

/* the volume's serial number and the file's index, from its handle */
static inline void posix_compat_identify(struct posix_compat_stat *out, HANDLE handle)
{
    BY_HANDLE_FILE_INFORMATION info;
    if (handle != INVALID_HANDLE_VALUE && GetFileInformationByHandle(handle, &info)) {
        out->st_dev = info.dwVolumeSerialNumber;
        out->st_ino = ((unsigned long long)info.nFileIndexHigh << 32) | info.nFileIndexLow;
    }
}

static inline int posix_compat_stat(const char *path, struct posix_compat_stat *out)
{
    struct _stat64 in;
    HANDLE handle;
    if (_stat64(path, &in) != 0) {
        return -1;
    }
    posix_compat_fill(out, &in);
    /* FILE_FLAG_BACKUP_SEMANTICS opens a directory too */
    handle = CreateFileA(path, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING,
                         FILE_FLAG_BACKUP_SEMANTICS, NULL);
    posix_compat_identify(out, handle);
    if (handle != INVALID_HANDLE_VALUE) {
        CloseHandle(handle);
    }
    return 0;
}

static inline int posix_compat_fstat(int fd, struct posix_compat_stat *out)
{
    struct _stat64 in;
    if (_fstat64(fd, &in) != 0) {
        return -1;
    }
    posix_compat_fill(out, &in);
    posix_compat_identify(out, (HANDLE)_get_osfhandle(fd));
    return 0;
}

#define stat posix_compat_stat
#define fstat posix_compat_fstat
/* struct tags and functions have separate names, so stat names both.
 * Windows has no symbolic links a build tree holds, so lstat is stat */
#define lstat posix_compat_stat
#define mkdir(path, mode) _mkdir(path)
/* tools/gdi finds a track beside its .gdi by the last slash of its real
 * path, so the path takes forward slashes, which Windows accepts too */
static inline char *posix_compat_realpath(const char *path, char *resolved)
{
    char *real = _fullpath(resolved, path, _MAX_PATH);
    for (char *c = real; c != NULL && *c != '\0'; c++) {
        if (*c == '\\') {
            *c = '/';
        }
    }
    return real;
}
#define realpath posix_compat_realpath
#endif
#endif
