/* src/debug/print.c: a format printed on the screen */
#include "check.h"

#include "debug/print.c"

#include "system/pad.h"

#include "src/debug/console.h"

TEST(it_prints_the_format_and_returns_its_length)
{
    CHECK_INT(debug_print(NJM_LOCATION(3, 4), "%s %d %.1f", "a", -5, 2.5), 8);
    CHECK_SHOWN(3, 4, "a -5 2.5");
    CHECK_INT(debug_print(NJM_LOCATION(3, 4), ""), 0);
    CHECK_SHOWN(3, 4, "");
    CHECK_INT(prints, 2);
}
