/* modules/stg08/ice_bar_2.c: the second ice bar's rise, its blocks' shake and
 * fall, and the chips they throw */
#include "check.h"

#include <ninja.h>
#include <stdarg.h>
#include <string.h>

/* the kit's own would reach the hardware */
static void set_material(NJS_ARGB *material);
#define njSetConstantMaterial set_material
#include "stg08/ice_bar_2.c"

#define BAR(name) ice_bar_2_##name

#include "ice_bar_cases.h"
