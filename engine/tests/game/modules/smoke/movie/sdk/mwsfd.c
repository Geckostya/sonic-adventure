/* modules/movie/sdk/mwsfd.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): mwl_sfd_dec_thread, mwPlyInitSofdec, mwPlyFinishSofdec */
#include "check.h"

#include "movie/sdk/mwsfd.c"

#include "src/smoke/smoke.h"

TEST(mwPlyLock_runs)
{
    smoke_boot();
    mwPlyLock();
    smoke_frames(60);
}

TEST(mwPlyUnlock_runs)
{
    smoke_boot();
    mwPlyUnlock(0);
    smoke_frames(60);
}

TEST(mwPlyCreateSofdec_runs)
{
    smoke_boot();
    mwPlyCreateSofdec((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwSfdDestroy_runs)
{
    smoke_boot();
    mwSfdDestroy(0);
    smoke_frames(60);
}

TEST(mwSfdStartFname_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwSfdStartFname(0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwSfdStop_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwSfdStop(0);
    smoke_frames(60);
}

TEST(mwSfdGetStat_runs)
{
    smoke_boot();
    mwSfdGetStat(0);
    smoke_frames(60);
}

TEST(mwSfdSetErrCode_runs)
{
    smoke_boot();
    mwSfdSetErrCode(0);
    smoke_frames(60);
}

TEST(mwl_ply_draw_cbfn_runs)
{
    smoke_boot();
    mwl_ply_draw_cbfn((void *)&smoke_zeros, 1, 0, 0);
    smoke_frames(60);
}

TEST(mwl_ply_disp_cbfn_runs)
{
    smoke_boot();
    mwl_ply_disp_cbfn((void *)&smoke_zeros, 1, 0, 0);
    smoke_frames(60);
}

TEST(mwlSfdExecDecSvrPrep_runs)
{
    smoke_boot();
    mwlSfdExecDecSvrPrep((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwl_sfd_dmy_runs)
{
    smoke_boot();
    mwl_sfd_dmy((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwlSfdExecDecSvrPlaying_runs)
{
    smoke_boot();
    mwlSfdExecDecSvrPlaying((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwSfdExecDecSvrHndl_runs)
{
    smoke_boot();
    mwSfdExecDecSvrHndl((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwSfdExecDecServer_runs)
{
    smoke_boot();
    mwSfdExecDecServer();
    smoke_frames(60);
}

TEST(mwl_sfd_wait_vsync_runs)
{
    smoke_boot();
    mwl_sfd_wait_vsync((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwlSfdSleepDecSvr_runs)
{
    smoke_boot();
    mwlSfdSleepDecSvr();
    smoke_frames(60);
}

TEST(mwSfdExecDispSvrHndl_runs)
{
    smoke_boot();
    mwSfdExecDispSvrHndl((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwSfdExecDispServer_runs)
{
    smoke_boot();
    mwSfdExecDispServer();
    smoke_frames(60);
}

TEST(mwSfdVsync_runs)
{
    smoke_boot();
    mwSfdVsync((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwSfdExecServer_runs)
{
    smoke_boot();
    mwSfdExecServer((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwSfdStartFrame_runs)
{
    smoke_boot();
    mwSfdStartFrame((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwSfdGetTime_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwSfdGetTime(0, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwPlySetFastHalfpel_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwPlySetFastHalfpel(0, 0);
    smoke_frames(60);
}

TEST(mwPlySetDispPos_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwPlySetDispPos(0, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(mwPlySetDispSize_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwPlySetDispSize(0, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(mwPlySetBright_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwPlySetBright(0, 0);
    smoke_frames(60);
}

TEST(mwPlySetBrightOfst_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwPlySetBrightOfst(0, 0);
    smoke_frames(60);
}

TEST(mwPlyGetBright_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwPlyGetBright(0);
    smoke_frames(60);
}

TEST(mwPlyGetBrightOfst_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwPlyGetBrightOfst(0);
    smoke_frames(60);
}

TEST(mwSfdPause_runs)
{
    smoke_boot();
    mwSfdPause(0, 0);
    smoke_frames(60);
}

TEST(mwSfdSetOutVol_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwSfdSetOutVol(0, 0);
    smoke_frames(60);
}

TEST(mwSfdGetOutVol_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwSfdGetOutVol(0);
    smoke_frames(60);
}

TEST(mwSfdSetOutPan_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwSfdSetOutPan(0, 0, 0);
    smoke_frames(60);
}

TEST(mwSfdGetOutPan_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwSfdGetOutPan(0, 0);
    smoke_frames(60);
}
