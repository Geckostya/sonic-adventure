/* an object with a struct of its own for its work asks, as it starts, whether
 * its members lie where task_work's do. on a 64-bit host they don't, as
 * pointers are wider, so there same_place answers for them. a 32-bit build,
 * whose layout is the console's, asks the object itself too. include this
 * ahead of the object's file */
#include "object/common.h"

static int same_place = 1;

#if defined(_WIN64) || defined(__LP64__)
#undef WORK_SAME_PLACE
#define WORK_SAME_PLACE(type, member) same_place
#else
#include <stddef.h>
#undef WORK_SAME_PLACE
#define WORK_SAME_PLACE(type, member)                                          \
    (same_place &&                                                             \
     offsetof(struct task_work, member) == offsetof(type, member))
#endif
