/* @orig func_0010FAE0 0x0010FAE0 */
#include "ps2types.h"

/*
 * Callee declarations:
 * 0x001091A0: CreateThread
 * 0x001091C0: StartThread
 * 0x00109230: ChangeThreadPriority
 * 0x00109290: GetThreadId
 * 0x001092A0: ReferThreadStatus
 */
extern s32 CreateThread(void *param);
extern s32 _StartThread(s32 thread_id, s32 arg);
extern s32 ChangeThreadPriority(s32 thread_id, s32 priority);
extern s32 GetThreadId(void);
extern s32 ReferThreadStatus(s32 thread_id, void *info);

/*
 * External data / symbols:
 * 0x001DBFF4: Thread ID for callback thread (-0x400C($s4), $s4 = 0x001E0000 -> 0x001DBFF4)
 * 0x001FA400: Caller thread ID
 * 0x001FA408: Thread status buffer
 * 0x001FA438: Thread creation param struct
 */
extern s32 D_001DBFF4;
extern s32 D_001FA400;
extern u8 D_001FA408[];

struct ThreadParam {
    u32 status;
    void *entry;
    void *stack;
    s32 stackSize;
    void *gpReg;
    s32 initPriority;
    s32 currentPriority;
};
extern struct ThreadParam D_001FA438;

/*
 * sceCdInitEeCB: Initializes EE callback thread. If thread already exists,
 * updates its priority. Otherwise, gets current thread info, creates,
 * and starts the callback thread.
 *
 * Returns 1 if a new thread was created and started, 0 if it already existed.
 */
s32 sceCdInitEeCB(s32 priority, void *stack, s32 stackSize) {
    if (D_001DBFF4 != 0) {
        ChangeThreadPriority(D_001DBFF4, priority);
        return 0;
    } else {
        s32 curThreadId;
        s32 newThreadId;

        curThreadId = GetThreadId();
        D_001FA400 = curThreadId;
        ReferThreadStatus(curThreadId, (void *)D_001FA408);

        D_001FA438.entry = (void *)0x0010FA18;
        D_001FA438.stack = stack;
        D_001FA438.stackSize = stackSize;
        D_001FA438.gpReg = (void *)0x001F16F0;
        D_001FA438.initPriority = priority;

        newThreadId = CreateThread(&D_001FA438);
        D_001DBFF4 = newThreadId;
        _StartThread(newThreadId, 0);

        return 1;
    }
}
