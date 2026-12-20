/* new in the US release: the stream port's effect send level, which the
 * driver takes as command 0x2a. it is sdPstmSetDrctLev, but for the command */
#include "shinobi/sd_work.h"
#include <sg_xpt.h>
#include <shinobi.h>

#define HOST_PSTM_FX_LEV 0x2a
#define LEVEL_CENTER 0x80

SDE_ERR sdPstmSetFxLev(SDPSTM handle, const Sint8 fx_lev)
{
    /* @hack spelling: stream_fx_level_command, static in the function,
     * whose params SHC addresses through a pool word of their own (MOV.L at
     * 0x8c66b32a), as sdPstmSetDrctLev's */
    static struct sd_host_command stream_fx_level_command;
    SDE_ERR err;
    Sint32 level;

    /* @hack redundant: the else after the first goto, which puts LEVEL_CENTER
     * in R3 (MOV.W at 0x8c66b320), as in sdPstmSetDrctLev */
    if (sdgWrkPtr == NULL) {
        err = SDE_ERR_NO_INIT;
        goto error;
    } else if (!handle) {
        err = SDE_ERR_HANDLE_NULL;
        goto error;
    }
    level = fx_lev + LEVEL_CENTER;
    stream_fx_level_command.command = HOST_PSTM_FX_LEV;
    stream_fx_level_command.params[0] = ((struct sd_port *)handle)->number;
    stream_fx_level_command.params[1] = level;
    err = sdSetHostCmd(&stream_fx_level_command);

error:
    if (err != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdPstmSetFxLev, err);
    }
    return err;
}
