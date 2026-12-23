/* modules/stg05/break_step.c: O BREAKSTEP's runs of blocks, which shake, fall
 * and take their neighbors along */
#include "check.h"

#include "stg05/break_step.c"

#define BS(name) break_step_##name
#include "modules/stg05/break_step_cases.h"
