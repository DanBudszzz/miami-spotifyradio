#pragma once
/* The console's language for everything the user reads (web page, notifications, wheel hint, messages): Spanish when
   the console is set to Spanish (Spain or Latin America), English for every other language. */
#ifdef __cplusplus
extern "C" {
#endif
int ui_es(void);
static inline const char *L(const char *es, const char *en) { return ui_es() ? es : en; }
#ifdef __cplusplus
}
#endif
