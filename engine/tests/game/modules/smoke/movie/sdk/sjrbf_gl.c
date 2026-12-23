/* modules/movie/sdk/sjrbf_gl.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): mwSjRbfGetChunk, getWriteChunk, getReadChunk, mwSjRbfIsGetChunk, isGetWriteChunk, isGetReadChunk, satuLoopNumPtr, satuLoopNumVal */
#include "check.h"

#include "movie/sdk/sjrbf_gl.c"

#include "src/smoke/smoke.h"

TEST(mwSjRbfInit_runs)
{
    smoke_boot();
    mwSjRbfInit();
    smoke_frames(60);
}

TEST(mwSjRbfInitG_runs)
{
    smoke_boot();
    mwSjRbfInitG();
    smoke_frames(60);
}

TEST(mwSjRbfFinishG_runs)
{
    smoke_boot();
    mwSjRbfFinishG();
    smoke_frames(60);
}

TEST(mwSjRbfExecServerG_runs)
{
    smoke_boot();
    mwSjRbfExecServerG();
    smoke_frames(60);
}

TEST(mwSjRbfCreate_runs)
{
    smoke_boot();
    mwSjRbfCreate((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(mwSjRbfDestroy_runs)
{
    smoke_boot();
    mwSjRbfDestroy(0);
    smoke_frames(60);
}

TEST(mwSjRbfGetUuid_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwSjRbfGetUuid(0);
    smoke_frames(60);
}

TEST(mwSjRbfEntryErrFunc_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwSjRbfEntryErrFunc(0, (void *)smoke_noop, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwSjRbfReset_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwSjRbfReset(0);
    smoke_frames(60);
}

TEST(mwSjRbfGetNumData_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwSjRbfGetNumData(0, 0);
    smoke_frames(60);
}

TEST(getWriteSize_runs)
{
    smoke_boot();
    getWriteSize((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(getReadSize_runs)
{
    smoke_boot();
    getReadSize((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwSjRbfPutChunk_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwSjRbfPutChunk(0, 0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(putWriteChunk_runs)
{
    smoke_boot();
    putWriteChunk((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chkPutWriteChunk_runs)
{
    smoke_boot();
    chkPutWriteChunk((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(cpyBgnBuf_runs)
{
    smoke_boot();
    cpyBgnBuf((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(cpyExtBuf_runs)
{
    smoke_boot();
    cpyExtBuf((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(putReadChunk_runs)
{
    smoke_boot();
    putReadChunk((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chkPutReadChunk_runs)
{
    smoke_boot();
    chkPutReadChunk((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwSjRbfUngetChunk_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwSjRbfUngetChunk(0, 0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(ungetWriteChunk_runs)
{
    smoke_boot();
    ungetWriteChunk((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chkUngetWriteChunk_runs)
{
    smoke_boot();
    chkUngetWriteChunk((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(ungetReadChunk_runs)
{
    smoke_boot();
    ungetReadChunk((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chkUngetReadChunk_runs)
{
    smoke_boot();
    chkUngetReadChunk((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwSjRbfGetBufPtr_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwSjRbfGetBufPtr(0);
    smoke_frames(60);
}

TEST(mwSjRbfGetBufSize_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwSjRbfGetBufSize(0);
    smoke_frames(60);
}

TEST(mwSjRbfGetXtrSize_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwSjRbfGetXtrSize(0);
    smoke_frames(60);
}

TEST(mwSjRbfSetErrCode_runs)
{
    smoke_boot();
    mwSjRbfSetErrCode((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(mwSjRbfLock_runs)
{
    smoke_boot();
    mwSjRbfLock((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwSjRbfUnlock_runs)
{
    smoke_boot();
    mwSjRbfUnlock((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(satuLoopMaxPtr_runs)
{
    smoke_boot();
    satuLoopMaxPtr((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(satuLoopMaxVal_runs)
{
    smoke_boot();
    satuLoopMaxVal(0, 0, 0);
    smoke_frames(60);
}
