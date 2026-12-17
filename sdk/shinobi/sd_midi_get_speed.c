#include "shinobi/sd_work.h"
#include <sg_xpt.h>
#include <shinobi.h>

SDE_ERR sdMidiGetSpeed(SDMIDI handle, Sint16 *speed)
{
    SDE_ERR err = SDE_ERR_NOTHING;
    Sint32 address;
#ifdef SA_US
    Sint8 value_us;
#else
    Sint32 value;
#endif

    if (sdgWrkPtr == NULL) {
        err = SDE_ERR_NO_INIT;
        goto error;
    }
    if (!handle) {
        err = SDE_ERR_HANDLE_NULL;
        goto error;
    }
    /* @hack spelling: the address through a local, which SHC computes in R0 and
     * copies over the handle in R4 (MOV R0,R4 at 0x8c6784ce). passed directly,
     * SHC keeps the handle on the stack, the function runs 8 bytes longer, and
     * 42 of 43 words differ */
#ifdef SA_US
    /* the US library reads the speed as one signed byte at offset 2 (the
     * pan's offset) and stores only a byte through speed */
    address = SD_MIDI_STATUS(sdgWrkPtr, handle, pan);
    sdSndMemReadSint8(address, &value_us);
    *(Sint8 *)speed = value_us;
#else
    address = SD_MIDI_STATUS(sdgWrkPtr, handle, speed);
    sdSndMemReadSint32(address, &value);
    *speed = value;
#endif

error:
    if (err != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)sdMidiGetSpeed, err);
    }
    return err;
}
