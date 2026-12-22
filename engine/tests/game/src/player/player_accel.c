/* src/player/player.c's tests of the accelerations each mode works out:
 * every one swept across speeds that cross each of the character's
 * thresholds, ground levels, sticks, ground flags and headings, for three
 * characters. each sweep folds what the step leaves into one fingerprint a
 * speed, pinned below, so any change to a branch or a constant shows at the
 * speed it touches. the sense of the main ones is checked by hand too */
#include "check.h"

#include <math.h>

/* the host's atan2f, by its double, rounded once: the pins below were taken
 * with Windows' C library, which agrees with it, and glibc's atan2f differs
 * from both in the last bit for one of the slope sweep's headings (character
 * 0 at speed -0.5), which turns its angle by one */
float atan2f(float y, float x)
{
    return (float)atan2((double)y, (double)x);
}

#include "player/player.c"

#include "player_fakes.h"

#include "player_sweep.h"

/* fold fn's step for every case at each character and speed, into
 * out[character * SPEEDS + speed] */
static void sweep(accel_fn *fn, Uint32 *out)
{
    static const Angle angs[] = {0, 0x2400};
    static const Float sides[] = {0.0F, 0.7F};
    int c;
    int s;

    for (c = 0; c < CHARACTERS; c++) {
        for (s = 0; s < SPEEDS; s++) {
            Uint32 hash = 2166136261U;
            int l;

            for (l = 0; l < LEVELS; l++) {
                int k;

                for (k = 0; k < STICKS; k++) {
                    int g;

                    for (g = 0; g < GROUNDS; g++) {
                        int a;

                        for (a = 0; a < 4; a++) {
                            struct player *record = sweep_start(
                                characters[c], speeds[s], levels[l], k,
                                grounds[g], angs[a & 1], sides[a >> 1]);

                            fn(&work, &motion, record);
                            hash = fold_step(hash, record);
                        }
                    }
                }
            }
            out[(c * SPEEDS) + s] = hash;
        }
    }
}

static __attribute__((unused)) void print_sweep(const char *name, accel_fn *fn)
{
    Uint32 got[CHARACTERS * SPEEDS];
    int i;

    sweep(fn, got);
    printf("%s:", name);
    for (i = 0; i < CHARACTERS * SPEEDS; i++) {
        printf(" 0x%08x,", (unsigned)got[i]);
    }
    printf("\n");
}

static void check_sweep(accel_fn *fn, const Uint32 *pinned)
{
    Uint32 got[CHARACTERS * SPEEDS];
    int i;
    Bool same = TRUE;

    sweep(fn, got);
    for (i = 0; i < CHARACTERS * SPEEDS; i++) {
        if (got[i] != pinned[i]) {
            printf("character %d at speed %g: 0x%08x, pinned 0x%08x\n",
                   characters[i / SPEEDS], (double)speeds[i % SPEEDS],
                   (unsigned)got[i], (unsigned)pinned[i]);
            same = FALSE;
        }
    }
    if (!same) {
        printf("all:");
        for (i = 0; i < CHARACTERS * SPEEDS; i++) {
            printf(" 0x%08x,", (unsigned)got[i]);
        }
        printf("\n");
    }
    CHECK_INT(same, TRUE);
}

TEST(the_ground_on_path_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0x2e8b6ad5, 0xe9871409, 0x79436c1c, 0xec49f86e, 0xf5fd0322, 0xdbc47291,
        0xc9b6baa5, 0xd827154d, 0x35594e41, 0x76d635a6, 0x79e58a38, 0xbbe5b434,
        0xa2447227, 0x27ffe9ed, 0xe30f6a50, 0x129e32b4, 0xce6fafa9, 0x1827d6c2,
        0x3901cd69, 0xf3bb35ec, 0x7ca74270, 0xe3c2d175, 0x2fa6311e, 0x8261a5de,
        0x04143581, 0xe0221ad7, 0x7e0f723d, 0x7f820a76, 0x00d04d93, 0xb647d302,
        0xb643c345, 0x5640382c, 0x431b4e07, 0xfa0ef691, 0x5fab6eba, 0xec83b3f7,
        0x8ee2c70c, 0x541fa008, 0xd7ac9233, 0xabc6956d, 0xe8e53291, 0x8ff20d30,
        0x3d003390, 0x813c4b98, 0xd0a67dbe, 0x59fcd0de, 0x40e7aeaf, 0xaa46ea0c,
        0x9fedbbfc, 0x375736d5, 0x3a7da6c2, 0xab3aab92, 0x5e61652a, 0x1f104db7,
    };

    check_sweep(ground_on_path, pinned);
}

TEST(the_stick_on_path_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0xa9ee73a9, 0x56e71ed1, 0xd3b38702, 0xf188c851, 0x1bbd0de5, 0x1e0f8c95,
        0x01b516ed, 0xb7e52065, 0x1253f379, 0x742e78b5, 0xf1fc7055, 0xfc691ff9,
        0xc2fd3b25, 0x18c04f21, 0x7f787ff9, 0x96669081, 0x0e2b8405, 0xb6e1f405,
        0xa9ee73a9, 0x56e71ed1, 0xd3b38702, 0xf188c851, 0x1bbd0de5, 0x1e0f8c95,
        0x01b516ed, 0xb7e52065, 0x1253f379, 0x742e78b5, 0xf1fc7055, 0xfc691ff9,
        0xc2fd3b25, 0x18c04f21, 0x7f787ff9, 0x96669081, 0x0e2b8405, 0xb6e1f405,
        0xa9ee73a9, 0x56e71ed1, 0xd3b38702, 0xf188c851, 0x1bbd0de5, 0x1e0f8c95,
        0x01b516ed, 0xb7e52065, 0x1253f379, 0x742e78b5, 0xf1fc7055, 0xfc691ff9,
        0xc2fd3b25, 0x18c04f21, 0x7f787ff9, 0x96669081, 0x0e2b8405, 0xb6e1f405,
    };

    check_sweep(stick_on_path, pinned);
}

TEST(the_path_accel_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0xfe9927ad, 0xdc7ca9e5, 0xeff1e825, 0x5a94204d, 0x10e9e7fd, 0xef77bacd,
        0x51033435, 0xbe6f0ea5, 0xda763f0d, 0x6b4bf52d, 0x7c9e6b4d, 0x2b465ffd,
        0xd9af0d4d, 0x4f45b4b5, 0xe64bb82d, 0xf3fa7d5d, 0xb3d6512d, 0x14b23ead,
        0x81d7416d, 0xd0e89ba5, 0x88e50dfd, 0x6a12fc1d, 0xb8950cbd, 0xe7f4e3ad,
        0x6eaf3545, 0xc7fb8eb5, 0x68d3b355, 0xda5c0b15, 0xd7e52e35, 0x27e5ad45,
        0xabea7ab5, 0x524e058d, 0xcf0fbc75, 0xef85795d, 0x75e40edd, 0x8ea6f19d,
        0xfd553bed, 0xf3b2d355, 0x1b0feb0d, 0x413f1765, 0x72e0f1b5, 0xdc153905,
        0x8e82f60d, 0xe1a98d3d, 0xcfe21355, 0x87a096c5, 0x6feb7de5, 0x2eac5c5d,
        0xe370dbed, 0xdda730cd, 0x49fffc25, 0x5c6735d5, 0x39644565, 0xcba2b85d,
    };

    check_sweep(path_accel, pinned);
}

TEST(the_path_apply_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0x31d2c6e5, 0xdd7a0945, 0xc09840a5, 0xf86985e5, 0x995d37c5, 0x6bfe80c5,
        0xf7def325, 0x43f285e5, 0x9ec2cbe5, 0x14726925, 0x594f22c5, 0x0ea1c685,
        0x5e6d5625, 0xb27864a5, 0x858fab85, 0x7db0ab05, 0x191372e5, 0x93c0bc85,
        0x31d2c6e5, 0xdd7a0945, 0xc09840a5, 0xf86985e5, 0x995d37c5, 0x6bfe80c5,
        0xf7def325, 0x43f285e5, 0x9ec2cbe5, 0x14726925, 0x594f22c5, 0x0ea1c685,
        0x5e6d5625, 0xb27864a5, 0x858fab85, 0x7db0ab05, 0x191372e5, 0x93c0bc85,
        0x31d2c6e5, 0xdd7a0945, 0xc09840a5, 0xf86985e5, 0x995d37c5, 0x6bfe80c5,
        0xf7def325, 0x43f285e5, 0x9ec2cbe5, 0x14726925, 0x594f22c5, 0x0ea1c685,
        0x5e6d5625, 0xb27864a5, 0x858fab85, 0x7db0ab05, 0x00a7e0e5, 0x1e25bae5,
    };

    check_sweep(path_apply, pinned);
}

