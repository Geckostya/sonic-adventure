/* modules/al_race/bugle.c: a bugle for a racing Chao */
#include "check.h"

#include "al_race/bugle.c"

#define TOY_INIT bugle_init
#define TOY_TELL bugle_tell
#define TOY_STEP bugle_step
#define TOY_DESTROY bugle_destroy
#define TOY_USE BUGLE_BLOW
#define TOY_DONE BUGLE_DONE
#define TOY_KIND BUGLE_KIND
#include "toy.h"
