/* new in the US release: move size bytes between src and sound memory offset
 * dst through syG2Read, a word at a time. src and size must be multiples of 4,
 * or the call returns SDE_ERR_UNKNOW_NUM. the name is a placeholder */
#include "shinobi/sd_work.h"
#include <sg_syg2.h>
#include <sg_xpt.h>
#include <shinobi.h>

SDE_ERR us_sdSndMemCopy(Sint32 dst, void *src, Sint32 size)
{
    SDE_ERR err;

    err = SDE_ERR_NOTHING;
    if (((Uint32)src & 3) != 0 || (size & 3) != 0) {
        err = SDE_ERR_UNKNOW_NUM;
    } else {
        sdgG2LibResult = syG2Read((void *)(SD_SND_MEM + dst), src,
                                  SYE_G2_DATA_WIDTH_32BIT, (size + 3) / 4,
                                  SYE_G2_ADR_MODE_ADD, SYE_G2_ADR_MODE_ADD);
    }
    if (err != SDE_ERR_NOTHING) {
        sdSysErrTrap((void *)us_sdSndMemCopy, err);
    }
    return err;
}