TEST(the_ground_cling_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0x54647bac, 0xd4b3e36a, 0xc3543d25, 0x0a323616, 0x59325b68, 0xab675956,
        0xd287b59d, 0x7fec001d, 0x8967d112, 0xc1f3d275, 0x191ef39a, 0x169fb15e,
        0x3ce3ea5e, 0x3d096879, 0x000999db, 0xe9cc7e58, 0x72759b47, 0x1cc1f3d3,
        0x7c064600, 0x4bc5a86e, 0x901ec919, 0xc7ebcd5f, 0xf1995e30, 0x2e66f2dc,
        0xb85c8a54, 0x02499f90, 0x04ec2246, 0x8d55362a, 0x23ca65a6, 0x3b45b020,
        0x77435676, 0xd2023e2e, 0x2e6e617a, 0x738d5079, 0xb86640f2, 0xdc6e0f0a,
        0xf98d8258, 0x4129c3ce, 0xf8818c34, 0x7435d93d, 0x0e41cd87, 0xdd9913c8,
        0xe77817bb, 0xa05834a0, 0xda94b430, 0xff5907c3, 0xde67eec8, 0x31184def,
        0xb7da9a63, 0x90c31735, 0x03c0b028, 0xfbff28e5, 0x663b04b8, 0xd9f59ec9,
    };

    check_sweep(ground_cling, pinned);
}

TEST(the_stick_cling_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0x89ff4b1a, 0x34c76f86, 0x07e5d89e, 0x6cd6e99b, 0x1347d5b0, 0xaf0f52b2,
        0xe5200a42, 0x83b07e54, 0xb1ca39c9, 0x60a62afe, 0x9159f1e6, 0xc9937bd8,
        0x3651c51a, 0x2a90bc26, 0x58487252, 0x5ce25d14, 0xf9a963aa, 0xc17052b2,
        0x89ff4b1a, 0x34c76f86, 0x07e5d89e, 0x6cd6e99b, 0x1347d5b0, 0xaf0f52b2,
        0xe5200a42, 0x83b07e54, 0xb1ca39c9, 0x60a62afe, 0x9159f1e6, 0xc9937bd8,
        0x3651c51a, 0x2a90bc26, 0x58487252, 0x5ce25d14, 0xf9a963aa, 0xc17052b2,
        0x89ff4b1a, 0x34c76f86, 0x07e5d89e, 0x6cd6e99b, 0x1347d5b0, 0xaf0f52b2,
        0xe5200a42, 0x83b07e54, 0xb1ca39c9, 0x60a62afe, 0x9159f1e6, 0xc9937bd8,
        0x3651c51a, 0x2a90bc26, 0x58487252, 0x5ce25d14, 0xf9a963aa, 0xc17052b2,
    };

    check_sweep(stick_cling, pinned);
}

TEST(the_ground_level_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0x899a7d45, 0x7bc011b9, 0x9eb3a575, 0xaab61a81, 0x9862b9c9, 0xf3e492f8,
        0xb086bf54, 0xedef893d, 0x17774f84, 0xd9c0f35d, 0xf4a001d4, 0x80b38fb4,
        0x9f1f0f4d, 0xa7ec095c, 0x854fb510, 0x394328b8, 0xf113b92d, 0xf3c5bf54,
        0xc990cb5d, 0xdf3ace49, 0xadd37491, 0x4961814d, 0xb8600fbd, 0x0eab2839,
        0xad2d4bed, 0x02929c01, 0x0d551cd9, 0x01b6e271, 0x694521bd, 0x00764be1,
        0x0f33213d, 0x4d7ee151, 0x7acca7a5, 0xe1a47589, 0x290d7255, 0xf854eabd,
        0xeb987f8d, 0xcdca430d, 0xc8697705, 0xdb96cc95, 0x61298f95, 0xdbf65004,
        0x8568d91c, 0xc75b3a35, 0xf829b8e0, 0x36ca52e9, 0xc0d71b40, 0xb8051b74,
        0x5466f43d, 0xc1f9986c, 0xff045eac, 0x66a06160, 0x5cc249b1, 0x1ddbf2cc,
    };

    check_sweep(ground_level, pinned);
}

TEST(the_ground_event_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0x8febe6c5, 0xef14cca5, 0x1eec0135, 0x43c2d4c5, 0x0e3deb85, 0xd44a9a45,
        0x3b616515, 0x8f77dfa5, 0x3cb9f3c5, 0x933a0965, 0x69ee9a25, 0x7ee6bbc5,
        0x70a84d65, 0x55dec205, 0x5f94eaa5, 0x621abdc5, 0x932e06a5, 0x9c0b8fe5,
        0x2306f045, 0xcefb83c5, 0x7622e5f5, 0x421434b5, 0x604184f5, 0x06d2cf75,
        0x03119945, 0x0896ae25, 0x1c3578a5, 0x22071405, 0x20da1a75, 0xf6dd0315,
        0x51b16ac5, 0x50c59205, 0xd4ab3085, 0x2a472585, 0x473a5695, 0x40fe3e45,
        0x432588f5, 0x109eb9a5, 0x4ee1e745, 0x558f48c5, 0xd76aee95, 0xcf1b4905,
        0x4d4fc615, 0x8c089025, 0x44ed2265, 0xaa855b45, 0x5c2a6485, 0xc7ceb585,
        0x80442b65, 0x39552145, 0xe4530a65, 0x40613665, 0xefc944a5, 0xbad50405,
    };

    check_sweep(ground_event, pinned);
}

TEST(the_air_event_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0x9ac16c85, 0x8e87aab5, 0xd4cb3845, 0x37a43245, 0x90548405, 0xf74e64b5,
        0x43f14db5, 0x8ba8d805, 0x633b8f15, 0x34f53595, 0x589c6b45, 0xe07bad45,
        0x2249f305, 0x15156135, 0xeb51a0b5, 0x16a5d885, 0x636de305, 0x93aab185,
        0xc809c885, 0x14baa6d5, 0xa0c70145, 0xa7eeffc5, 0x3bbd1885, 0x26075e75,
        0xcff7ed15, 0xf81d0e85, 0x944cb695, 0xa1d5a795, 0x3522c8c5, 0xacdc7145,
        0x120a5305, 0x14f7edf5, 0x66dafc75, 0xc3fdc985, 0xb0b41d05, 0x5ec0a685,
        0x3ba22c45, 0x037d1015, 0xc35b46c5, 0x1a51b4c5, 0xae9c1f85, 0x51040c15,
        0x74b13b75, 0x06df12c5, 0x851844f5, 0x34123115, 0x4d4a4c05, 0x79409645,
        0x53ff6805, 0xc4045195, 0x01eaaed5, 0xe6e526e5, 0x75d9fac5, 0x6f844e05,
    };

    check_sweep(air_event, pinned);
}

TEST(the_board_slow_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0xb5d5aba9, 0xc6e27efe, 0x65ae4642, 0xb7359b3e, 0xb583bf6a, 0xc11fc8a6,
        0xe259e83d, 0xdaa2ad6d, 0xd8fe267d, 0xdee5ff0d, 0x0cd9c6ed, 0xf80b76dd,
        0x03ef506d, 0xee5f64fd, 0xe3d6f31d, 0xedc62201, 0x93dbff05, 0xc621d69d,
        0x9b3fd4e8, 0x1b4392e9, 0xcda4f2ae, 0x051a9bf6, 0xf1aaa96a, 0x0f69669a,
        0x7e3544a1, 0xc4cf81c1, 0x5538e061, 0x55f90d71, 0x3d361641, 0x35187101,
        0x274af1ad, 0x7a2cd3f1, 0xbd4051a1, 0xd040769d, 0x93933ad5, 0x31edc7f5,
        0x9e4db3a3, 0x1e719b9c, 0x0996b79f, 0x0ab1a346, 0xe4cb245e, 0xc6a33ac1,
        0xc6df0681, 0x7489b511, 0xebb26361, 0x19b71711, 0x0466cc11, 0x00104f21,
        0xeff68d11, 0xbe5289d1, 0x9b852ad1, 0xfa0a1801, 0x2c4791dd, 0x8620a211,
    };

    check_sweep(board_slow, pinned);
}

