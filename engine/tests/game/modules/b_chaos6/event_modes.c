/* modules/b_chaos6/event_modes.c: what the events ask of Chaos 6 */
#include "check.h"

#include "b_chaos6/event_modes.c"

static struct task_work body;

TEST(an_event_melts_or_forms_him)
{
    static const struct {
        void (*ask)(void);
        int mode, back;
    } cases[] = {{chaos6_event_melt, BOSS_MELT, BOSS_MELTED},
                 {chaos6_event_form, BOSS_FORM, BOSS_WAIT}};
    int i, already;

    boss_work = &body;
    for (i = 0; i < 2; i++) {
        for (already = 0; already < 2; already++) {
            body.mode = (Sint8)(already ? cases[i].mode : BOSS_CHASE);
            boss_next_mode = boss_last_mode = boss_return_mode = -1;
            cases[i].ask();
            CHECK_INT(boss_next_mode, already ? -1 : cases[i].mode);
            CHECK_INT(boss_last_mode, already ? -1 : BOSS_CHASE);
            CHECK_INT(boss_return_mode, cases[i].back);
        }
    }
}
