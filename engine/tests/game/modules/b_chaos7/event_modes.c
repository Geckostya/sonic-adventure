/* modules/b_chaos7/event_modes.c: what the events ask of Perfect Chaos */
#include "check.h"

#include "b_chaos7/event_modes.c"

static struct task_work body;

static void ray(void)
{
    chaos7_event_ray(123.0F);
}

TEST(an_event_asks_for_a_mode_he_is_not_in)
{
    static const struct {
        void (*ask)(void);
        int mode;
    } cases[] = {{chaos7_event_mode_1, BOSS_READY},
                 {chaos7_event_mode_2, BOSS_MODE_2},
                 {chaos7_event_mode_13, BOSS_MODE_13},
                 {chaos7_event_mode_14, BOSS_MODE_14},
                 {ray, BOSS_EVENT_RAY}};
    int i, already;

    boss_work = &body;
    for (i = 0; i < 5; i++) {
        for (already = 0; already < 2; already++) {
            body.mode = (Sint8)(already ? cases[i].mode : BOSS_MELTED);
            body.vars.f[0] = 0.0F;
            boss_next_mode = boss_last_mode = -1;
            cases[i].ask();
            CHECK_INT(boss_next_mode, already ? -1 : cases[i].mode);
            CHECK_INT(boss_last_mode, already ? -1 : BOSS_MELTED);
            CHECK_FLOAT(body.vars.f[0], i == 4 && !already ? 123.0F : 0.0F);
        }
    }
}
