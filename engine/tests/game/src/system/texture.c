/* src/system/texture.c: which lists each load takes, who uses them, and
 * what each release gives back */
#include <setjmp.h>

#include "check.h"

#include "system/texture.c"

/* what the loads and the releases did, in order: a load's file name, or
 * the list njLoadTexture took */
static char loads[64][32];
static NJS_TEXLIST *lists[64], *given_back[64], *current;
static int load_count, list_count, release_count, stage_act, opens, closes,
    failures, tries_asked;
static Bool sunk, lost, unsized;
static int bad_reads, reads;
static Sint32 file_size;
static Uint8 *read_to, *packed, *unpacked_to;
static Uint32 loaded_address;
static int loaded_textures;
static const char *failure;
static char last_name[32];

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

Bool egg_carrier_has_sunk(void)
{
    return sunk;
}

GDFS gdFsOpen(const char *name, GDFS_DIRREC directory)
{
    opens++;
    if (failures > 0) {
        failures--;
        return NULL;
    }
    CHECK(load_count < 64);
    strcpy(loads[load_count++], name);
    return (GDFS)&opens;
}

Bool gdFsGetFileSize(GDFS file, Sint32 *size)
{
    *size = file_size;
    return !unsized;
}

void gdFsClose(GDFS file)
{
    CHECK_PTR(file, &opens);
    closes++;
}

void loader_must_read_tries(GDFS file, const char *name, Sint32 sectors,
                            void *dest, int tries)
{
    CHECK_INT(sectors, (file_size + 2047) / 2048);
    read_to = dest;
    tries_asked = tries;
}

Sint32 gdFsRead(GDFS file, Sint32 sectors, void *dest)
{
    CHECK_INT(sectors, (file_size + 2047) / 2048);
    read_to = dest;
    reads++;
    if (bad_reads > 0) {
        bad_reads--;
        return GDD_ERR_OK + 1;
    }
    return GDD_ERR_OK;
}

/* the game ends at a file it can't go on without */
static jmp_buf ended;

void loader_failed(const char *what, const char *name, Sint32 error)
{
    CHECK_INT(error, 0);
    failure = what;
    strcpy(last_name, name);
    longjmp(ended, 1);
}

/* CHECK that the call ends the game over what */
#define CHECK_ENDS(call, what)                                                 \
    do {                                                                       \
        if (setjmp(ended) == 0) {                                              \
            call;                                                              \
            CHECK(!"it went on");                                              \
        }                                                                      \
        CHECK_STR(failure, what);                                              \
    } while (0)

Sint32 prs_decompress(void *from, void *to)
{
    packed = from;
    unpacked_to = to;
    return 0;
}

/* an archive of loaded_textures textures */
Sint32 njLoadTexturePvmMemory(Uint8 *address, NJS_TEXLIST *texlist)
{
    int i;

    CHECK_PTR(address, unpacked_to);
    CHECK_INT(texlist->nbTexture, 512);
    for (i = 0; i < loaded_textures; i++) {
        CHECK(texlist->textures[i].filename != NULL);
        texlist->textures[i].texaddr = loaded_address + i;
        texlist->textures[i].attr = 0x40 + i;
    }
    return 7;
}

void njSetPvmTextureList(NJS_TEXLIST *texlist, NJS_TEXNAME *textures,
                         char *names, Sint32 size)
{
    int i;

    texlist->textures = textures;
    texlist->nbTexture = size;
    memset(names, 0, size * PVM_NAME_SIZE); /* its room is all there */
    for (i = 0; i < size; i++) {
        textures[i].filename = &names[i * PVM_NAME_SIZE];
    }
}

/* a test's look at a list as it loads */
static void (*loading)(NJS_TEXLIST *texlist);

Sint32 njLoadTexture(NJS_TEXLIST *texlist)
{
    if (loading != NULL) {
        loading(texlist);
    }
    CHECK(list_count < 64);
    lists[list_count++] = texlist;
    if (texlist->nbTexture != 0) {
        strcpy(last_name, texlist->textures[0].filename);
    }
    return 1;
}

Sint32 njReleaseTexture(NJS_TEXLIST *texlist)
{
    CHECK(release_count < 64);
    CHECK(texlist != NULL);
    given_back[release_count++] = texlist;
    return 1;
}

Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    current = texlist;
    return 1;
}

static void forget(void)
{
    load_count = list_count = release_count = 0;
}

/* the files a list names, against those loaded, by position. skip gives
 * how many of its entries may be null */
