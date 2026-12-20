/* new in the US release, one of the stream port calls Sofdec's sound
 * interface makes in place of the driver's own. it passes its arguments on
 * to the driver's call, less any channel that call doesn't take. the name
 * is a placeholder */
#include <sg_xpt.h>
#include <shinobi.h>

/* only the base volume reaches the driver */
SDE_ERR us_sdPstmSetBasePrmMw(SDPSTM handle, Sint32 ch, Sint8 vol, Sint8 pan,
                              Sint8 fxch, Sint8 fxlev, Sint8 drct)
{
    return sdPstmSetBaseVol(handle, vol);
}
