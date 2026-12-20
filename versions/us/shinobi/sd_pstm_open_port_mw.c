/* the US image keeps a second copy of sdPstmOpenPort, ahead of sdPstmPlayMw,
 * which only Sofdec's sound interface calls. it is the same code, down to the
 * error trap, which names the driver's own sdPstmOpenPort. the macro renames
 * the definition, and leaves the trap's use of the name, which takes no
 * arguments. the name is a placeholder */
#include "shinobi/sd_work.h"
#include <sg_xpt.h>
#include <shinobi.h>
#include <stdarg.h>

#define sdPstmOpenPort(handle, use_ch, args)                                   \
    us_sdPstmOpenPortMw(handle, use_ch, args)
#include "shinobi/sd_pstm_open_port.c"
