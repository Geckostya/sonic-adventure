/* modules/stg03/arch.c: the arches' and the pole's scrolling texture, and the
 * spotlights' and the beam's swing */
#include "check.h"

#include <ninja.h>
#include <string.h>

#include "src/smoke/wide.h"

#include "stg03/arch.c"

#define arch_1_step twinkle_arch_1_step
#define arch_2_step twinkle_arch_2_step
#define light_1_step twinkle_light_1_step
#define light_2_step twinkle_light_2_step
#define pole_step twinkle_pole_step
#define pole_object twinkle_pole_object
#define REDRAWN_AS_STEPPED 1
#include "modules/stg03/arch_cases.h"
