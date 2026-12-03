/* @orig func_0010CC48 0x0010CC48 */
#include "ps2types.h"

extern void *sceSifGetNextRequest(void *queue);   /* sceSifGetNextRequest */
extern void  sceSifExecRequest(void *req);     /* sceSifExecRequest */
extern void  SleepThread(void);          /* SleepThread */

/* sceSifRpcLoop: forever take the next pending RPC request from the queue and execute it; sleep when none. */
void sceSifRpcLoop(void *queue) {
    for (;;) {
        void *req = sceSifGetNextRequest(queue);
        if (req != NULL) {
            sceSifExecRequest(req);
        } else {
            SleepThread();
        }
    }
}