static int named(const struct texture_pvm *pvm, int slots)
{
    int i, files = 0;
    char path[32];

    for (i = 0; i < slots || pvm[i].texlist != NULL; i++) {
        if (pvm[i].texlist == NULL || pvm[i].name == NULL) {
            continue;
        }
        sprintf(path, "%s.PRS", pvm[i].name);
        CHECK_STR(loads[files], path);
        files++;
    }
    CHECK_INT(load_count, files);
    return files;
}

/* characters */

TEST(a_characters_lists_load_for_its_first_user)
{
    int i;

    for (i = 0; i < CHARACTER_COUNT; i++) {
        forget();
        texture_load_character(i);
        CHECK(named(character_pvms[i], 0) > 0);
        CHECK_INT(character_users[i], 1);
        texture_load_character(i);
        named(character_pvms[i], 0);
        CHECK_INT(character_users[i], 2);
        texture_release_character(i);
        CHECK_INT(release_count, 0);
        texture_release_character(i);
        CHECK_INT(release_count, load_count);
        CHECK_PTR(given_back[0], character_pvms[i][0].texlist);
        CHECK_INT(character_users[i], 0);
        texture_release_character(i);
        CHECK_INT(release_count, load_count);
        CHECK_INT(character_users[i], 0);
    }
}

TEST(all_characters_lists_release_at_once)
{
    texture_load_character(CHARACTER_SONIC);
    texture_load_character(CHARACTER_SONIC);
    texture_load_character(CHARACTER_BIG);
    texture_release_characters();
    CHECK_INT(release_count, 5);
    CHECK_PTR(given_back[0], &sonic_texlist);
    CHECK_PTR(given_back[4], &big_kaeru_texlist);
    CHECK_INT(character_users[CHARACTER_SONIC], 0);
    CHECK_INT(character_users[CHARACTER_BIG], 0);
    texture_release_characters();
    CHECK_INT(release_count, 5);
}

TEST(a_character_without_lists_is_passed_over)
{
    static NJS_TEXLIST by_names;
    static struct texture_pvm unnamed[] = {{NULL, &by_names}, {NULL, NULL}};

    character_pvms[0] = NULL;
    character_users[0] = 3;
    texture_load_character(0);
    texture_release_character(0);
    texture_release_characters();
    CHECK_INT(character_users[0], 3);
    CHECK_INT(load_count + release_count, 0);
    character_pvms[0] = unnamed;
    character_users[0] = 0;
    texture_load_character(0);
    CHECK_INT(load_count, 0);
    CHECK_INT(list_count, 1);
    CHECK_PTR(lists[0], &by_names);
}

/* the regular sets */

TEST(a_regular_set_takes_its_slot)
{
    CHECK_INT(texture_set_regular(), FALSE);
    CHECK_PTR(current, NULL);
    texture_load_regular(0);
    CHECK_INT(load_count, 6);
    CHECK_STR(loads[0], "OBJ_REGULAR.PRS");
    CHECK_STR(loads[2], "CON_REGULAR.PRS");
    CHECK_INT(list_count, 1);
    CHECK_PTR(lists[0], &al_barria_texlist);
    CHECK_INT(texture_set_regular(), TRUE);
    CHECK_PTR(current, &obj_regular_texlist);
    texture_release_regular();
    CHECK_INT(release_count, 7);
    CHECK_PTR(given_back[0], &obj_regular_texlist);
    CHECK_PTR(given_back[1], &eff_regular_texlist);
    CHECK_PTR(given_back[6], &al_barria_texlist);
    CHECK_INT(texture_set_regular(), FALSE);
    texture_release_regular();
    CHECK_INT(release_count, 7);
}

TEST(the_shooting_stages_set_has_two)
{
    texture_load_regular(2);
    CHECK_INT(load_count, 2);
    CHECK_INT(list_count, 0);
    texture_release_regular();
    CHECK_INT(release_count, 2);
    CHECK_PTR(given_back[0], &eff_regular_texlist);
    CHECK_PTR(given_back[1], &con_regular_texlist);
    regular_sets[1] = NULL;
    texlist_slots[SLOT_REGULAR] = &con_regular_texlist;
    texture_load_regular(1);
    CHECK_INT(load_count, 2);
    CHECK_INT(texture_set_regular(), FALSE);
}

