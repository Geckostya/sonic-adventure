/* modules/al_main/music.c: a Chao that plays the trumpet, plays the drum, or
 * sings */
#include "check.h"

#include "dice.h"

#define rand() dice()
#include "al_main/music.c"
#undef rand

#include "pet.h"

#include "props.h"

TEST(an_untaught_chao_plays_nothing)
{
    untaught = TRUE;
    begin(alife_trumpet, 13);
    pet_step(alife_trumpet, 3);
    CHECK_INT(minimal_asked, 3);
    begin(alife_drum, 9);
    pet_step(alife_drum, 1);
    begin(alife_sing, 5);
    pet_step(alife_sing, 1);
    CHECK_INT(PET->submode, 0);
    CHECK_INT(pet.motion.flags, 0);
    CHECK_INT(eyes_shown, -1);
    CHECK_FLOAT(dragged, 0.0F);
}

TEST(a_trumpet_plays_for_its_time)
{
    begin(alife_trumpet, 13);
    DICE(0.5);
    pet_step(alife_trumpet, 901);
    CHECK_INT(PET->submode, 1);
    CHECK_INT(pet.motion.id, 41);
    CHECK_INT(voices, 0);
    CHECK_INT(draws, 901);
    CHECK_PTR(drawn[0].what, &alife_trumpet_model);
    CHECK_INT(posed_node, 26);
    CHECK_INT(stub_calls("fun_0c90ca24"), 1);
    CHECK_FLOAT(dragged, 0.3F);
    CHECK_INT(mouth_shown, 0);
    pet_step(alife_trumpet, 1);
    CHECK_INT(PET->submode, 2);
    CHECK_INT(pet.motion.id, 6);
    pet_step(alife_trumpet, 5);
    CHECK_INT(draws, 902);
    CHECK_INT(PET->mode, 21);
    CHECK_INT(stub_calls("fun_0c90ca28"), 0);
    pet.motion.flags = MOTION_DONE;
    pet_step(alife_trumpet, 1);
    CHECK_INT(PET->mode, MODE_IDLE);
    CHECK_INT(PET->submode, 0);
    CHECK_INT(stub_calls("fun_0c90ca28"), 1);
}

TEST(a_trumpet_sounds_now_and_then)
{
    begin(alife_trumpet, 13);
    DICE(0.0);
    pet_step(alife_trumpet, 41);
    CHECK_INT(voices, 0);
    pet_step(alife_trumpet, 1);
    CHECK_INT(voices, 1);
    CHECK_INT(voice, SE_TRUMPET_2);
    CHECK_INT(eyes_shown, 2);
    pet.sound_timer = 41;
    DICE(0.21);
    pet_step(alife_trumpet, 1);
    CHECK_INT(voices, 1);
    DICE(0.1, 0.51);
    pet_step(alife_trumpet, 1);
    CHECK_INT(voices, 2);
    CHECK_INT(voice, SE_TRUMPET);
    CHECK_INT(pet.sound_timer, 0);
}

/* node 26 is posed 1 up, and the Chao's model faces along z */
TEST(a_trumpet_lies_at_its_mouth)
{
    begin(alife_trumpet, 13);
    pet_step(alife_trumpet, 1);
    CHECK_VEC(drawn[0].at, 1.0F - 0.5F, 2.0F + 1.0F - 0.2F, 3.0F, 1e-5F);
    CHECK_POPPED();
}

TEST(a_drum_starts_after_a_wait)
{
    begin(alife_drum, 9);
    DICE(0.5);
    pet_step(alife_drum, 62);
    CHECK_INT(PET->submode, 2);
    CHECK_INT(draws, 0);
    CHECK_INT(pet.motion.id, 138);
    CHECK_INT(stub_calls("fun_0c90ca20"), 1);
    CHECK_INT(stub_calls("fun_0c90ca24"), 1);
    pet_step(alife_drum, 1);
    CHECK_INT(draws, 2);
    CHECK_INT(posed_node, 4);
    CHECK_PTR(drawn[0].what, &dat_0ca4cc08);
    CHECK_PTR(drawn[1].what, &alife_drum_model);
    CHECK_VEC(drawn[0].at, 0.5F, 3.0F, 3.0F, 1e-5F);
    CHECK_VEC(drawn[1].at, 2.5F, 3.5F, 3.3F, 1e-5F);
    CHECK_POPPED();
    CHECK_INT(voices, 0);
    DICE(0.19);
    pet_step(alife_drum, 1);
    CHECK_INT(voice, SE_DRUM);
    CHECK_INT(pet.sound_timer, 0);
    DICE(0.21);
    pet_step(alife_drum, 300 - 63);
    CHECK_INT(voices, 1);
    CHECK_INT(PET->mode, 21);
    pet_step(alife_drum, 1);
    CHECK_INT(PET->mode, MODE_IDLE);
    CHECK_INT(stub_calls("fun_0c90ca28"), 1);
}

TEST(a_kind_chao_smiles_at_the_drum)
{
    begin(alife_drum, 9);
    pet_record.kind = 0;
    pet_step(alife_drum, 1);
    CHECK_INT(eyes_shown, -1);
    CHECK_INT(mouth_shown, 2);
    pet_record.kind = 1;
    pet_step(alife_drum, 1);
    CHECK_INT(eyes_shown, 2);
    CHECK_INT(mouth_shown, 1);
}

TEST(a_song_opens_and_shuts_its_mouth)
{
    int i;

    begin(alife_sing, 5);
    PET->tick = 0;
    DICE(0.5);
    for (i = 1; i < 200; i++) {
        mouth_shown = -1;
        pet_step(alife_sing, 1);
        CHECK_INT(mouth_shown, i % 80 == 0 ? -1 : i % 80 < 40 ? 3 : 0);
    }
    CHECK_INT(pet.motion.id, 85);
    CHECK_INT(eyes_shown, 2);
}

TEST(a_song_calls_out_and_ends)
{
    begin(alife_sing, 5);
    pet.sound_timer = 99;
    DICE(0.0, 0.03);
    pet_step(alife_sing, 1);
    CHECK_INT(voices, 1);
    CHECK_INT(voice, SE_SING);
    CHECK_INT(pet.sound_timer, 1);
    pet_step(alife_sing, 180);
    DICE(0.01, 0.5);
    pet_step(alife_sing, 1);
    CHECK_INT(voices, 2);
    CHECK_INT(voice, SE_SING_2);
    pet.sound_timer = 181;
    DICE(0.01, 0.6);
    pet_step(alife_sing, 1);
    CHECK_INT(voice, SE_SING);
    DICE(0.5);
    pet_step(alife_sing, 201 - 183);
    CHECK_INT(PET->mode, 21);
    pet_step(alife_sing, 1);
    CHECK_INT(PET->mode, MODE_IDLE);
}
