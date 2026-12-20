/* new in the US release, one of the stream port calls Sofdec's sound
 * interface makes in place of the driver's own. it passes its arguments on
 * to the driver's call, less any channel that call doesn't take. the name
 * is a placeholder */
#include <sg_xpt.h>
#include <shinobi.h>

SDE_ERR us_sdPstmSetPitch(SDPSTM handle, Sint32 ch, Sint16 pitch,
                          Sint32 fade_time)
{
    return sdPstmSetPitch(handle, pitch, fade_time);
}