#ifdef SA_US
TEST(the_us_loads_the_hud_of_its_language)
{
    us_language_8c754bfc = 1;
    texture_load_regular(0);
    CHECK_STR(loads[1], "EFF_REGULAR.PRS");
    CHECK_STR(loads[2], "CON_REGULAR_E.PRS");
    CHECK_STR(loads[3], "EXTRA.PRS");
}

TEST(the_us_loads_the_chao_text_of_its_language)
{
    static const char *const names[] = {
        "CHAO_HYOUJI.PRS", "CHAO_HYOUJI_E.PRS", "CHAO_HYOUJI_F.PRS",
        "CHAO_HYOUJI_S.PRS", "CHAO_HYOUJI_G.PRS"};
    int i;

    stage_act = STAGE_ACT(STAGE_ALIFE_SS, 0);
    for (i = 0; i < 5; i++) {
        forget();
        us_language_8c754bfc = i;
        texture_load_stage();
        CHECK_INT(load_count, 20);
        CHECK_STR(loads[3], names[i]);
    }
    forget();
    us_language_8c754bfc = 5;
    texture_load_stage();
    CHECK_INT(load_count, 19);
    CHECK_STR(loads[3], "GARDEN00_OBJECT.PRS");
}

TEST(the_us_loads_the_races_objects_of_its_language)
{
    static NJS_TEXLIST objects;
    static struct texture_pvm race[] = {
        {"OBJ_AL_RACE", &objects}, {NULL, NULL}, {NULL, NULL},
        {"OTHER", &objects},       {NULL, NULL},
    };

    stage_act = STAGE_ACT(STAGE_COUNT - 1, 0);
    stage_pvms[STAGE_COUNT - 1] = race;
    texture_load_stage();
    CHECK_STR(loads[0], "OBJ_AL_RACE.PRS");
    forget();
    us_language_8c754bfc = 2;
    texture_load_stage();
    CHECK_STR(loads[0], "OBJ_AL_RACE_E.PRS");
    CHECK_STR(loads[1], "OTHER.PRS");
}

TEST(the_us_swaps_a_texture_of_its_language_for_the_load)
{
    static NJS_TEXNAME textures[2] = {{"b32ascii.pvr", 0, 0}, {"other", 0, 0}};
    static NJS_TEXLIST texlist = {textures, 2};
    static struct texture_pvm unnamed[] = {{NULL, &texlist}, {NULL, NULL}};

    character_pvms[0] = unnamed;
    us_language_8c754bfc = 0;
    texture_load_character(0);
    CHECK_STR(last_name, "b32ascii_j.pvr");
    CHECK_STR(textures[0].filename, "b32ascii.pvr");
    CHECK_STR(textures[1].filename, "other");
    character_users[0] = 0;
    us_language_8c754bfc = 1;
    texture_load_character(0);
    CHECK_STR(last_name, "b32ascii.pvr");
}

static char *seen[2];

/* the 63rd and 64th names, as the load sees them */
static void see(NJS_TEXLIST *texlist)
{
    seen[0] = texlist->textures[62].filename;
    seen[1] = texlist->textures[63].filename;
}

TEST(the_us_swaps_63_textures_at_most)
{
    static NJS_TEXNAME textures[64];
    static NJS_TEXLIST texlist = {textures, 64};
    int i;

    for (i = 0; i < 64; i++) {
        textures[i].filename = "b32ascii.pvr";
    }
    us_language_8c754bfc = 0;
    loading = see;
    texture_load_texlist(&texlist);
    CHECK_STR(seen[0], "b32ascii_j.pvr");
    CHECK_STR(seen[1], "b32ascii.pvr");
    for (i = 0; i < 64; i++) {
        CHECK_STR(textures[i].filename, "b32ascii.pvr");
    }
}
#endif

/* the stages */

TEST(a_module_takes_the_lists_in_its_place_with_it)
{
    static NJS_TEXNAME names[8];
    static NJS_TEXLIST row[4];
    const Uint8 *at = (const Uint8 *)&row[1];
    const Uint8 *names_at = (const Uint8 *)&names[2];
    const struct {
        const Uint8 *start, *end;
        Bool taken;
    } spans[] = {
        {at - 8, at, FALSE},
        {at - 8, at + 1, TRUE},
        {at + sizeof row[1] - 1, at + sizeof row[1] + 8, TRUE},
        {at + sizeof row[1], at + sizeof row[1] + 8, FALSE},
        {names_at - 8, names_at, FALSE},
        {names_at - 8, names_at + 1, TRUE},
        {names_at + (3 * sizeof names[0]) - 1,
         names_at + (3 * sizeof names[0]) + 8, TRUE},
        {names_at + (3 * sizeof names[0]), names_at + (4 * sizeof names[0]),
         FALSE},
    };
    unsigned i;

    row[1].textures = &names[2];
    row[1].nbTexture = 3;
    for (i = 0; i < sizeof spans / sizeof spans[0]; i++) {
        forget();
        stage_texlists[0] = &row[1];
        stage_texlists[1] = NULL;
        texture_release_stage_within(spans[i].start, spans[i].end);
        CHECK_INT(release_count, spans[i].taken);
        CHECK_PTR(stage_texlists[0], spans[i].taken ? NULL : &row[1]);
    }
}

