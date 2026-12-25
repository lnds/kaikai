#include <stddef.h>

/* calls the export of size_t.kai */
size_t kai_fm_bump(size_t n);
size_t fm_run_export(size_t n) { return kai_fm_bump(n); }
