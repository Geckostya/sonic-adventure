/* new in the US release, one of the stream port calls Sofdec's sound
 * interface makes in place of the driver's own. it passes its arguments on
 * to the driver's call, less any channel that call doesn't take. the name
 * is a placeholder */
#include <sg_xpt.h>
#include <shinobi.h>

SDE_ERR us_sdPstmSetVol(SDPSTM handle, const Sint8 target_ch, const Sint8 vol,
                        const Sint32 fade_time)
{
    return sdPstmSetVol(handle, target_ch, vol, fade_time);
}