/* each stage whose lists are here, but not in a module */
TEST(a_stages_first_four_take_the_slots)
{
    static const Uint8 stages[] = {
        STAGE_HIGHWAY,
        STAGE_MOUNTAIN,
        STAGE_SKY_DECK,
        STAGE_RUIN,
        STAGE_FINAL,
        STAGE_STATION_SQUARE,
        36,
        37,
        STAGE_ALIFE_SS,
        STAGE_ALIFE_SS + 1,
        STAGE_ALIFE_SS + 2,
    };
    struct texture_pvm *pvm;
    unsigned i;
    int j;

    for (i = 0; i < sizeof stages; i++) {
        forget();
        stage_act = STAGE_ACT(stages[i], 1);
        pvm = stage_pvms[stages[i]];
        texture_load_stage();
        CHECK(named(pvm, 4) > 1);
        for (j = 0; j < 4; j++) {
            CHECK_PTR(texlist_slots[1 + j], pvm[j].texlist);
        }
        CHECK_INT(texture_has_primary_stage_texlist(), pvm[0].texlist != NULL);
        current = NULL;
        CHECK_INT(texture_set_stage(), pvm[0].texlist != NULL);
        CHECK_PTR(current, pvm[0].texlist);
        texture_release_stage();
        CHECK_INT(release_count, load_count + list_count);
        CHECK_INT(texture_has_primary_stage_texlist(), FALSE);
        CHECK_INT(texture_set_stage(), FALSE);
        texture_release_stage();
        CHECK_INT(release_count, load_count + list_count);
    }
}

TEST(a_stage_without_lists_clears_the_last_ones)
{
    stage_act = STAGE_ACT(STAGE_HIGHWAY, 0);
    texture_load_stage();
    forget();
    stage_act = STAGE_ACT(11, 0);
    texture_load_stage();
    CHECK_INT(load_count, 0);
    CHECK_INT(texture_has_primary_stage_texlist(), FALSE);
    texture_release_stage();
    CHECK_INT(release_count, 0);
}

TEST(the_sunk_egg_carrier_takes_its_other_list)
{
    static NJS_TEXLIST up, sea;

    egg_carrier_pvms[0].name = "UP";
    egg_carrier_pvms[0].texlist = &up;
    egg_carrier_sea_pvms[0].name = "SEA";
    egg_carrier_sea_pvms[0].texlist = &sea;
    stage_act = STAGE_ACT(STAGE_EGG_CARRIER, 0);
    texture_load_stage();
    CHECK_STR(loads[0], "UP.PRS");
    sunk = TRUE;
    texture_load_stage();
    CHECK_STR(loads[1], "SEA.PRS");
    CHECK_PTR(texlist_slots[1], &sea);
    /* only there */
    forget();
    stage_act = STAGE_ACT(STAGE_HIGHWAY, 0);
    texture_load_stage();
    CHECK_STR(loads[0], "OBJ_HIGHWAY.PRS");
}

TEST(a_load_over_a_modules_lists_releases_those)
{
    static struct {
        NJS_TEXLIST list;
        NJS_TEXNAME names[2];
    } room[4];
    static NJS_TEXNAME far_names[2];
    static NJS_TEXLIST far = {far_names, 2};
    const Uint8 *start = (const Uint8 *)&room[1];
    int i;

    for (i = 0; i < 4; i++) {
        room[i].list.textures = room[i].names;
        room[i].list.nbTexture = 2;
        stage_texlists[i] = &room[i].list;
    }
    /* a list outside whose names lie within */
    far.textures = room[2].names;
    stage_texlists[4] = &far;
    texture_release_stage_within(start, start + (2 * sizeof room[0]));
    CHECK_INT(release_count, 3);
    CHECK_PTR(given_back[0], &room[1].list);
    CHECK_PTR(given_back[1], &room[2].list);
    CHECK_PTR(given_back[2], &far);
    CHECK_PTR(stage_texlists[0], &room[0].list);
    CHECK_PTR(stage_texlists[1], &room[3].list);
    CHECK_PTR(stage_texlists[2], NULL);
    /* the ends just touching take nothing */
    texture_release_stage_within((Uint8 *)&room[1], (Uint8 *)&room[3]);
    CHECK_INT(release_count, 3);
    /* a byte is enough */
    texture_release_stage_within((Uint8 *)&room[3], (Uint8 *)&room[3] + 1);
    CHECK_INT(release_count, 4);
}

