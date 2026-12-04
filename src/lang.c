#include "lang.h"
#ifdef VI_YTM_HOST
#include <stdlib.h>
#include <string.h>
static int console_es(void) { const char *l = getenv("LANG"); return l && !strncmp(l, "es", 2); }
#else
#include <string.h>
int sceSystemServiceParamGetInt(int id, int *value);
/* SCE_SYSTEM_SERVICE_PARAM_ID_LANG = 1; language ids 3 = Spanish, 20 = Spanish (Latin America). Read once: the
   console's language does not change while a payload runs without a restart of the system software UI. */
static int console_es(void) {
    static int es = -1;
    if (es < 0) { int id = 1; if (sceSystemServiceParamGetInt(1, &id)) id = 1; es = id == 3 || id == 20; }
    return es;
}
#endif

/* English unless the user picked otherwise: the page's language switch is authoritative. */
static int lang_es;

void ui_set_lang(const char *code) {
    if (code && *code) {
        if (!strcmp(code, "es")) { lang_es = 1; return; }
        if (!strcmp(code, "auto")) { lang_es = console_es(); return; }
    }
    lang_es = 0;
}

int ui_es(void) { return lang_es; }
const char *ui_lang(void) { return lang_es ? "es" : "en"; }