TEST(the_board_fast_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0xb5d5aba9, 0xc6e27efe, 0x65ae4642, 0xb7359b3e, 0xb583bf6a, 0xc11fc8a6,
        0xe259e83d, 0xdaa2ad6d, 0xd8fe267d, 0xdee5ff0d, 0x0cd9c6ed, 0xf80b76dd,
        0x939a59fd, 0x80566fdd, 0xfe0ed93d, 0x4e5ee2ad, 0x93dbff05, 0xc621d69d,
        0x9b3fd4e8, 0x1b4392e9, 0xcda4f2ae, 0x051a9bf6, 0xf1aaa96a, 0x0f69669a,
        0x7e3544a1, 0xc4cf81c1, 0x5538e061, 0x55f90d71, 0x3d361641, 0x35187101,
        0xa4d43a81, 0xc32d9d31, 0x64ef5201, 0x3129e301, 0x93933ad5, 0x31edc7f5,
        0x9e4db3a3, 0x1e719b9c, 0x0996b79f, 0x0ab1a346, 0xe4cb245e, 0xc6a33ac1,
        0xc6df0681, 0x7489b511, 0xebb26361, 0x19b71711, 0x0466cc11, 0x00104f21,
        0x1a8ec941, 0x7d30d291, 0x6a53a481, 0x905d4111, 0x2c4791dd, 0x8620a211,
    };

    check_sweep(board_fast, pinned);
}

TEST(the_air_off_ground_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0x656f56c6, 0x21404160, 0x4653f55a, 0xdaa08922, 0x72bf7c43, 0xb6c11078,
        0x33ddf57d, 0xb0c73c4b, 0x34d1b215, 0x790d56ca, 0xc249c729, 0x15c5bb88,
        0xcba52b8f, 0xb8a7e09b, 0x081c744d, 0x7185736f, 0xbda90217, 0xf13cddbe,
        0x7715cffa, 0x43ace39c, 0xb623fdca, 0x8c7679e6, 0xf757c3db, 0x924ee914,
        0xd486d7e1, 0x759087df, 0xcbac53d9, 0x202c8616, 0x363ad5f1, 0xa5c0fe50,
        0x79091497, 0xdb00985b, 0xd79119d9, 0xd3e43457, 0x651dc847, 0xb6948a0a,
        0xdb852452, 0x8313f10c, 0x6a39918a, 0x9e112fac, 0x0c10f247, 0xd6b9fdc5,
        0x0608aa8f, 0x58137e4d, 0x32f6d080, 0x2ac78d36, 0xbad76414, 0xfa739d92,
        0xc07cee0a, 0xdcee809b, 0xa4945bb6, 0xc29a2b28, 0x3e435a91, 0xacff26ea,
    };

    check_sweep(air_off_ground, pinned);
}

/* ---- the sense of the ground and the air, by hand --------------------------
 */

/* Sonic on level ground, heading along x, with no accel of the motion's */
static struct player *level_start(Float speed)
{
    struct player *record =
        sweep_start(CHARACTER_SONIC, speed, 1.0F, 0, 0, 0, 0.0F);

    motion.accel.x = motion.accel.y = motion.accel.z = 0.0F;
    record->contact->normal.x = 0.0F;
    record->contact->normal.y = 1.0F;
    record->contact->normal.z = 0.0F;
    record->ground_normal.x = 0.0F;
    collision.hit = NULL;
    return record;
}

TEST(standing_still_on_level_ground_the_grip_holds_the_player)
{
    struct player *record = level_start(0.0F);

    player_accel_ground(&work, &motion, record);
    CHECK(record->accel.x == 0.0F);
    CHECK(record->accel.z == 0.0F);
    /* gravity, as the player faces: straight down */
    CHECK_NEAR(record->accel.y, -0.08F, 1e-6F);
    CHECK(motion.drive == 0.0F);
}

TEST(let_go_on_level_ground_the_drag_slows_the_player)
{
    struct player *record = level_start(1.0F);

    player_accel_ground(&work, &motion, record);
    /* the drag, with the resistance of the speed below top speed none */
    CHECK_NEAR(record->accel.x, -0.06F, 1e-6F);
    record = level_start(-1.0F);
    player_accel_ground(&work, &motion, record);
    /* backward, the drag pushes ahead, and the resistance pulls back */
    CHECK_NEAR(record->accel.x, 0.06F + (-0.008F * -1.0F), 1e-6F);
}

TEST(the_stick_ahead_speeds_the_player_up_by_its_ground_accel)
{
    struct player *record = level_start(0.0F);

    pad_sticks[0].stroke = 1.0F;
    player_accel_ground(&work, &motion, record);
    CHECK_NEAR(record->accel.x, 0.05F, 1e-6F);
    CHECK_NEAR(motion.drive, 0.05F, 1e-6F);
    CHECK_INT(motion.aim.y, 0);
    /* a light push from still, under 0.4 of the trot speed, still counts */
    record = level_start(0.1F);
    pad_sticks[0].stroke = 0.3F;
    player_accel_ground(&work, &motion, record);
    CHECK_NEAR(motion.drive, 0.3F * 0.05F, 1e-6F);
    /* but not once at a trot */
    record = level_start(0.3F);
    pad_sticks[0].stroke = 0.3F;
    player_accel_ground(&work, &motion, record);
    CHECK(motion.drive == 0.0F);
}

/* a stick far off the heading from still turns the player on the spot,
 * with no push */
TEST(from_still_a_stick_off_the_heading_turns_without_a_push)
{
    struct player *record = level_start(0.0F);

    pad_sticks[0].stroke = 1.0F;
    pad_sticks[0].ang = 0x3000;
    player_accel_ground(&work, &motion, record);
    CHECK(motion.drive == 0.0F);
    CHECK_INT(motion.aim.y, 0x3000);
    CHECK(work.ang.y != 0);
}

/* past top speed on level ground, pushed, the resistance grows by 1.7 */
TEST(past_top_speed_the_resistance_grows)
{
    struct player *record = level_start(4.0F);

    pad_sticks[0].stroke = 1.0F;
    player_accel_ground(&work, &motion, record);
    CHECK_NEAR(record->accel.x,
               (1.7F * (-0.008F * (4.0F - 3.0F))) + (0.4F * 0.05F), 1e-6F);
}

/* the ground's mode moves to its own for clinging and level ground, and
 * for an event's */
TEST(the_ground_hands_cling_level_and_event_ground_on)
{
    struct player *record = level_start(1.0F);
    Uint32 hashes[3];
    int i;

    for (i = 0; i < 3; i++) {
        record = level_start(1.0F);
        if (i == 0) {
            record->ground_flags = WORLD_CLING;
        } else if (i == 1) {
            record->ground_flags = WORLD_NO_SLOPE;
        } else {
            work.flags |= PLAYER_EVENT_DRIVEN;
        }
        player_accel_ground(&work, &motion, record);
        hashes[i] = fold_step(2166136261U, record);
    }
    record = level_start(1.0F);
    record->ground_flags = WORLD_CLING;
    player_accel_cling(&work, &motion, record);
    CHECK_INT(fold_step(2166136261U, record), hashes[0]);
    record = level_start(1.0F);
    record->ground_flags = WORLD_NO_SLOPE;
    player_accel_level(&work, &motion, record);
    CHECK_INT(fold_step(2166136261U, record), hashes[1]);
    record = level_start(1.0F);
    work.flags |= PLAYER_EVENT_DRIVEN;
    player_accel_ground_event(&work, &motion, record);
    CHECK_INT(fold_step(2166136261U, record), hashes[2]);
}

TEST(in_the_air_let_go_the_aim_is_the_heading)
{
    struct player *record = level_start(1.0F);

    work.flags = 0;
    work.ang.y = 0x1234;
    motion.aim.y = 0;
    player_accel_air(&work, &motion, record);
    CHECK_INT(motion.aim.y, 0x1234);
    /* gravity and the air's resistance alone */
    CHECK_NEAR(record->accel.x, -0.028F, 1e-6F);
}

