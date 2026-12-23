/* modules/b_chaos2/event_modes.c: what the events ask of Chaos 2 */
#include "check.h"

#include "b_chaos2/event_modes.c"

struct motion_entry chaos2_actions[ACTION_EVENT + 1];
static struct task_work body;
static struct chaos chaos;

static void begin(int mode)
{
    memset(&body, 0, sizeof body);
    memset(&chaos, 0, sizeof chaos);
    body.mode = (Sint8)mode;
    boss_work = &body;
    chaos_record = &chaos;
    boss_next_mode = boss_last_mode = -1;
    boss_return_mode = -1;
}

TEST(an_event_melts_or_forms_him)
{
    static const struct {
        void (*ask)(void);
        int mode, back;
    } cases[] = {{chaos2_event_melt, BOSS_MELT, BOSS_MODE_19},
                 {chaos2_event_form, BOSS_FORM, BOSS_WAIT}};
    int i;

    for (i = 0; i < 2; i++) {
        begin(BOSS_CHASE);
        cases[i].ask();
        CHECK_INT(boss_next_mode, cases[i].mode);
        CHECK_INT(boss_last_mode, BOSS_CHASE);
        CHECK_INT(boss_return_mode, cases[i].back);
        begin(cases[i].mode); /* he does already */
        cases[i].ask();
        CHECK_INT(boss_next_mode, -1);
        CHECK_INT(boss_last_mode, -1);
        CHECK_INT(boss_return_mode, cases[i].back);
    }
}

TEST(an_event_plays_its_action)
{
    begin(BOSS_WAIT);
    motion_flags = ~0;
    chaos2_event_action(0.75F);
    CHECK_INT(motion_flags, ~MOTION_HOLDING);
    CHECK_INT(chaos.motion.wanted, ACTION_EVENT);
    CHECK_FLOAT(chaos2_actions[ACTION_EVENT].speed, 0.75F);
}
