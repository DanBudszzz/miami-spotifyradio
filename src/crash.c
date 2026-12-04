/* Last-resort crash log.
   A payload that faults has no stderr of its own, but when it was sent with prospero-deploy its stderr is the
   deploy socket, so the report shows up in the terminal that sent it. Deliberately writes nothing to /data:
   a fault inside a stdio/FAT write holds the filesystem lock, and a handler that then writes a file deadlocks
   the whole console (seen on 2026-12-04, the process became unkillable and had to be rebooted away). */
#include "crash.h"

#include <signal.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <ucontext.h>

static char altstack[64 * 1024] __attribute__((aligned(16)));

static char *put(char *p, const char *s) {
    while (*s) *p++ = *s++;
    return p;
}

static char *puthex(char *p, uintptr_t v) {
    static const char digits[] = "0123456789abcdef";
    *p++ = '0';
    *p++ = 'x';
    for (int shift = (int)(sizeof v * 8) - 4; shift >= 0; shift -= 4) *p++ = digits[(v >> shift) & 15];
    return p;
}

static char *putdec(char *p, unsigned v) {
    char tmp[12];
    int n = 0;
    do {
        tmp[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v && n < (int)sizeof tmp);
    while (n) *p++ = tmp[--n];
    return p;
}

static void handler(int sig, siginfo_t *info, void *ctx) {
    ucontext_t *uc = (ucontext_t *)ctx;
    char line[256];
    char *p = line;
    p = put(p, "CRASH sig ");
    p = putdec(p, (unsigned)sig);
    p = put(p, " addr ");
    p = puthex(p, info ? (uintptr_t)info->si_addr : 0);
    p = put(p, " rip ");
    p = puthex(p, (uintptr_t)uc->uc_mcontext.mc_rip);
    p = put(p, " rsp ");
    p = puthex(p, (uintptr_t)uc->uc_mcontext.mc_rsp);
    p = put(p, " rbp ");
    p = puthex(p, (uintptr_t)uc->uc_mcontext.mc_rbp);
    p = put(p, " handler ");
    p = puthex(p, (uintptr_t)&handler);
    p = put(p, "\n");
    ssize_t ignored = write(2, line, (size_t)(p - line));
    (void)ignored;
    _exit(70);
}

void crash_install(void) {
    stack_t ss;
    memset(&ss, 0, sizeof ss);
    ss.ss_sp = altstack;
    ss.ss_size = sizeof altstack;
    sigaltstack(&ss, NULL);

    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_sigaction = handler;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
    sigemptyset(&sa.sa_mask);
    static const int sigs[] = {SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT, SIGTRAP};
    for (size_t i = 0; i < sizeof sigs / sizeof sigs[0]; i++) sigaction(sigs[i], &sa, NULL);
}
