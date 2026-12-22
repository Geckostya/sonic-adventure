/* modules/movie/sdk/gsc_gl.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): execServerVin, mwGscExecServerG, requestRead, prepRequest, getNextReqStm */
#include "check.h"

#include "src/smoke/wide.h"

#include "movie/sdk/gsc_gl.c"

#include "src/smoke/smoke.h"

TEST(mwGscInit_runs)
{
    smoke_boot();
    mwGscInit(0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwGscInitG_runs)
{
    smoke_boot();
    mwGscInitG(0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(initHn_runs)
{
    smoke_boot();
    initHn(0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(setExecServerVin_runs)
{
    fault_zeros = 1;
    smoke_boot();
    setExecServerVin();
    smoke_frames(60);
}

TEST(mwGscReset_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwGscReset();
    smoke_frames(60);
}

TEST(closeAll_runs)
{
    smoke_boot();
    closeAll();
    smoke_frames(60);
}

TEST(mwGscFinishG_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwGscFinishG();
    smoke_frames(60);
}

TEST(chkSjBufMin_runs)
{
    smoke_boot();
    chkSjBufMin();
    smoke_frames(60);
}

TEST(isPauseOffStm_runs)
{
    fault_zeros = 1;
    smoke_boot();
    isPauseOffStm(0);
    smoke_frames(60);
}

TEST(isReqRdStm_runs)
{
    fault_zeros = 1;
    smoke_boot();
    isReqRdStm(0);
    smoke_frames(60);
}

TEST(deciReqSize_runs)
{
    smoke_boot();
    deciReqSize((void *)&smoke_zeros, 0, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(execRequest_runs)
{
    fault_zeros = 1;
    smoke_boot();
    execRequest();
    smoke_frames(60);
}

TEST(resetRdTmr_runs)
{
    smoke_boot();
    resetRdTmr();
    smoke_frames(60);
}

TEST(checkRead_runs)
{
    smoke_boot();
    checkRead();
    smoke_frames(60);
}

TEST(chkEndTrSct_runs)
{
    smoke_boot();
    chkEndTrSct((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(isEndTrSct_runs)
{
    smoke_boot();
    isEndTrSct((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(isRdTout_runs)
{
    smoke_boot();
    isRdTout();
    smoke_frames(60);
}

TEST(isEndRdSct_runs)
{
    smoke_boot();
    isEndRdSct();
    smoke_frames(60);
}

TEST(isEndStm_runs)
{
    smoke_boot();
    isEndStm((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(procEndStm_runs)
{
    smoke_boot();
    procEndStm((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwGscOpenFnameG_runs)
{
    smoke_boot();
    mwGscOpenFnameG((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(resetGscHn_runs)
{
    smoke_boot();
    resetGscHn((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(allocGscHn_runs)
{
    smoke_boot();
    allocGscHn();
    smoke_frames(60);
}

TEST(getSjBufSize_runs)
{
    smoke_boot();
    getSjBufSize(0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwGscOpenRangeG_runs)
{
    smoke_boot();
    mwGscOpenRangeG(0, 0, 0);
    smoke_frames(60);
}

TEST(mwGscCloseG_runs)
{
    smoke_boot();
    mwGscCloseG((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(freeGscHn_runs)
{
    smoke_boot();
    freeGscHn((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwGscStart_runs)
{
    smoke_boot();
    mwGscStart((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwGscStop_runs)
{
    smoke_boot();
    mwGscStop((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(stopRead_runs)
{
    smoke_boot();
    stopRead((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(waitEndTrSct_runs)
{
    smoke_boot();
    waitEndTrSct();
    smoke_frames(60);
}

TEST(stopForce_runs)
{
    smoke_boot();
    stopForce(0);
    smoke_frames(60);
}

TEST(schRedRdStmno_runs)
{
    smoke_boot();
    schRedRdStmno((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwGscSeekSct_runs)
{
    smoke_boot();
    mwGscSeekSct((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(getSeekSct_runs)
{
    smoke_boot();
    getSeekSct((void *)&smoke_zeros, 0, 0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(execSeekSct_runs)
{
    smoke_boot();
    execSeekSct((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(mwGscEntryErrFunc_runs)
{
    smoke_boot();
    mwGscEntryErrFunc((void *)smoke_noop, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwGscSetErrCode_runs)
{
    smoke_boot();
    mwGscSetErrCode(0);
    smoke_frames(60);
}