/* the acts */

/* give the modules' acts lists of their own */
static NJS_TEXLIST module_lists[8];

static void fill_modules(void)
{
    int i, j;

    for (i = 0; act_list[i] != NULL; i++) {
        struct act_textures *act = act_list[i];

        if (act == &chaos7_act_textures) {
            static struct texture_pvm chaos7[1] = {
                {"CHAOS7", &module_lists[0]}};

            act->stage_act = STAGE_ACT(STAGE_CHAOS7, 0);
            act->count = 1;
            act->pvms = chaos7;
        }
        for (j = 0; j < act->count; j++) {
            if (act->pvms[j].texlist == NULL) {
                act->pvms[j].name = "MODULE";
                act->pvms[j].texlist = &module_lists[j % 8];
            }
        }
    }
}

TEST(an_acts_lists_load_for_its_first_user)
{
    int i;

    fill_modules();
    for (i = 0; act_list[i] != NULL; i++) {
        struct act_textures *act = act_list[i];
        char path[32];

        forget();
        CHECK_INT(texture_act_in_use(act->stage_act), FALSE);
        CHECK_INT(texture_load_act(act->stage_act), TRUE);
        CHECK_INT(load_count, act->count);
        sprintf(path, "%s.PRS", act->pvms[act->count - 1].name);
        CHECK_STR(loads[load_count - 1], path);
        CHECK_INT(texture_act_in_use(act->stage_act), TRUE);
        CHECK_INT(texture_load_act(act->stage_act), TRUE);
        CHECK_INT(load_count, act->count);
        CHECK_INT(act->users, 2);
        CHECK_INT(texture_release_act(act->stage_act), TRUE);
        CHECK_INT(release_count, 0);
        CHECK_INT(texture_release_act(act->stage_act), TRUE);
        CHECK_INT(release_count, act->count);
        CHECK_PTR(given_back[0], act->pvms[0].texlist);
        CHECK_INT(texture_act_in_use(act->stage_act), FALSE);
    }
    CHECK(i > 50);
}

TEST(an_act_without_lists_is_refused)
{
    CHECK_INT(texture_load_act(STAGE_ACT(STAGE_HIGHWAY, 0)), FALSE);
    CHECK_INT(texture_act_in_use(STAGE_ACT(STAGE_HIGHWAY, 0)), FALSE);
    CHECK_INT(texture_release_act(STAGE_ACT(STAGE_HIGHWAY, 0)), FALSE);
    CHECK_INT(load_count + release_count, 0);
}

TEST(all_acts_release_at_once)
{
    fill_modules();
    stage_act = STAGE_ACT(STAGE_RUIN, 0);
    texture_load_act(STAGE_ACT(STAGE_BEACH, 1));
    texture_load_act(STAGE_ACT(STAGE_BEACH, 1));
    texture_load_act(STAGE_ACT(STAGE_MYSTIC_RUINS, 0));
    texture_load_act(STAGE_ACT(STAGE_CHAOS7, 0));
    texture_release_acts();
    CHECK_INT(release_count, 4);
    CHECK_PTR(given_back[0], &beach_land1_texlist);
    CHECK_PTR(given_back[3], &mr_train_texlist);
    CHECK_INT(texture_act_in_use(STAGE_ACT(STAGE_BEACH, 1)), FALSE);
    /* Chaos 7's record is read only in its own stage */
    CHECK_INT(chaos7_act_textures.users, 1);
    stage_act = STAGE_ACT(STAGE_CHAOS7, 0);
    texture_release_acts();
    CHECK_INT(release_count, 5);
    CHECK_INT(chaos7_act_textures.users, 0);
}

