#ifndef READABLE_MEMCARD_H
#define READABLE_MEMCARD_H

#include "ps2types.h"

/*
 * PS2 Memory Card async wrapper constants (TYPES/CONSTANTS ONLY).
 * Used by memcard_* (0x001C3010..0x001C4D10).
 */

/* Status byte D_00245434 */
#define MC_STATUS_IDLE        0
#define MC_STATUS_QUEUED      1
#define MC_STATUS_IN_FLIGHT   2
#define MC_STATUS_ERROR       3

/* Error codes D_00245435 */
#define MC_ERR_PATH_TOO_LONG  7
#define MC_ERR_CMD_FAILED     11
#define MC_ERR_BAD_ALIGN      21

/* Command opcodes D_00245438 */
#define MC_CMD_OPEN           2
#define MC_CMD_CLOSE          3
#define MC_CMD_SEEK           4
#define MC_CMD_READ           5
#define MC_CMD_WRITE          6
#define MC_CMD_FLUSH          7
#define MC_CMD_MKDIR          8
#define MC_CMD_CHDIR          9
#define MC_CMD_GETDIR         10
#define MC_CMD_GETDIR_ROOT    11
#define MC_CMD_SET_FILE_INFO  12
#define MC_CMD_DELETE         13
#define MC_CMD_FORMAT         14
#define MC_CMD_UNFORMAT       15
#define MC_CMD_GET_ENT_SPACE  16
#define MC_CMD_RENAME         17

#define MC_MAX_PATH_LEN       0x400

#endif /* READABLE_MEMCARD_H */
