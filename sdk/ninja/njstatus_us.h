/* the US library's system status report (njSystem.c), new in the US release */
#ifndef NJSTATUS_US_H
#define NJSTATUS_US_H
#include <sg_xpt.h>

/* what us_nj_system_status_8c605c54 reports, new in the US library, which no
 * caller in the game reads */
typedef struct {
    /* the tile accelerator's object list: its limit, the last frame's use,
     * and the largest use so far */
    Uint32 itp_limit;
    Uint32 itp_used;
    Uint32 itp_peak;
    /* Kamui's vertex buffer sizes, and the most each list has taken, by
     * ListType */
    Uint32 vertex_buffer_size[5];
    Uint32 vertex_buffer_max[5];
    /* the last frame's transfer and render times, times 1.28 */
    Uint32 ta_time;
    Uint32 render_time;
    /* the bytes each list wrote in the last frame, by ListType */
    Uint32 vertex_used[5];
} US_NJS_SYSTEM_STATUS;

/* the two frame buffers' starts, by their uncached addresses, which nothing
 * reads */
extern Uint32 us_nj_frame_buffer_8c88f82c;
extern Uint32 us_nj_frame_buffer_8c88f830;

void us_nj_system_status_8c605c54(US_NJS_SYSTEM_STATUS *status);
#endif