TEST(chaos_7s_record_answers_for_no_other_act)
{
    /* another module's bytes in its place */
    chaos7_act_textures.stage_act = STAGE_ACT(STAGE_HIGHWAY, 0);
    chaos7_act_textures.count = 99;
    CHECK_INT(texture_load_act(STAGE_ACT(STAGE_HIGHWAY, 0)), FALSE);
    CHECK_INT(load_count, 0);
}

/* the files */

TEST(a_pvm_fills_a_list_by_position)
{
    static NJS_TEXNAME textures[4] = {{"a", 1, 1}, {"b", 1, 1}, {"c", 1, 1}};
    static NJS_TEXLIST texlist = {textures, 3};

    loaded_textures = 5;
    loaded_address = 0x1000;
    file_size = 2049;
    texture_load_pvm("NAME", &texlist);
    CHECK_STR(loads[0], "NAME.PRS");
    CHECK_INT(textures[2].texaddr, 0x1002);
    CHECK_INT(textures[2].attr, 0x42);
    CHECK_STR(textures[0].filename, "a");
    CHECK_INT(textures[3].texaddr, 0);
    CHECK_PTR(read_to, WORK_AREA_END - 4096);
    CHECK_PTR(packed, read_to);
    CHECK_PTR(unpacked_to, WORK_AREA);
    CHECK_INT(tries_asked, 3);
    CHECK_INT(closes, 1);
    /* an archive of fewer leaves the rest what an earlier one gave */
    loaded_textures = 1;
    loaded_address = 0x2000;
    texture_load_pvm("NAME", &texlist);
    CHECK_INT(textures[0].texaddr, 0x2000);
    CHECK_INT(textures[1].texaddr, 0x1001);
}

TEST(a_file_opens_by_the_third_try)
{
    static NJS_TEXLIST texlist;

    failures = 2;
    texture_load_pvm("NAME", &texlist);
    CHECK_INT(opens, 3);
    CHECK_INT(load_count, 1);
}

TEST(a_file_that_wont_open_ends_the_game)
{
    static NJS_TEXLIST texlist;

    failures = 3;
    CHECK_ENDS(texture_load_pvm("NAME", &texlist), "OPEN");
    CHECK_STR(last_name, "NAME.PRS");
    CHECK_INT(opens, 3);
}

TEST(a_file_without_a_size_ends_the_game)
{
    static NJS_TEXLIST texlist;

    unsized = TRUE;
    CHECK_ENDS(texture_load_pvm("NAME", &texlist), "SIZE");
}

TEST(a_whole_named_file_loads_by_the_modules_area)
{
    static NJS_TEXNAME textures[512] = {{"a", 0, 0}, {"b", 0, 0}};
    static NJS_TEXLIST texlist = {textures, 512};

    loaded_textures = 2;
    loaded_address = 0x3000;
    file_size = 2048;
    failures = 2;
    texture_load_prs_file("WHOLE.PRS", &texlist);
    CHECK_STR(loads[0], "WHOLE.PRS");
    CHECK_PTR(read_to, WORK_AREA - 2048);
    CHECK_PTR(packed, read_to);
    CHECK_PTR(unpacked_to, MODULE_AREA);
    CHECK_INT(textures[0].texaddr, 0x3000);
    CHECK_INT(textures[1].texaddr, 0x3001);
    CHECK_INT(closes, 1);
}

TEST(a_whole_named_file_that_wont_open)
{
    static NJS_TEXLIST texlist;

    failures = 3;
#ifdef SA_US
    CHECK_INT(texture_load_prs_file("WHOLE.PRS", &texlist), -1);
    CHECK_INT(opens, 3);
#else
    CHECK_ENDS(texture_load_prs_file("WHOLE.PRS", &texlist), "OPEN");
#endif
}

TEST(a_whole_named_file_without_a_size)
{
#ifndef SA_US
    static NJS_TEXLIST texlist;

    unsized = TRUE;
    CHECK_ENDS(texture_load_prs_file("WHOLE.PRS", &texlist), "SIZE");
#endif
}

#ifdef SA_US
TEST(the_us_reads_a_whole_named_file_up_to_three_times)
{
    static NJS_TEXLIST texlist;
    int bad;

    file_size = 2048;
    for (bad = 0; bad <= 4; bad++) {
        bad_reads = bad;
        reads = 0;
        texture_load_prs_file("WHOLE.PRS", &texlist);
        CHECK_INT(reads, bad < 3 ? bad + 1 : 3);
        CHECK_PTR(packed, read_to); /* unpacked all the same */
    }
}
#endif