TEST(in_the_air_the_stick_steers_brakes_or_turns)
{
    struct player *record = level_start(1.0F);

    work.flags = 0;
    pad_sticks[0].stroke = 1.0F;
    player_accel_air(&work, &motion, record);
    CHECK_NEAR(record->accel.x, -0.028F + 0.031F, 1e-6F);
    /* falling, it steers twice as hard */
    record = level_start(1.0F);
    work.flags = 0;
    motion.speed.y = -1.0F;
    pad_sticks[0].stroke = 1.0F;
    player_accel_air(&work, &motion, record);
    CHECK_NEAR(record->accel.x, -0.028F + 0.062F, 1e-6F);
    /* fast, the stick pulled back brakes */
    record = level_start(2.0F);
    work.flags = 0;
    pad_sticks[0].stroke = 0.5F;
    pad_sticks[0].ang = (Angle)0x8000;
    player_accel_air(&work, &motion, record);
    CHECK_NEAR(record->accel.x, (-0.028F * 2.0F) + (-0.17F * 0.5F), 1e-6F);
    /* slow, off the heading, it only turns */
    record = level_start(1.0F);
    work.flags = 0;
    pad_sticks[0].stroke = 1.0F;
    pad_sticks[0].ang = 0x2000;
    player_accel_air(&work, &motion, record);
    CHECK_NEAR(record->accel.x, -0.028F, 1e-6F);
    CHECK_INT(motion.aim.y, 0x2000);
}

/* ---- the sweeps, pinned: one fingerprint for each character, Sonic, Amy
 * and Big, at each speed ------------------------------------------------- */

TEST(the_ground_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0x082de771, 0xaecc4979, 0x26d7e37c, 0xe6fdbf49, 0xb2066b69, 0x965d406f,
        0x8f93cd3f, 0x35d4cde6, 0xade2c342, 0xfa0c71f8, 0x9f66727c, 0xf59d4563,
        0x9dfd5844, 0xc089d472, 0x21909a4c, 0x9892f265, 0x5cedcc71, 0x5c1d366e,
        0xc1bf99d9, 0x80f457ad, 0x5ba80b38, 0x7a4a3cc3, 0x9fdcf2b4, 0xa94b052c,
        0x2c11b2a8, 0x5e86e945, 0x56db8c14, 0x03ed862e, 0xa45b5ead, 0xfaf593ef,
        0x48a2933b, 0x923d4b80, 0x723b5f69, 0xa56291ef, 0x4f88e725, 0xb43c2562,
        0xc941cbeb, 0x98b0bf7d, 0xa9cb5399, 0x6b1e0687, 0x28bae88b, 0x7d946624,
        0xc7d3f7f8, 0xe93919b1, 0x1171e653, 0x93c3672d, 0xb9eafed9, 0xf19f7b5e,
        0x9132f5aa, 0x4a4cebc8, 0xeb3090b9, 0xacbcff30, 0xdada3670, 0xbc391571,
    };

    check_sweep(player_accel_ground, pinned);
}

TEST(the_air_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0xb5a509c4, 0xc1a7c2dc, 0x361a5f5f, 0x943cb0fb, 0x64b76780, 0xd62badfc,
        0x3ffe081f, 0x002f9872, 0x429ca793, 0xe1848930, 0x7ae52a64, 0x0f732277,
        0x466c1da2, 0xc28c4bd7, 0xf0ae553b, 0xf4ddef48, 0xbe649379, 0x284753c8,
        0xaf6d2144, 0x0e096f3c, 0x4c0f055f, 0x8157cf7b, 0x87156ee0, 0x4a8547bc,
        0x6ddee53f, 0x7fb10692, 0x5722fc33, 0x26d18250, 0xdc26c544, 0xcdac8b97,
        0x7bd88fc2, 0xe33ec837, 0x09d7425b, 0x7bfa0548, 0xab52ec59, 0x641e8c48,
        0xc526d4dc, 0xdadfd1d0, 0xa617d233, 0x28ba8b53, 0xa4a131f8, 0xded5f418,
        0x2c82d2bf, 0x2b33ab6e, 0xd63931d3, 0x1a6aaef4, 0x6551a91c, 0x9467e997,
        0x5b443dc2, 0xcf720c6b, 0x3893652f, 0x337e0d3c, 0xb9cb4129, 0xf7dcdeac,
    };

    check_sweep(player_accel_air, pinned);
}

TEST(the_push_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0x61685011, 0x098c42b5, 0x8f774c25, 0x568468f5, 0x0e279545, 0x7b265ba5,
        0x7ec405c1, 0xebd45fc5, 0x2018da55, 0xf4293981, 0x3fea6fb1, 0xde8348bd,
        0x9ad88e19, 0x1077e675, 0xdba820c9, 0x62e14279, 0x29c0fc21, 0xa5e3c38d,
        0x541c8ec9, 0x14988589, 0xe8390499, 0x4ed19a41, 0x157b5ce5, 0xefdc8379,
        0xbfd7a955, 0x5b52a27d, 0xd3c9b9e1, 0x7c6359ad, 0x615c073d, 0x43d488c5,
        0x6b5c8535, 0x3e8b7cc9, 0xabccce65, 0xa96378c1, 0x1aa68869, 0x3c652639,
        0xb9729071, 0x78911539, 0x3e3341b1, 0x9dbcfe55, 0xd4a3c8f1, 0x4fc38f91,
        0x4c0175f9, 0x7cdb4b19, 0xedd8c6b9, 0xccb71699, 0x740dcd8d, 0xbf337a0d,
        0xf3cb4f75, 0xf80fae99, 0xb59cbb8d, 0xb1c87951, 0x0d37f199, 0x43fec9cd,
    };

    check_sweep(player_accel_push, pinned);
}

TEST(the_fly_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0xe0d81ef1, 0x7e070201, 0x97825ddd, 0x8a8ad315, 0x0f3fb589, 0xc0cb262d,
        0xb971ae5d, 0x30510039, 0x5622a745, 0x76008895, 0x40046681, 0x4ee539ac,
        0x9910a59c, 0xe7a660a0, 0xf4c71504, 0x438cdef1, 0x3f567949, 0xc59beea9,
        0x9742c3f1, 0x14193281, 0xb61ee89d, 0xeb7234d5, 0xb5d5f189, 0x3546fd0d,
        0xce0a60fd, 0x73797899, 0x1623bba5, 0x2a434715, 0xdd9f2141, 0x3e73c22c,
        0x6beb58fc, 0x374f5180, 0x2eadef44, 0x15b0bed1, 0x716555e9, 0xe3d0d1a9,
        0x047db6f5, 0x03a33a59, 0x5f5fd22d, 0x450862ed, 0xb7ca29bd, 0xeb3c3375,
        0x622928f1, 0x500d2239, 0x52175d79, 0x79addefd, 0xdbce4a91, 0x07081d24,
        0xc72dbdf4, 0xf01600bc, 0x50dca688, 0x2ef22609, 0xb5a99695, 0xa2a99359,
    };

    check_sweep(player_accel_fly, pinned);
}

TEST(the_drive_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0x9b12a591, 0xc6427355, 0x385af6b1, 0x1d536925, 0x541b11e9, 0xeaed3c7d,
        0x92ea6935, 0xda010c5d, 0xddb86065, 0xe7e6fe91, 0x2dc68b49, 0x1656f6f9,
        0x59dc7bdd, 0xf83e5bd9, 0xcfe6cdcd, 0x7e56dd51, 0x3e00ce5d, 0x297e80ad,
        0xbedfda91, 0x4472ce8d, 0xc20c12c1, 0xcd290ddd, 0x8a4a39e9, 0x64e152b5,
        0x337295f5, 0xb123d4a5, 0xba817fcd, 0x2299e1f9, 0x145fb151, 0x36cfc531,
        0x04a8b0c5, 0x565975f9, 0x6a3cd5f5, 0x7b3931b1, 0xbe4e4fad, 0xa8f701ed,
        0x6e0e9b01, 0x5eeb619d, 0xc7a09d89, 0x748cd6a5, 0x74221e91, 0xc5ba7495,
        0x0d8bdf39, 0x6ee9d6f9, 0xf2af2fad, 0x5b8dc655, 0x608e2bf5, 0xdd9751e1,
        0xb47c2b89, 0xf5b4e6ad, 0x13ef928d, 0x8acd7905, 0x956da04d, 0x9d4bdc61,
    };

    check_sweep(player_accel_drive, pinned);
}

