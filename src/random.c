#include <fcntl.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

/* /dev/urandom on the console (FreeBSD libc) and on Linux; a time/pid mix only if it cannot be opened. */
int os_random(void *buf, size_t n) {
    int fd = open("/dev/urandom", O_RDONLY);
    if (fd >= 0) {
        size_t got = 0;
        while (got < n) {
            ssize_t r = read(fd, (char *)buf + got, n - got);
            if (r <= 0) break;
            got += (size_t)r;
        }
        close(fd);
        if (got == n) return 0;
    }
    uint64_t x = (uint64_t)time(NULL) * 2654435761u ^ ((uint64_t)getpid() << 32) ^ (uintptr_t)buf;
    unsigned char *p = buf;
    for (size_t i = 0; i < n; i++) {
        x ^= x << 13;
        x ^= x >> 7;
        x ^= x << 17;
        p[i] = (unsigned char)(x >> 24);
    }
    return 0;
}
