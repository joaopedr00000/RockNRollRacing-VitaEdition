#include <errno.h>
#include <stddef.h>
#include <sys/types.h>
/* Vita has no /proc/self/exe or POSIX symlinks. The upstream diagnostic
 * path resolver falls back when readlink fails; report that accurately. */
ssize_t __wrap_readlink(const char *path, char *out, size_t size)
{
    (void)path; (void)out; (void)size;
    errno = ENOSYS;
    return -1;
}