TEST(the_glide_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0x5fe1a2cd, 0xc05b82e1, 0x3d04fe31, 0x3cba28b1, 0xa5c87cb9, 0x4b1e4e3d,
        0x4f7507f5, 0xf9afe391, 0xccfbaa79, 0xb9584d3d, 0x9f667d45, 0x0eeffcd5,
        0xa249eb61, 0x297b8715, 0x18a74481, 0xb426f189, 0x052884c9, 0xf55087d9,
        0xcdb1c5e5, 0x01ae7775, 0x4ad8a4ad, 0x6b06c25d, 0x7e5e7f19, 0x2f3a7715,
        0x250dcff9, 0x261c6c89, 0x0956eb31, 0x6f87d86d, 0x3cded7a5, 0x389c85c5,
        0x19c86619, 0x8fb38e65, 0xb51cf861, 0xbfc48b2d, 0x5c8cc525, 0xbb189a8d,
        0xfad0a2ad, 0xc767a625, 0xb14084cd, 0x986c702d, 0x2b443651, 0xb121025d,
        0xabd6c45d, 0x4089a645, 0xe48e2a79, 0x642e279d, 0x6acdd2d9, 0xafdab19d,
        0xbfe83f09, 0x189167a9, 0xe27e5c19, 0x49b44cc1, 0x4300f4ad, 0x9e04dd79,
    };

    check_sweep(player_accel_glide, pinned);
}

TEST(the_climb_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0x2a5c323d, 0x632a1065, 0xa0bfb92d, 0xdf7a7f5d, 0x7cf1fb3d, 0x3c5e51b5,
        0x0bfaf3b5, 0x446da53d, 0xa2520e25, 0x5fc0be5d, 0xd1cb815d, 0x7095955d,
        0xb8e69f2d, 0x2f34a08d, 0xbb3cb5b5, 0x8271de05, 0x218c63a5, 0x461c75d5,
        0x2a5c323d, 0x632a1065, 0xa0bfb92d, 0xdf7a7f5d, 0x7cf1fb3d, 0x3c5e51b5,
        0x0bfaf3b5, 0x446da53d, 0xa2520e25, 0x5fc0be5d, 0xd1cb815d, 0x7095955d,
        0xb8e69f2d, 0x2f34a08d, 0xbb3cb5b5, 0x8271de05, 0x218c63a5, 0x461c75d5,
        0x2a5c323d, 0x632a1065, 0xa0bfb92d, 0xdf7a7f5d, 0x7cf1fb3d, 0x3c5e51b5,
        0x0bfaf3b5, 0x446da53d, 0xa2520e25, 0x5fc0be5d, 0xd1cb815d, 0x7095955d,
        0xb8e69f2d, 0x2f34a08d, 0xbb3cb5b5, 0x8271de05, 0x218c63a5, 0x461c75d5,
    };

    check_sweep(player_accel_climb, pinned);
}

TEST(the_wall_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0x16a2a736, 0xbcfe3b89, 0x3ac1edb6, 0xc8eea5aa, 0x16e689e5, 0x4cd1bdf3,
        0x183496a5, 0xaefbcbde, 0x460c1613, 0x0317c3bb, 0x2a96d34e, 0x95539ea6,
        0x7a956462, 0x1d5a74c7, 0x73a2f02b, 0xbfd0113e, 0xe7df4f16, 0x3d9c0472,
        0x8031ec7b, 0xe4f4223c, 0x25c8baa2, 0x761bc133, 0xbffc11d8, 0x41e6f6a6,
        0xd58f1edc, 0x7c7dd89f, 0x3191b46a, 0x9faa90aa, 0x8644473f, 0xded52deb,
        0x4b2c29f3, 0x895b7b72, 0x1f117e4e, 0x11b4c793, 0xbdc2fc7f, 0xa071d20b,
        0x8f068b9e, 0xfc5b2da5, 0xa1d6d306, 0x2e9019f6, 0x808b1af9, 0x392c21f3,
        0x04aa6c71, 0xd1b85efa, 0x20a21c1b, 0xf6f14967, 0xccc3602a, 0x7dad82d2,
        0x5bf9e532, 0x2242ff3b, 0x5132f793, 0xcc1b6036, 0x7cb504fa, 0x1359c68a,
    };

    check_sweep(player_accel_wall, pinned);
}

TEST(the_wall_idle_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0x78ce2b85, 0xc2ea0b75, 0xf1e5a0a5, 0x31146e05, 0xb5c03f25, 0xba6e6f55,
        0x7c1a9b35, 0xb3253e85, 0xc4a64055, 0x7bc87b95, 0x8431d8c5, 0x81dc3c45,
        0x0a836cc5, 0x1819d9b5, 0x616c00f5, 0x564f74a5, 0xb00750c5, 0x2445d305,
        0x6fe03b45, 0x0723ea95, 0xde686485, 0xee394cc5, 0x286e8ae5, 0x942634d5,
        0xa4081e15, 0x2a082d85, 0x0a083db5, 0x89d833d5, 0x47930fc5, 0x3ec71485,
        0xa82fd6c5, 0xf0d15155, 0x15255c35, 0xfc0ff4a5, 0x141cf985, 0x2d799205,
        0x450c2505, 0x11a188c5, 0x43ed9f85, 0xd4454cc5, 0xf4e751a5, 0xa9a96785,
        0xaa9e77c5, 0x30fc0cc5, 0x2091daa5, 0xdc8e4565, 0x6da9e405, 0x48720f85,
        0x0c73f8f5, 0x40c50845, 0x980306a5, 0xfdbc5855, 0xa0907ac5, 0x8cab9ab5,
    };

    check_sweep(player_accel_wall_idle, pinned);
}

TEST(the_board_air_sweep_keeps_its_fingerprints)
{
#ifdef SA_US
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0xe4d6c38d, 0x962eb981, 0x19fa8855, 0x687330f9, 0xeb384395, 0x515ffaed,
        0x522d20c5, 0x6ad62645, 0xa8c68921, 0x9e49a469, 0xd1662721, 0xd04fa798,
        0x0452d8bc, 0x3aaba44c, 0xd271227f, 0x52b22d6c, 0x0a25733a, 0x44f7cdbb,
        0x4ea9ce4d, 0xfdffdfe1, 0xfe0efb95, 0xa1b34e59, 0xb92804f5, 0xff75b00d,
        0x24e58845, 0x28f6ad05, 0xb1f6ed01, 0xc48baa89, 0x694cb661, 0x92f31558,
        0x3d7003dc, 0x069ae9cc, 0x1285b43f, 0x1bd5c30c, 0x980b215a, 0x475c0b5b,
        0xee868979, 0xcc31e52d, 0xae14c0f5, 0x91230541, 0x94d3928d, 0x2c438775,
        0x827898c1, 0x3f220245, 0x92517975, 0xbdbd07c1, 0xca00a841, 0x7abc3fac,
        0x1cdcccb0, 0x7e26a690, 0x18c5ac3b, 0x4308f5d0, 0xd6a3964a, 0x789fdbf7,
    };
#else
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0xa15342d5, 0xabb93ad9, 0xde599b1d, 0xa1fcf1d1, 0x90c5247d, 0x765a7145,
        0x522d20c5, 0x6ad62645, 0xa8c68921, 0x9e49a469, 0xd1662721, 0xd04fa798,
        0x0452d8bc, 0x3aaba44c, 0xd271227f, 0x52b22d6c, 0x0a25733a, 0x44f7cdbb,
        0x3f1469d5, 0xfa42c119, 0x6eb48dfd, 0x850789f1, 0x8b6b141d, 0xeff250e5,
        0x24e58845, 0x28f6ad05, 0xb1f6ed01, 0xc48baa89, 0x694cb661, 0x92f31558,
        0x3d7003dc, 0x069ae9cc, 0x1285b43f, 0x1bd5c30c, 0x980b215a, 0x475c0b5b,
        0xe5511aa1, 0x61ca5b85, 0x81b2795d, 0x72ed7ac9, 0xe8f94085, 0x2c438775,
        0x827898c1, 0x3f220245, 0x92517975, 0xbdbd07c1, 0xca00a841, 0x7abc3fac,
        0x1cdcccb0, 0x7e26a690, 0x18c5ac3b, 0x4308f5d0, 0xd6a3964a, 0x789fdbf7,
    };
