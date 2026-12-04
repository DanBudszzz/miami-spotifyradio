#pragma once
/* Cheap last-resort crash log (see crash.c). */
#ifdef __cplusplus
extern "C" {
#endif
void crash_install(void); // catch SIGSEGV/SIGBUS/SIGILL/SIGFPE/SIGABRT and append RIP/RSP to crash.log
#ifdef __cplusplus
}
#endif
