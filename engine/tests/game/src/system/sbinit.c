/* hardware and SDK start and stop, src/system/sbinit.c: the order of the
 * starts and stops, the heap at main memory's last megabyte, the buffers'
 * alignment, the GD file system's tries and the errors that exit at once,
 * and each release's directory size */
#include "check.h"

#include <setjmp.h>
#include <string.h>

#include "system/sbinit.c"

/* ---- collaborators: each records its turn ------------------------------- */

static char calls[512];

static void called(const char *name)
{
    strcat(calls, name);
    strcat(calls, " ");
}

Uint8 *_BSG_END = (Uint8 *)0x8c4567e0;

static void *heap_start;
static Uint32 heap_size;
static Int ninja_args[3];
static void *pad_buffers[2];
static Sint32 pad_logic = -1;
static Sint32 gd_results[16];
static int gd_tries;
static Sint32 gd_args[2];
static void *gd_buffers[2];
static char gd_dir[16];
static jmp_buf booted;

void _builtin_set_imask(int mask)
{
    called(mask == IMASK_ALL ? "mask" : mask == 0 ? "unmask" : "imask?");
}

void syHwInit(void)
{
    called("hw");
}

void syHwInit2(void)
{
    called("hw2");
}

void cache_ram_init(void)
{
    called("cache");
}

void syMallocInit(void *heap, Uint32 size)
{
    called("malloc");
    heap_start = heap;
    heap_size = size;
}

void njInitSystem(Int mode, Int frame, Int count)
{
    called("ninja");
    ninja_args[0] = mode;
    ninja_args[1] = frame;
    ninja_args[2] = count;
}

void pdInitPeripheral(Sint32 logic, void *recvbuf, void *sendbuf)
{
    called("pad");
    pad_logic = logic;
    pad_buffers[0] = recvbuf;
    pad_buffers[1] = sendbuf;
}

Sint32 syRtcInit(void)
{
    called("rtc");
    return 0;
}

Sint32 gdFsInit(Sint32 max_open, void *gdfs_work, Sint32 max_dirent,
                void *dirbuf)
{
    called("gd");
    gd_args[0] = max_open;
    gd_args[1] = max_dirent;
    gd_buffers[0] = gdfs_work;
    gd_buffers[1] = dirbuf;
    return gd_results[gd_tries++];
}

Sint32 gdFsChangeDir(const char *name)
{
    called("cd");
    strncpy(gd_dir, name, sizeof gd_dir - 1);
    return GDD_ERR_OK;
}

void gdFsFinish(void)
{
    called("gd_finish");
}

void syRtcFinish(void)
{
    called("rtc_finish");
}

void pdExitPeripheral(void)
{
    called("pad_finish");
}

void njExitSystem(void)
{
    called("ninja_finish");
}

void syMallocFinish(void)
{
    called("malloc_finish");
}

void syHwFinish(void)
{
    called("hw_finish");
}

void syBtExit(void)
{
    called("boot");
    longjmp(booted, 1);
}

#define STARTS "mask hw cache malloc ninja hw2 pad rtc unmask "
#define STOPS                                                                  \
    "gd_finish rtc_finish pad_finish ninja_finish malloc_finish hw_finish "    \
    "mask "

/* sbInitSystem, back from syBtExit's exit */
static Bool start(void)
{
    if (setjmp(booted) != 0) {
        return FALSE;
    }
    sbInitSystem(0x10, 3, 2);
    return TRUE;
}

static Uint32 low32(const void *p)
{
    return (Uint32)(size_t)p;
}

/* ---- cases -------------------------------------------------------------- */

TEST(start_in_order_and_enter_the_directory)
{
    CHECK_INT(start(), TRUE);
    CHECK_STR(calls, STARTS "gd cd ");
    CHECK_STR(gd_dir, "SONICADV");
    CHECK_INT(ninja_args[0], 0x10);
    CHECK_INT(ninja_args[1], 3);
    CHECK_INT(ninja_args[2], 2);
    CHECK_INT(pad_logic, PDD_PLOGIC_ACTIVE);
}

