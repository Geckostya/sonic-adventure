/* modules/stg08/ice_bar.c: the first ice bar's rise, its blocks' shake and
 * fall, and the chips they throw */
#include "check.h"

#include <ninja.h>
#include <stdarg.h>
#include <string.h>

/* the kit's own would reach the hardware */
static void set_material(NJS_ARGB *material);
#define njSetConstantMaterial set_material
#include "stg08/ice_bar.c"

#define BAR(name) ice_bar_##name

#include "ice_bar_cases.h"
