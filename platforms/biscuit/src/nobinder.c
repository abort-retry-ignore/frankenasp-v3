/*
 * nobinder.so: preloaded into the Biscuit child (LD_PRELOAD=/factory/nobinder.so, set by the launcher).
 *
 * Biscuit's libasp.so pulls in libshm.so (through liblipc / libace_osal), whose constructor calls
 * ProcessState::self(). Bionic's libbinder terminates the process when the binder driver cannot be opened, and the
 * launcher's private /dev has no binder node (TECHO5 Dot's kernel has /dev/binder, but nothing serves it). This
 * object hands such a library /dev/zero in place of the driver, answers the version handshake (protocol 7, the
 * 32-bit ABI of Fire OS 5.x/6.x) and refuses every transaction, so the library loads and the audio code runs
 * without any IPC. Paths other than the binder nodes, and every other ioctl, go to the kernel unchanged.
 *
 * Raw system calls rather than RTLD_NEXT, so nothing depends on the linker's lookup order.
 */
#include "bionic_compat.h"

#define AT_FDCWD (-100)
#define O_RDWR 02
#define O_CREAT 0100
#define O_CLOEXEC 02000000
#define O_LARGEFILE 0400000
#define NR_ioctl 54
#define NR_openat 322
#define BINDER_IOC_TYPE 'b'
#define BINDER_WRITE_READ_NR 1
#define BINDER_VERSION_NR 9
#define BINDER_PROTOCOL_32 7
#define EINVAL 22

extern long syscall(long number, ...);

static int binder_fd = -1;

static int is_binder(const char *path)
{
    return path && (!strcmp(path, "/dev/binder") || !strcmp(path, "/dev/vndbinder") ||
                    !strcmp(path, "/dev/hwbinder"));
}

static int sys_openat(int dirfd, const char *path, int flags, int mode)
{
    return (int)syscall(NR_openat, dirfd, path, flags | O_LARGEFILE, mode);
}

static int open_binder(void)
{
    int fd = sys_openat(AT_FDCWD, "/dev/zero", O_RDWR | O_CLOEXEC, 0);
    if (fd >= 0)
        binder_fd = fd;
    return fd;
}

int open(const char *path, int flags, ...)
{
    int mode = 0;
    if (flags & O_CREAT) {
        __builtin_va_list a;
        __builtin_va_start(a, flags);
        mode = __builtin_va_arg(a, int);
        __builtin_va_end(a);
    }
    if (is_binder(path))
        return open_binder();
    return sys_openat(AT_FDCWD, path, flags, mode);
}

int openat(int dirfd, const char *path, int flags, ...)
{
    int mode = 0;
    if (flags & O_CREAT) {
        __builtin_va_list a;
        __builtin_va_start(a, flags);
        mode = __builtin_va_arg(a, int);
        __builtin_va_end(a);
    }
    if (is_binder(path))
        return open_binder();
    return sys_openat(dirfd, path, flags, mode);
}

int ioctl(int fd, int request, ...)
{
    __builtin_va_list a;
    __builtin_va_start(a, request);
    void *arg = __builtin_va_arg(a, void *);
    __builtin_va_end(a);
    if (fd >= 0 && fd == binder_fd && ((request >> 8) & 0xff) == BINDER_IOC_TYPE) {
        int nr = request & 0xff;
        if (nr == BINDER_VERSION_NR && arg) {
            *(int32_t *)arg = BINDER_PROTOCOL_32;
            return 0;
        }
        if (nr == BINDER_WRITE_READ_NR) {
            errno = EINVAL;
            return -1;
        }
        return 0; /* SET_MAX_THREADS, SET_CONTEXT_MGR, THREAD_EXIT, ... */
    }
    return (int)syscall(NR_ioctl, fd, request, arg);
}
