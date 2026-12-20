/* new in the US release: read the memory block transfer mode into mode, which
 * keeps its value before sdInit. the name is a placeholder */
#include "shinobi/sd_work.h"
#include <sg_xpt.h>
#include <shinobi.h>

SDE_ERR us_sdMemBlkGetTransferMode(SDE_MEMBLK_TRANSFER_MODE *mode)
{
    if (sdgWrkPtr != NULL) {
        *mode = sdgWrkPtr->transfer_mode;
    }
    return SDE_ERR_NOTHING;
}
