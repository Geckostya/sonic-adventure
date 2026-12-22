/* modules/al_race/scoop.c: a scoop for a racing Chao */
#include "check.h"

#include "al_race/scoop.c"

#define TOY_INIT scoop_init
#define TOY_TELL scoop_tell
#define TOY_STEP scoop_step
#define TOY_DESTROY scoop_destroy
#define TOY_USE SCOOP_DIG
#define TOY_DONE SCOOP_DONE
#define TOY_KIND SCOOP_KIND
#include "toy.h"
