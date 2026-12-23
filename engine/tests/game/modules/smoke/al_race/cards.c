/* modules/al_race/cards.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/cards.c"

#include "src/smoke/smoke.h"

TEST(race_load_cards_runs)
{
    smoke_boot();
    race_load_cards((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_cards_busy_runs)
{
    smoke_boot();
    race_cards_busy((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_card_has_chao_runs)
{
    smoke_boot();
    race_card_has_chao((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(race_card_loaded_runs)
{
    smoke_boot();
    race_card_loaded((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(race_cards_drop_absent_runs)
{
    smoke_boot();
    race_cards_drop_absent((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_card_remains_runs)
{
    smoke_boot();
    race_card_remains((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(race_cards_changed_runs)
{
    smoke_boot();
    race_cards_changed((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_card_save_runs)
{
    smoke_boot();
    race_card_save((void *)&smoke_zeros, 0, (void *)&smoke_zeros);
    smoke_frames(60);
}