TEST(heap_is_main_memorys_last_megabyte)
{
    start();
    CHECK_INT((Uint32)(size_t)heap_start, 0x8cf00000U);
    CHECK_INT(heap_size, 0x100000);
    /* in the region _BSG_END lies in: P2's uncached addresses */
    _BSG_END = (Uint8 *)0xac0fffe0;
    start();
    CHECK_INT((Uint32)(size_t)heap_start, 0xacf00000U);
    /* the low bits of _BSG_END don't move it */
    _BSG_END = (Uint8 *)0x8cffffff;
    start();
    CHECK_INT((Uint32)(size_t)heap_start, 0x8cf00000U);
}

TEST(gd_buffers_are_aligned_past_their_starts)
{
    start();
    CHECK_INT(gd_args[0], GD_FILES);
#ifdef SA_US
    CHECK_INT(gd_args[1], 2100);
#else
    CHECK_INT(gd_args[1], 1920);
#endif
    /* past the start by 1 to 32 bytes, so the rest still fits. ALIGN_32
     * works on 32-bit addresses: on a 64-bit host only the low 32 bits of
     * the address it gives are the buffer's */
    CHECK_INT(low32(gd_buffers[0]) % 32, 0);
    CHECK_INT(low32(gd_buffers[1]) % 32, 0);
    CHECK(low32(gd_buffers[0]) - low32(gd_work) >= 1);
    CHECK(low32(gd_buffers[0]) - low32(gd_work) <= 32);
    CHECK(low32(gd_buffers[1]) - low32(gd_directory) >= 1);
    CHECK(low32(gd_buffers[1]) - low32(gd_directory) <= 32);
    /* the pads take their buffers as they are */
    CHECK_PTR(pad_buffers[0], pad_recv_buffer);
    CHECK_PTR(pad_buffers[1], pad_send_buffer);
}

TEST(align_32_moves_on_even_when_aligned)
{
    CHECK_INT((size_t)ALIGN_32(0x1000), 0x1020);
    CHECK_INT((size_t)ALIGN_32(0x1001), 0x1020);
    CHECK_INT((size_t)ALIGN_32(0x101f), 0x1020);
    CHECK_INT((size_t)ALIGN_32(0x1020), 0x1040);
}

TEST(gd_retries_other_errors)
{
    gd_results[0] = -1;
    gd_results[1] = -2;
    gd_results[2] = GDD_ERR_OK;
    CHECK_INT(start(), TRUE);
    CHECK_INT(gd_tries, 3);
    CHECK_STR(calls, STARTS "gd gd gd cd ");
}

TEST(gd_succeeding_on_the_last_try)
{
    int i;

    for (i = 0; i < 7; i++) {
        gd_results[i] = -1;
    }
    gd_results[7] = GDD_ERR_OK;
    CHECK_INT(start(), TRUE);
    CHECK_INT(gd_tries, 8);
}

TEST(gd_eight_failures_exit_to_the_boot_rom)
{
    int i;

    for (i = 0; i < 9; i++) {
        gd_results[i] = -1;
    }
    CHECK_INT(start(), FALSE);
    CHECK_INT(gd_tries, 8);
    CHECK_STR(calls, STARTS "gd gd gd gd gd gd gd gd " STOPS "boot ");
}

TEST(gd_open_tray_or_changed_disc_exits_at_once)
{
    static const Sint32 fatal[] = {GDD_ERR_TRAYOPEND, GDD_ERR_UNITATTENT};
    int i;

    for (i = 0; i < 2; i++) {
        calls[0] = '\0';
        gd_tries = 0;
        gd_results[0] = -1;
        gd_results[1] = fatal[i];
        CHECK_INT(start(), FALSE);
        CHECK_INT(gd_tries, 2);
        CHECK_STR(calls, STARTS "gd gd " STOPS "boot ");
    }
}

TEST(stop_in_reverse_and_mask_everything)
{
    sbExitSystem();
    CHECK_STR(calls, STOPS);
}
