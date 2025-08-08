// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2025 Evan Perry Grove
#include <stdint.h>
#include <errno.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include "utils/macros.h"
#include "SEGGER_RTT.h"
#include "cmsis_gcc.h"

extern caddr_t Heap_Bank1_Start;
extern caddr_t Heap_Bank1_End;



caddr_t _sbrk(int nbytes)
{
    static caddr_t heap_ptr = NULL;
    caddr_t base;

    if (heap_ptr == NULL) {
        heap_ptr = (caddr_t)&Heap_Bank1_Start;
    }

    base = heap_ptr;

    /* word align */
    nbytes = (nbytes + 3) & ~0x3u;
    if ((caddr_t)&Heap_Bank1_End > (heap_ptr + nbytes)) {
        heap_ptr += nbytes;
        return (base);
    } else {
        errno = ENOMEM;
        return ((caddr_t)-1);
    }
}

int _close(int fd)
{
    UNUSED(fd);
    errno = ENOSYS;
    return -1;
}

int _lseek(int file, int ptr, int dir)
{
    UNUSED(file);
    UNUSED(ptr);
    UNUSED(dir);
    errno = ENOSYS;
    return -1;
}

int _read(int file, char *ptr, size_t len)
{
    UNUSED(file);
    UNUSED(ptr);
    UNUSED(len);
    errno = ENOSYS;
    return -1;
}

int _write(int file, char *ptr, size_t len)
{
    if (file == STDERR_FILENO) {
        SEGGER_RTT_Write(0, ptr, len);
        return len;
    }

    errno = ENOSYS;
    return -1;
}

int _fstat(int fd, struct stat *st)
{
    if (fd < 3) {
        st->st_mode = S_IFCHR;
        st->st_blksize = 0;
        return 0;
    }
    errno = ENOSYS;
    return -1;
}

int _isatty(int file)
{
    UNUSED(file);
    return 0;
}

int _getpid(void)
{
    errno = ENOSYS;
    return -1;
}

int _kill(int pid, int sig)
{
    UNUSED(pid);
    UNUSED(sig);
    errno = ENOSYS;
    return -1;
}

void _exit(int status)
{
    SEGGER_RTT_printf(0, "FATAL ERROR (exit %d)\n", status);
    __disable_irq();
    __BKPT();
    while (1);
}
