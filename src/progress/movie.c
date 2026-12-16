/* MOVIE.BIN playback overlay */
#include <ninja.h>
#include <shinobi.h>

#include "draw/model.h"
#include "movie/movie.h"
#include "progress/movie.h"
#include "sound/stream.h"
#include "system/cache.h"
#include "system/frame.h"
#include "system/loader.h"
#ifdef NONMATCHING
#include "player/knuckles.h"
#include "player/player.h"
#include "stage/stage.h"
#endif
#include "system/must_load.h" /* NOLINT(misc-include-cleaner) */

/* MOVIE.BIN loads at its entry, movie_entry */
#define MOVIE_LOAD ((void *)movie_entry)

int movie_request;

/* the vsync function is loader_poll_drive while the movie plays. a failed
 * read of MOVIE.BIN goes unchecked: the call runs whatever is at
 * MOVIE_LOAD */
int movie_play(int list)
{
    int result;

    stream_destroy();
    njSetBorderColor(0);
    njSetBackColor(0, 0, 0);
    njWaitVSync();
    njSetVSyncFunction(loader_poll_drive);
    loader_read_file("MOVIE.BIN", MOVIE_LOAD);
    syCacheICI();
    result = movie_entry(list);
#ifdef NONMATCHING
    /* keeps the shipped play the tag in njSetTexListToPvmM names. for list
     * MOVIE_SA7, MOVIE.BIN's cast_load loads AMY.PRS and MILES.PRS but for
     * Knuckles and Big. on the console, the copy of MILES' last name,
     * mtx_ring2 at 0x8c16fc2c, zeroes 3 of knuckles_dig_chances_anywhere's
     * 7 chances, at 0x8c16fc3c to 0x8c16fc47, and they stay 0 until the
     * game boots again. this side zeroes them here, where both ports' list
     * 7 passes: the Dreamcast port's copy stops at a name's end, and the PC
     * game's movie player has no cast_load */
    if (list == MOVIE_SA7 && get_character() != CHARACTER_KNUCKLES &&
        get_character() != CHARACTER_BIG) {
        knuckles_dig_lose_rings();
    }
#endif
    cache_ram_restore();
    draw_model_init();
    njSetVSyncFunction(frame_vsync);
    movie_request = 0;
    return result;
}

#ifdef SA_US
/* US-only library and game calls this new routine makes; nothing in the JP
 * build names them */
extern void us_8c6087f4(void);
extern void us_8c640752(void);
extern void us_8c6049c0(int a, int b, int c);
extern void us_8c604dce(int a, int b, int c, int d, int e);
extern void us_8c6406ac(int a, int b, int c);
extern void us_8c041e60(int a, int b, int c);
extern void us_8c64075a(int a);
extern int us_8c7a7fe0;
extern int us_8c7a7fe4;
extern int us_8c7a7fe8;
extern int us_8c7a7fec;

/* new in the US release, after movie_play (US 0x8c10b8a6): sets the display
 * up again, with the saved mode for 0 or a fixed one otherwise. nothing in
 * the image calls it by address */
void us_movie_8c10b8a6(int saved)
{
    us_8c6087f4();
    us_8c640752();
    if (saved == 0) {
        us_8c6049c0(us_8c7a7fe0, us_8c7a7fe4, us_8c7a7fe8);
        us_8c604dce(-1, 0, 0x4e20, 0, 0);
    } else {
        us_8c6049c0(us_8c7a7fec, 0, 1);
        us_8c604dce(-1, 0, 0x20000, 0, 0x8000);
    }
    us_8c6406ac(0, 0, 0);
    us_8c041e60(0, 0, 0);
    us_8c64075a(16);
}
#endif