#endif

    check_sweep(player_accel_board_air, pinned);
}

TEST(the_board_trick_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0xb1d6372c, 0xec7b4251, 0x243584d1, 0xc10144f7, 0x316cee6a, 0xd3ed853a,
        0xb29a5185, 0x8ce8605f, 0x85b80a67, 0xf4147f5b, 0xeb4581cf, 0x05190be0,
        0x50c92a30, 0x30537c68, 0x00dda3ef, 0xf14f0cf8, 0x54ad58da, 0x6ed52277,
        0x08c74f68, 0x56b9dc95, 0xd117465d, 0x1aba440b, 0xa037eca6, 0xf218794e,
        0x152c91e9, 0x6a44e3d3, 0x704f2fb3, 0x14c5913f, 0xb45e48e3, 0xde46248c,
        0xa2bdce14, 0x55753014, 0xf2de5363, 0x1bbe77e4, 0xc9694c1e, 0x0ad3a0c3,
        0xbbb61ffc, 0x708686d9, 0x9cc259e1, 0x7dbe78bf, 0x762dd872, 0x4db16892,
        0xbb02c7bd, 0xaa035acf, 0x1528bb6f, 0x316274fb, 0xfae1dc1f, 0xee9944d8,
        0xa25afc38, 0xb09e0b78, 0xd556b32f, 0x1c0cf078, 0x1faa200a, 0xfe473e5f,
    };

    check_sweep(player_accel_board_trick, pinned);
}

TEST(the_board_brake_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0xb89ff5e9, 0xfe5d4ef3, 0xce3b3ad4, 0x7cf192a6, 0x561aead6, 0xdca76eea,
        0x898ad578, 0x32ead21a, 0x62dcb4f1, 0x1447c482, 0xbe77371b, 0x07113ddc,
        0x40a2650b, 0xc85dab67, 0x15742e64, 0x1fd4499f, 0x85980eb3, 0x8d24e058,
        0x73d53d6a, 0xd1468384, 0x93c2ce29, 0x2c0dd6d7, 0xbc700707, 0x7e20cacd,
        0x08634093, 0x684807b5, 0x0978382e, 0xb266705b, 0xd2f1573c, 0x2db17c9b,
        0xa728387a, 0xa89b0b7c, 0x9bdf0310, 0x9e803af8, 0x512cadca, 0xab25124b,
        0xf44d7b51, 0x5d7e11ac, 0xa395596c, 0x60f1e4fc, 0xf7216f74, 0x8ff00f48,
        0xde5d2112, 0xa42bec48, 0x6f43d20f, 0x7aafac80, 0x0439d2c5, 0xc9a4abaa,
        0xf0254711, 0x9b1f466d, 0x05fadab1, 0xe2a99125, 0x613d676d, 0x44b923be,
    };

    check_sweep(player_accel_board_brake, pinned);
}

TEST(the_brake_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0x865f6519, 0x4eb8e71c, 0xeb307094, 0xcdbfc206, 0x7dd1bbaa, 0x2e559715,
        0x1f4969e2, 0x24597d2a, 0x6b0119bf, 0xdac8ebfc, 0xfcb60ae8, 0xa3e7ea5c,
        0xc4a277b0, 0x8dabe78f, 0x0e160588, 0xac06e53e, 0xd9065112, 0xee8e7c05,
        0x2a27f111, 0x40c56afc, 0x93f8500c, 0xa0fbd43e, 0x64dd8dce, 0x32451525,
        0x032cac3a, 0x75375292, 0x7c515ccf, 0xb4d0f4c4, 0xe678d12c, 0xc4a65314,
        0x008294e8, 0x50a29ae3, 0x23f577ec, 0x1befe926, 0x854e317a, 0xe07bb611,
        0xa6cd48e5, 0x4483913c, 0x0729e014, 0x5c9d2896, 0xc702cb86, 0xff8f3bbd,
        0x6889b116, 0x9d40619a, 0x68490d3f, 0x89ef5ba0, 0x54f8398c, 0xb35e3b24,
        0x38845f80, 0x553eb1b7, 0xcbaa6274, 0x35411aee, 0x04e8aa1a, 0x772a9a79,
    };

    check_sweep(player_accel_brake, pinned);
}

TEST(the_launched_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0x20358f45, 0xc82ca045, 0xa6d21d45, 0x48d45205, 0xbb84db05, 0x301b6285,
        0x6677a445, 0xce8085c5, 0xad9d9e85, 0xdc2d87c5, 0x13d35185, 0x4e184785,
        0x9c6f6eb5, 0x0b5b5f25, 0x8e2bb3e5, 0x4f80f2e5, 0x389a31e5, 0xfb3fbd65,
        0xc5f29335, 0x355b3775, 0x8851f305, 0x69d54175, 0x553deb75, 0x1b989095,
        0xcc2f6a55, 0xad89ea45, 0xc76b1ab5, 0xa72660f5, 0x3f2e8ca5, 0xe321e785,
        0x62b29ba5, 0x5f47bc85, 0x931eb2e5, 0x4664db05, 0xb6f8b715, 0x7d7c7a75,
        0x51e5a145, 0xd7aa48c5, 0xc82cd1c5, 0x09dbb0a5, 0x14e8cb45, 0xd1896c45,
        0x3b9f1d25, 0xb82e1c85, 0xdfd48325, 0x3c148d65, 0xdf40a665, 0xdbd8d4c5,
        0x32fd8065, 0x13e2bda5, 0x1818c525, 0x07ebc725, 0x3d3ee4e5, 0xa72806a5,
    };

    check_sweep(player_accel_launched, pinned);
}

TEST(the_roll_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0x43c02f05, 0xd0cda965, 0x06b83b65, 0xd0e1fb25, 0x5eef4b25, 0x36aea265,
        0xd6421285, 0xa63e1b05, 0x21a2df65, 0x74ee2a65, 0xe268fb25, 0xacb4e2e5,
        0xfa391c85, 0xd8d02b25, 0xcc095c85, 0x96ebe505, 0xf5131be5, 0xe4664185,
        0xd9855585, 0x4d5a8e25, 0x5b7d29e5, 0x2673eae5, 0x9964e1e5, 0x1bdde9a5,
        0x01903685, 0xc5b90085, 0x0e8e8a25, 0x2103e065, 0x3c94b5a5, 0x1d90f965,
        0x320fabc5, 0x65ab47a5, 0xcbf0aec5, 0x12216fc5, 0xd79cc665, 0x96b79fc5,
        0xf0122845, 0x28483825, 0x9c78eee5, 0x831e50e5, 0xaf1822c5, 0x79b45785,
        0x34c2ba65, 0x85fdb9e5, 0xf3f849e5, 0x0cc48085, 0xd0201085, 0x711a3f45,
        0x3832f725, 0x85658485, 0x484c5265, 0xfbbfce65, 0x917e6ec5, 0xfbfb68c5,
    };

    check_sweep(player_accel_roll, pinned);
}

TEST(the_gravity_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0xba043025, 0x0fb944a5, 0xae6ab625, 0x0048ca25, 0xe2d4a525, 0xa82258a5,
        0x26727625, 0x21d33065, 0x1e067f25, 0x6b562fa5, 0xd2ca7c25, 0x84bba525,
        0x355d2e25, 0x20273365, 0x49788da5, 0xa5105365, 0x613424e5, 0xf3b5e5e5,
        0x881d4725, 0x187991a5, 0xac748265, 0xfdf70e25, 0x87f6aa25, 0x54511025,
        0xdc59e125, 0x1e0b6625, 0x92e004e5, 0xd94c08a5, 0xaf93c8a5, 0xaad719e5,
        0x3d691be5, 0xbd181525, 0xc0c544a5, 0x116eaa65, 0x87b82ba5, 0xf450a2a5,
        0x528ecce5, 0xa093e425, 0x11f2a6e5, 0xcdb47a25, 0xdcc47425, 0xc5d740e5,
        0x989315a5, 0x2e71d4a5, 0xac5bff65, 0x25919865, 0xee0204a5, 0x2f77aa25,
        0xc0f71525, 0x942d18e5, 0xbcf97c25, 0x2a102625, 0xa3cf52e5, 0x2f3f8ee5,
    };

    check_sweep(player_accel_gravity, pinned);
}

