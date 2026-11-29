#include <stddef.h>

/* calls the export of null_export_param.kai */
void kai_fm_greet(const char *s);
void fm_greet_null(void) { kai_fm_greet(NULL); }
