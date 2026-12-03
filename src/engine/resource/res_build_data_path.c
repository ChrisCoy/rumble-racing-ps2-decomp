#include "ps2types.h"

extern char D_001F2980[]; /* formatted full path buffer */
extern char D_001F29B0[]; /* current resource filename */
extern void *res_build_data_dir(void); /* func_00189570 */
extern void sprintf(char *dst, const char *fmt, ...); /* func_0011AA40 */

/*
 * res_build_data_path (@orig func_00189530)
 *
 * Formats "<data_dir><filename>" (0x001E8948 = "%s%s") into D_001F2980 and
 * returns the resulting path buffer.
 */
char *res_build_data_path(void)
{
    void *dir = res_build_data_dir();
    sprintf(D_001F2980, (const char *)0x001E8948, dir, D_001F29B0);
    return D_001F2980;
}