TEST(the_slope_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0xcf80fcdd, 0xde46da69, 0x7a5d060d, 0xb77ac9ed, 0xedb4bafd, 0xf1b2f915,
        0x3b4301e5, 0x70b4ac05, 0xbd85970d, 0x8e6e2eed, 0x92a081c5, 0x82c64f8d,
        0xf13c7bbd, 0x8edfb5d1, 0x6e3d7b15, 0x15f3d52d, 0x1ba17639, 0x02cc2dad,
        0x3dff2171, 0x4b0e7e01, 0x75119435, 0x15f16a1d, 0x988b0ad9, 0x4ce95361,
        0x33781bc1, 0x601e0935, 0x0ea8e64d, 0x2e9bfd21, 0x0ed80311, 0xc81e2a7d,
        0xea21d999, 0xfe2fe1ed, 0x4b795611, 0x291a3819, 0x4961e46d, 0x5e918089,
        0x1dbcd605, 0x3e055455, 0xc3df85e9, 0x3509a965, 0x4b117b65, 0xe3c40135,
        0x887c5295, 0x12a6c275, 0xa307e325, 0x833a6575, 0x7736b075, 0x770e3bb5,
        0x8c5e0565, 0x0eff9985, 0x8f8fda65, 0x30443615, 0xb922cb55, 0x34f5a6e5,
    };

    check_sweep(player_accel_slope, pinned);
}

TEST(the_turn_upright_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0xcba85ec5, 0x9d7237a5, 0x943a0fc5, 0x4d1cb6c5, 0xff0be325, 0x2508c4a5,
        0xae2754c5, 0xbcdba685, 0xa8eb86c5, 0x3c7d03c5, 0x51b88505, 0x0df1a725,
        0xa17b4225, 0x6ab7ace5, 0xeccc7945, 0x240fffa5, 0xf190aaa5, 0xda173345,
        0xcba85ec5, 0x9d7237a5, 0x943a0fc5, 0x4d1cb6c5, 0xff0be325, 0x2508c4a5,
        0xae2754c5, 0xbcdba685, 0xa8eb86c5, 0x3c7d03c5, 0x51b88505, 0x0df1a725,
        0xa17b4225, 0x6ab7ace5, 0xeccc7945, 0x240fffa5, 0xf190aaa5, 0xda173345,
        0xcba85ec5, 0x9d7237a5, 0x943a0fc5, 0x4d1cb6c5, 0xff0be325, 0x2508c4a5,
        0xae2754c5, 0xbcdba685, 0xa8eb86c5, 0x3c7d03c5, 0x51b88505, 0x0df1a725,
        0xa17b4225, 0x6ab7ace5, 0xeccc7945, 0x240fffa5, 0xf190aaa5, 0xda173345,
    };

    check_sweep(player_turn_upright, pinned);
}

TEST(the_turn_to_wall_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0x49984fc5, 0xf61fc7c5, 0x7782dca5, 0xbb8a1395, 0x28668b05, 0x4d0773f5,
        0xc58f4d05, 0x68d8a015, 0x10396d65, 0xf65a4365, 0xb985ec35, 0x608630d5,
        0xd43c1555, 0x7641e7e5, 0x83c023d5, 0x8ed38705, 0xadc34f25, 0xda173345,
        0x49984fc5, 0xf61fc7c5, 0x7782dca5, 0xbb8a1395, 0x28668b05, 0x4d0773f5,
        0xc58f4d05, 0x68d8a015, 0x10396d65, 0xf65a4365, 0xb985ec35, 0x608630d5,
        0xd43c1555, 0x7641e7e5, 0x83c023d5, 0x8ed38705, 0xadc34f25, 0xda173345,
        0x49984fc5, 0xf61fc7c5, 0x7782dca5, 0xbb8a1395, 0x28668b05, 0x4d0773f5,
        0xc58f4d05, 0x68d8a015, 0x10396d65, 0xf65a4365, 0xb985ec35, 0x608630d5,
        0xd43c1555, 0x7641e7e5, 0x83c023d5, 0x8ed38705, 0xadc34f25, 0xda173345,
    };

    check_sweep(player_turn_to_wall, pinned);
}

TEST(the_turn_to_stick_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0x0a72cdb9, 0x8be30e45, 0x6889dad9, 0x06dbba51, 0xf69b36f9, 0xa555899d,
        0x977d473d, 0x01dbd045, 0xb0b56199, 0xa083ac05, 0xebb144cd, 0xba1ff541,
        0xbfd2b161, 0x8ab2e5dd, 0x1119caad, 0x1dea8f49, 0x2ce7b775, 0x61183991,
        0x0a72cdb9, 0x8be30e45, 0x6889dad9, 0x06dbba51, 0xf69b36f9, 0xa555899d,
        0x977d473d, 0x01dbd045, 0xb0b56199, 0xa083ac05, 0xebb144cd, 0xba1ff541,
        0xbfd2b161, 0x8ab2e5dd, 0x1119caad, 0x1dea8f49, 0x2ce7b775, 0x61183991,
        0x0a72cdb9, 0x8be30e45, 0x6889dad9, 0x06dbba51, 0xf69b36f9, 0xa555899d,
        0x977d473d, 0x01dbd045, 0xb0b56199, 0xa083ac05, 0xebb144cd, 0xba1ff541,
        0xbfd2b161, 0x8ab2e5dd, 0x1119caad, 0x1dea8f49, 0x2ce7b775, 0x61183991,
    };

    check_sweep(player_turn_to_stick, pinned);
}

TEST(the_turn_to_target_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0x0a72cdb9, 0x8be30e45, 0x6889dad9, 0x06dbba51, 0xf69b36f9, 0xa555899d,
        0x977d473d, 0x01dbd045, 0xb0b56199, 0xa083ac05, 0xebb144cd, 0xba1ff541,
        0xbfd2b161, 0x8ab2e5dd, 0x1119caad, 0x1dea8f49, 0x2ce7b775, 0x61183991,
        0x0a72cdb9, 0x8be30e45, 0x6889dad9, 0x06dbba51, 0xf69b36f9, 0xa555899d,
        0x977d473d, 0x01dbd045, 0xb0b56199, 0xa083ac05, 0xebb144cd, 0xba1ff541,
        0xbfd2b161, 0x8ab2e5dd, 0x1119caad, 0x1dea8f49, 0x2ce7b775, 0x61183991,
        0x0a72cdb9, 0x8be30e45, 0x6889dad9, 0x06dbba51, 0xf69b36f9, 0xa555899d,
        0x977d473d, 0x01dbd045, 0xb0b56199, 0xa083ac05, 0xebb144cd, 0xba1ff541,
        0xbfd2b161, 0x8ab2e5dd, 0x1119caad, 0x1dea8f49, 0x2ce7b775, 0x61183991,
    };

    check_sweep(player_turn_to_target, pinned);
}

TEST(the_apply_accel_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0x34439975, 0x9b2ff495, 0x4bd99dd5, 0xdab45849, 0x73cb1a4d, 0x65f10d39,
        0x06494495, 0x3e516445, 0xde124525, 0xb614e905, 0x81d46295, 0xc393e425,
        0x3626fd65, 0x74d9de15, 0x1486ea45, 0x66482bc5, 0x1b0f6725, 0x5e0dff45,
        0x34439975, 0x9b2ff495, 0x4bd99dd5, 0xdab45849, 0x73cb1a4d, 0x65f10d39,
        0x06494495, 0x3e516445, 0xde124525, 0xb614e905, 0x81d46295, 0xc393e425,
        0x3626fd65, 0x74d9de15, 0x1486ea45, 0x66482bc5, 0x1b0f6725, 0x5e0dff45,
        0x34439975, 0x9b2ff495, 0x4bd99dd5, 0xdab45849, 0x73cb1a4d, 0xe0ec5da5,
        0x06494495, 0x3e516445, 0xde124525, 0xb614e905, 0x81d46295, 0xc393e425,
        0x3626fd65, 0x74d9de15, 0x1486ea45, 0x66482bc5, 0x1b0f6725, 0x478b4435,
    };

    check_sweep(player_apply_accel, pinned);
}

