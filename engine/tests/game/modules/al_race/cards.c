/* modules/al_race/cards.c: the race's Chao on the memory cards */
#include "check.h"

#include "al_race/cards.c"

struct card_menu_drive card_menu_drives[CARD_DRIVES];
static struct race_cards cards;
static struct chao loaded[CARD_DRIVES];
static int unread = -1, busy, stat_calls, written = -1;
static Sint32 stats[CARD_DRIVES];

int card_read_chao(Sint32 drive, struct chao *chao)
{
    CHECK_PTR(chao, &loaded[drive]);
    if (drive == unread) {
        return 0;
    }
    busy = 3;
    return 1;
}

Sint32 buStat(Sint32 drive)
{
    stat_calls++;
    if (busy > 0) {
        busy--;
        return BUD_STAT_BUSY;
    }
    return stats[drive];
}

int card_write_chao(Sint32 drive, const struct chao *chao)
{
    CHECK_PTR(chao, &loaded[2]);
    written = drive;
    return 1;
}

static void begin(void)
{
    int i;

    memset(&cards, 0xff, sizeof cards);
    for (i = 0; i < CARD_DRIVES; i++) {
        card_menu_drives[i].exec_marked = 1;
        card_menu_drives[i].present = 1;
        card_menu_drives[i].was_present = 1;
        card_menu_drives[i].chao.type = CHAO_NOTHING;
    }
    card_menu_drives[0].chao.type = CHAO_CHILD;
    card_menu_drives[2].chao.type = CHAO_RUN;
    card_menu_drives[5].chao.type = CHAO_RUN;
    card_menu_drives[5].exec_marked = 0;
    card_menu_drives[7].chao.type = CHAO_CHAOS;
}

TEST(each_card_s_chao_loads)
{
    begin();
    CHECK_INT(race_load_cards(&cards, loaded), 1);
    CHECK_INT(cards.loaded, 1 | 4 | 128);
    CHECK_INT(cards.remaining, 1 | 4 | 128);
    CHECK_INT(cards.count, 3);
    CHECK_INT(stat_calls, 3 * 4); /* each read is waited for */
    CHECK_INT(race_card_loaded(&cards, 2), 1);
    CHECK_INT(race_card_loaded(&cards, 5), 0);
    CHECK_INT(race_card_has_chao(&cards, 2), 1);
    CHECK_INT(race_card_has_chao(&cards, 5), 0);
    card_menu_drives[2].chao.type = CHAO_NOTHING;
    CHECK_INT(race_card_has_chao(&cards, 2), 0);
    CHECK_INT(race_card_loaded(&cards, 2), 1);
}

TEST(a_card_that_will_not_read_is_left_out)
{
    begin();
    unread = 0;
    race_load_cards(&cards, loaded);
    CHECK_INT(cards.loaded, 4 | 128);
    CHECK_INT(cards.count, 2);
}

TEST(only_a_loaded_drive_is_waited_for)
{
    begin();
    race_load_cards(&cards, loaded);
    CHECK_INT(race_cards_busy(&cards), 0);
    stats[5] = BUD_STAT_BUSY;
    CHECK_INT(race_cards_busy(&cards), 0);
    stats[7] = BUD_STAT_BUSY;
    CHECK_INT(race_cards_busy(&cards), 1);
}

TEST(a_card_once_gone_stays_gone)
{
    begin();
    race_load_cards(&cards, loaded);
    card_menu_drives[7].present = 0;
    card_menu_drives[1].present = 0;
    CHECK_INT(race_cards_drop_absent(&cards), 1);
    CHECK_INT(cards.remaining, 1 | 4);
    CHECK_INT(cards.loaded, 1 | 4 | 128);
    card_menu_drives[7].present = 1;
    race_cards_drop_absent(&cards);
    CHECK_INT(race_card_remains(&cards, 7), 0);
    CHECK_INT(race_card_remains(&cards, 0), 1);
}

TEST(any_drive_s_change_counts)
{
    begin();
    CHECK_INT(race_cards_changed(&cards), 0);
    card_menu_drives[7].present = 0;
    CHECK_INT(race_cards_changed(&cards), 1);
    card_menu_drives[7].was_present = 0;
    CHECK_INT(race_cards_changed(&cards), 0);
    race_card_save(&cards, 3, &loaded[2]);
    CHECK_INT(written, 3);
}
