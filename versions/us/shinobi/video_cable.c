/* new in the US release: the video mode the game starts in, from the cable
 * in the video connector and the console's broadcast standard. the names are
 * placeholders */
#include <sg_xpt.h>
#include <shinobi.h>

/* the broadcast standard, from the console record's digit at 12: 0 NTSC,
 * 1 PAL, 2 PAL-M and 3 PAL-N, and NTSC for any other */
static Sint32 get_broadcast(void)
{
    char *id;
    Sint32 broadcast;

    kbCfgIni(0);
    id = kbCfgGetId();
    switch (id[12]) {
    case '1':
        broadcast = 1;
        break;
    case '2':
        broadcast = 2;
        break;
    case '3':
        broadcast = 3;
        break;
    case '0':
    default:
        broadcast = 0;
        break;
    }
    return broadcast;
}

/* 1 for a VGA cable, 2 for a console of PAL or PAL-N, and 0, NTSC, for any
 * other */
int us_video_cable_8c10c07e(void)
{
    SYE_CBL_CABLE cable;
    Sint32 broadcast;

    cable = syCblCheckCable();
    broadcast = get_broadcast();
    if (cable == SYE_CBL_CABLE_VGA) {
        return 1;
    }
    switch (broadcast) {
    case 1:
    case 3:
        return 2;
    case 2:
    case 0:
    default:
        return 0;
    }
}