TEST(the_apply_push_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0xc114b5e5, 0xe2ae2a05, 0xc1ee96a5, 0x2668f6e5, 0x46726b05, 0xb6c9eec5,
        0xcd6dcec5, 0x1ad00065, 0x7bcfcca5, 0x330b5c25, 0x46d201a5, 0xc3ca2cc5,
        0xe9f88fe5, 0x22d4bb65, 0x77517645, 0x05d704e5, 0xf84fd225, 0xf65c1545,
        0x03b15285, 0xe2ae2a05, 0xc1ee96a5, 0x2668f6e5, 0x46726b05, 0xb6c9eec5,
        0x9b662385, 0x37143965, 0x352a1ca5, 0x18904925, 0x62de4f25, 0x35ecf085,
        0x14a59d25, 0x93979125, 0x141a7085, 0xc11d42a5, 0xeff16fe5, 0xba6d9785,
        0x9f92b945, 0x7cd417c5, 0xc1ee96a5, 0x2668f6e5, 0x161fb665, 0x17fc6525,
        0x7340e6c5, 0xeb02e125, 0xb64d3365, 0x0f675765, 0x669960a5, 0xd97d58c5,
        0x82ec4e25, 0xc58644a5, 0x4307b0c5, 0x9479daa5, 0x74274925, 0xb38d2d45,
    };

    check_sweep(player_apply_push, pinned);
}

TEST(the_apply_climb_accel_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0x9d3e76c5, 0x272caf25, 0x40079ed5, 0x61602745, 0xd6e56285, 0xf9b36f05,
        0xda53b205, 0x0c28b9a5, 0x4f45f105, 0x516e77d5, 0xb5417145, 0x69602ec5,
        0x3ad752e5, 0x494457c5, 0xd3cc82a5, 0xfe9cb155, 0x8b815315, 0xe3e41805,
        0x9d3e76c5, 0x272caf25, 0x40079ed5, 0x61602745, 0xd6e56285, 0xf9b36f05,
        0xda53b205, 0x0c28b9a5, 0x4f45f105, 0x516e77d5, 0xb5417145, 0x69602ec5,
        0x3ad752e5, 0x494457c5, 0xd3cc82a5, 0xfe9cb155, 0x8b815315, 0xe3e41805,
        0x9d3e76c5, 0x272caf25, 0x40079ed5, 0x61602745, 0xd6e56285, 0xf9b36f05,
        0xda53b205, 0x0c28b9a5, 0x4f45f105, 0x516e77d5, 0xb5417145, 0x69602ec5,
        0x3ad752e5, 0x494457c5, 0xd3cc82a5, 0xfe9cb155, 0x8b815315, 0xe3e41805,
    };

    check_sweep(player_apply_climb_accel, pinned);
}

TEST(the_apply_glide_accel_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0xbfd8e335, 0x0e18a6f5, 0x7cc94555, 0xec924595, 0x97f4df85, 0xfc47d655,
        0x19072345, 0x8af41f45, 0xea84f1d5, 0x10e17435, 0xdf20dae5, 0xf534b845,
        0x3626fd65, 0x74d9de15, 0x1486ea45, 0x66482bc5, 0x1aa5f7a5, 0x5f022a65,
        0xbfd8e335, 0x0e18a6f5, 0x7cc94555, 0xec924595, 0x97f4df85, 0xfc47d655,
        0x19072345, 0x8af41f45, 0xea84f1d5, 0x10e17435, 0xdf20dae5, 0xf534b845,
        0x3626fd65, 0x74d9de15, 0x1486ea45, 0x66482bc5, 0x1aa5f7a5, 0x5f022a65,
        0xbfd8e335, 0x0e18a6f5, 0x7cc94555, 0xec924595, 0x97f4df85, 0xfc47d655,
        0x19072345, 0x8af41f45, 0xea84f1d5, 0x10e17435, 0xdf20dae5, 0xf534b845,
        0x3626fd65, 0x74d9de15, 0x1486ea45, 0x66482bc5, 0x1aa5f7a5, 0x5f022a65,
    };

    check_sweep(player_apply_glide_accel, pinned);
}

TEST(the_take_speed_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0xa5be1565, 0x9fc8a6c5, 0x9ae4e995, 0x9270e5f5, 0x8ac1eb55, 0x2c5da5c5,
        0x4dc57a85, 0x3c7e76b5, 0xf60b07f5, 0x428c35e5, 0x883353d5, 0xf0cc3e45,
        0x03ffcbe5, 0x34168135, 0x6a4f97c5, 0xa77d4b65, 0xd14f1915, 0xc451d4e5,
        0xa5be1565, 0x9fc8a6c5, 0x9ae4e995, 0x9270e5f5, 0x8ac1eb55, 0x2c5da5c5,
        0x4dc57a85, 0x3c7e76b5, 0xf60b07f5, 0x428c35e5, 0x883353d5, 0xf0cc3e45,
        0x03ffcbe5, 0x34168135, 0x6a4f97c5, 0xa77d4b65, 0xd14f1915, 0xc451d4e5,
        0xa5be1565, 0x9fc8a6c5, 0x9ae4e995, 0x9270e5f5, 0x8ac1eb55, 0x2c5da5c5,
        0x4dc57a85, 0x3c7e76b5, 0xf60b07f5, 0x428c35e5, 0x883353d5, 0xf0cc3e45,
        0x03ffcbe5, 0x34168135, 0x6a4f97c5, 0xa77d4b65, 0xd14f1915, 0xc451d4e5,
    };

    check_sweep(player_take_speed, pinned);
}

TEST(the_take_push_speed_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0x0dd81e25, 0xe2eb8985, 0x121b15f5, 0xbbea4f95, 0x995cc115, 0x87a1d245,
        0xa603e725, 0xb8a1aa75, 0xc83f6375, 0x6e798ba5, 0x5f6d35f5, 0xa28ef645,
        0xe728f3e5, 0x282b9275, 0x36a32cc5, 0x914715c5, 0xbcee3935, 0x6b403f25,
        0x0dd81e25, 0xe2eb8985, 0x121b15f5, 0xbbea4f95, 0x995cc115, 0x87a1d245,
        0xa603e725, 0xb8a1aa75, 0xc83f6375, 0x6e798ba5, 0x5f6d35f5, 0xa28ef645,
        0xe728f3e5, 0x282b9275, 0x36a32cc5, 0x914715c5, 0xbcee3935, 0x6b403f25,
        0x0dd81e25, 0xe2eb8985, 0x121b15f5, 0xbbea4f95, 0x995cc115, 0x87a1d245,
        0xa603e725, 0xb8a1aa75, 0xc83f6375, 0x6e798ba5, 0x5f6d35f5, 0xa28ef645,
        0xe728f3e5, 0x282b9275, 0x36a32cc5, 0x914715c5, 0xbcee3935, 0x6b403f25,
    };

    check_sweep(player_take_push_speed, pinned);
}

TEST(the_take_wall_speed_sweep_keeps_its_fingerprints)
{
    static const Uint32 pinned[CHARACTERS * SPEEDS] = {
        0xa5be1565, 0x9fc8a6c5, 0x9ae4e995, 0x9270e5f5, 0x8ac1eb55, 0x2c5da5c5,
        0x4dc57a85, 0x3c7e76b5, 0xf60b07f5, 0x428c35e5, 0x883353d5, 0xf0cc3e45,
        0x03ffcbe5, 0x34168135, 0x6a4f97c5, 0xa77d4b65, 0xd14f1915, 0xc451d4e5,
        0xa5be1565, 0x9fc8a6c5, 0x9ae4e995, 0x9270e5f5, 0x8ac1eb55, 0x2c5da5c5,
        0x4dc57a85, 0x3c7e76b5, 0xf60b07f5, 0x428c35e5, 0x883353d5, 0xf0cc3e45,
        0x03ffcbe5, 0x34168135, 0x6a4f97c5, 0xa77d4b65, 0xd14f1915, 0xc451d4e5,
        0xa5be1565, 0x9fc8a6c5, 0x9ae4e995, 0x9270e5f5, 0x8ac1eb55, 0x2c5da5c5,
        0x4dc57a85, 0x3c7e76b5, 0xf60b07f5, 0x428c35e5, 0x883353d5, 0xf0cc3e45,
        0x03ffcbe5, 0x34168135, 0x6a4f97c5, 0xa77d4b65, 0xd14f1915, 0xc451d4e5,
    };

    check_sweep(player_take_wall_speed, pinned);
}
