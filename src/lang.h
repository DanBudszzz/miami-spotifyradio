#pragma once
/* The interface is English. L() stays as the single place where user-facing text goes through, so a
   translation layer can be added again without touching every call site. */
#ifdef __cplusplus
extern "C" {
#endif
static inline const char *L(const char *en) { return en; }
#ifdef __cplusplus
}
#endif
