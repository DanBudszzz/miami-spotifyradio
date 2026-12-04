#pragma once
/* Language for everything the user reads (web page, notifications, wheel hint, messages).
   English by default; Spanish when the page (or settings.json) switches to it, or "auto" to follow the console.
   The page has its own copy of the strings and follows "lang" in /api/status. */
#ifdef __cplusplus
extern "C" {
#endif
int ui_es(void);
void ui_set_lang(const char *code);   /* "en" (default), "es", "auto" */
const char *ui_lang(void);            /* "en" or "es" */
static inline const char *L(const char *es, const char *en) { return ui_es() ? es : en; }
#ifdef __cplusplus
}
#endif
