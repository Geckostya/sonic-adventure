/* modules/b_chaos2/hint.c: when Tikal's three hints show */
#include "check.h"

#include "b_chaos2/hint.c"

#include "modules/b_chaos0/children.h"

static struct chaos chaos;
static int retries, shown[HINTS], step_count, shown_at[HINTS];

int stage_get_retries(void)
{
    return retries;
}

struct task *tikal_hint_create(struct script_page *pages, Sint32 voice)
{
    int hint;

    if (voice == 183) {
        CHECK_PTR(pages, chaos2_head_pages);
        hint = HINT_HEAD;
    } else if (voice == 843) {
        CHECK_PTR(pages, chaos2_core_pages);
        hint = HINT_CORE;
    } else {
        CHECK_INT(voice, 184);
        CHECK_PTR(pages, chaos2_drops_pages);
        hint = HINT_DROPS;
    }
    shown[hint]++;
    shown_at[hint] = step_count;
    return NULL;
}

/* run it for 6000 steps, and check the step each hint shows on, or 0 */
static void run(int lost, Float health, int head, int core, int drops)
{
    children_begin();
    memset(chaos2_hint_shown, 0, sizeof chaos2_hint_shown);
    memset(shown, 0, sizeof shown);
    memset(shown_at, 0, sizeof shown_at);
    retries = lost;
    chaos.health = health;
    chaos_record = &chaos;
    task_create(TASK_WORK, 1, chaos2_hint_step);
    for (step_count = 1; step_count <= 6000; step_count++) {
        STEP_CHILD(0);
    }
    CHECK_INT(shown_at[HINT_HEAD], head);
    CHECK_INT(shown_at[HINT_CORE], core);
    CHECK_INT(shown_at[HINT_DROPS], drops);
    CHECK_INT(shown[HINT_HEAD], head != 0);
    CHECK_INT(shown[HINT_CORE], core != 0);
    CHECK_INT(shown[HINT_DROPS], drops != 0);
}

TEST(each_hint_has_its_time)
{
    run(0, 3.9F, 0, 0, 0);
    run(0, 4.0F, 3601, 0, 0);
    run(0, 2.0F, 0, 0, 0);
    run(1, 3.0F, 1, 0, 0);
    run(1, 4.0F, 1, 3601, 0);
    run(2, 2.1F, 1, 0, 0);
    /* of two due at once, the later in the list shows first */
    run(1, 2.0F, 602, 0, 1);
}
