/* new in the US release, one of the stream port calls Sofdec's sound
 * interface makes in place of the driver's own. it passes its arguments on
 * to the driver's call, less any channel that call doesn't take. the name
 * is a placeholder */
#include <sg_xpt.h>
#include <shinobi.h>

SDE_ERR us_sdPstmGetStat(SDPSTM handle, const Sint8 target_ch,
                         SDS_PSTM_STAT *pstm_stat)
{
    return sdPstmGetStat(handle, target_ch, pstm_stat);
}
