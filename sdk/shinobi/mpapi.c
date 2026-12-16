/* the Maple bus driver's start and stop, its frames' sending and receiving,
 * and its modes */
#include <kaede.h>
#include <machine.h>
#include <mpdrv.h>
#include <sg_xpt.h>
#include <shinobi.h>
#include <stdarg.h>
#include <stdio.h>
#ifdef SA_US
/* Kaede 1.45's driver state, which has two more words after gun_port, the
 * second the border colour a gun frame flashes (kdapi.c). received and all
 * after it lie 8 bytes further on than mpdrv.h, which follows 1.23, has them.
 * _mp and _mp_Context are read through this layout */
struct mp_context_145 {
    Uint32 tag_port;
    KDS_PORT port[MPDRV_PORTS];
    Uint32 tag_dev;
    struct maple_device device[KDD_DEV_MAX];
    Uint32 tag_info;
    KDS_DEVICEINFO info[KDD_DEV_MAX];
    Uint32 tag_enbl;
    char enable[KDD_DEV_MAX];
    Uint32 tag_stat;
    Sint32 gunmode;
    Uint32 gun_ports;
    Sint32 gun_port;
    Uint32 unk_fb8;
    Sint32 gun_border;
    Sint32 received;
    Uint32 sendbuf;
    Uint32 recvbuf;
    Uint32 *last_cmd;
    Uint8 unk_fd0[4];
    Uint8 *send_end;
    Sint32 last_cmd_words;
    Sint32 send_size;
    Sint32 next_seq;
    Uint32 tag_radr;
    Uint32 *recv_data[2][KDD_DEV_MAX];
    Uint8 *send_frame[2];
    void *last_send;
    Sint32 recv_side;
    Sint32 send_side;
    Uint32 tag_tout;
    Sint32 timeout;
    Sint32 swapmode;
    Sint32 debugmode;
    Sint32 nopcount;
    Sint32 speed;
    Uint32 tag_drqc;
    Uint32 dreqcount;
    Uint32 rootplay;
    Sint32 optimize;
    Sint32 nops;
    Sint32 recv_pending;
    Uint32 unk_10e4;
    Uint32 tag_func;
    volatile Sint32 *reg;
    Uint32 tag_end;
};
#define _mp (*(struct mp_context_145 **)&_mp)
#define _mp_Context (*(struct mp_context_145 *)&_mp_Context)
#endif

/* Maple bus registers, as word indices from _mp->reg. MAPLE_START reads 1
 * while a DMA runs, and a 1 written to it starts one */
enum {
    MAPLE_DMA_TABLE = 1,
    MAPLE_TRIGGER = 4,
    MAPLE_ENABLE = 5,
    MAPLE_START = 6,
    MAPLE_SYSTEM = 32,
    MAPLE_PROTECTION = 35
};

/* a MAPLE_PROTECTION value: the register's key, then the first and last
 * megabyte a DMA may reach, each as bits 20 to 26 of its address */
#define PROTECTION(key, first, last)                                           \
    (((Uint32)(key) << 16) | ((first) << 8) | (last))
/* the protection the driver sets: megabytes 0x40 to 0x4f, main memory from
 * 0x0c000000 to 0x0cffffff */
#define MAIN_MEMORY_ONLY PROTECTION(0x6155, 0x40, 0x4f)
/* the DMA table address mpdrv_exit sets on the idle bus, the start of the
 * last 64 KB of main memory */
#define IDLE_MEMORY 0x0cff0000

/* the boundary mpdrv_init rounds each buffer up to */
#define BUFFER_ALIGN 32
/* the base of the SH-4's P2 area, through which memory is reached uncached */
#define P2 0xa0000000

/* how long mpdrv_exit waits for a frame in transfer, and then for the bus
 * to stop, in CPU timer counts */
#define FRAME_WAIT 100000
#define STOP_WAIT 17000

#ifdef SA_US
/* the newer driver has no gun mode frames of its own (kdapi.c builds them),
 * so make_frame, make_gun_frame and receive_gun_frame are gone, and the
 * frame's NOPs come from mpdrv_optimize directly. mpdrv_init_ex takes a list
 * of devices with a receive buffer each */
static Sint32 make_full_frame(void);

/* the size of each device's response area on each side, and of each
 * device's share of a frame buffer */
#define RESPONSE_SIZE 0x400

/* the light gun's timeout, in units the send scales by 1000 / 20 */
extern Sint32 us_mp_gun_timeout_8c66d344;

void (*_mpdrv_dbg_out)(const char *str) = NULL;
static char debug_text[256];

Sint32 mpdrv_init(void *sendbuf, Sint32 sendsize, void *recvbuf,
                  Sint32 recvsize)
{
    Sint32 port;

    _mp = &_mp_Context;
    _mp->sendbuf = (Uint32)sendbuf;
    _mp->recvbuf = (Uint32)recvbuf;
    if (_mp->sendbuf & (BUFFER_ALIGN - 1)) {
        _mp->sendbuf += BUFFER_ALIGN;
        _mp->sendbuf &= ~(BUFFER_ALIGN - 1);
    }
    if (_mp->recvbuf & (BUFFER_ALIGN - 1)) {
        _mp->recvbuf += BUFFER_ALIGN;
        _mp->recvbuf &= ~(BUFFER_ALIGN - 1);
    }
    _mp->sendbuf |= P2;
    _mp->recvbuf |= P2;
    mpdrv_init_globals();
    for (port = 0; port < MPDRV_PORTS; port++) {
        if (_mp->enable[_mp_RootDeviceNo[port]]) {
            mpdrv_set_dreq_ns(_mp_RootDeviceNo[port]);
        }
    }
    mpdrv_set_end_ns();
    _mp->received = true;
    _mp->reg[MAPLE_PROTECTION] = MAIN_MEMORY_ONLY;
    _mp->reg[MAPLE_TRIGGER] = 0;
    _mp->reg[MAPLE_SYSTEM] = _mp->timeout | _mp->speed;
    _mp->reg[MAPLE_ENABLE] = 1;
    return 0;
}

/* start the driver for count devices, devices[i] with its responses in
 * recvbufs[i] (two 1 KB areas, one for each side). the frame buffers take
 * 1 KB for each device. root devices are enabled as 'r', others as 'e' */
Sint32 mpdrv_init_ex(const Sint32 *devices, void **recvbufs, void *sendbuf,
                     Sint32 count)
{
    Sint32 i;
    Uint32 buf;
    Sint32 dev;

    _mp = &_mp_Context;
    _mp->sendbuf = (Uint32)sendbuf;
    _mp->recvbuf = (Uint32)recvbufs;
    if (_mp->sendbuf & (BUFFER_ALIGN - 1)) {
        _mp->sendbuf += BUFFER_ALIGN;
        _mp->sendbuf &= ~(BUFFER_ALIGN - 1);
    }
    if (_mp->recvbuf & (BUFFER_ALIGN - 1)) {
        _mp->recvbuf += BUFFER_ALIGN;
        _mp->recvbuf &= ~(BUFFER_ALIGN - 1);
    }
    _mp->sendbuf |= P2;
    _mp->recvbuf |= P2;
    mpdrv_init_globals();
    for (i = 0; i < KDD_DEV_MAX; i++) {
        _mp->recv_data[0][i] = NULL;
        _mp->recv_data[1][i] = NULL;
    }
    for (i = 0; i < count; i++) {
        buf = (Uint32)recvbufs[i];
        if (buf & (BUFFER_ALIGN - 1)) {
            buf += BUFFER_ALIGN;
            buf &= ~(BUFFER_ALIGN - 1);
        }
        buf |= P2;
        dev = devices[i];
        _mp->recv_data[0][dev] = (Uint32 *)buf;
        buf += RESPONSE_SIZE;
        _mp->recv_data[1][dev] = (Uint32 *)buf;
    }
    _mp->send_frame[0] = (Uint8 *)_mp->sendbuf;
    _mp->send_frame[1] = (Uint8 *)(_mp->sendbuf + (count * RESPONSE_SIZE));
    _mp->last_cmd = (Uint32 *)_mp->send_frame[0];
    for (i = 0; i < KDD_DEV_MAX; i++) {
        _mp->enable[i] = 0;
    }
    for (i = 0; i < count; i++) {
        dev = devices[i];
        switch (dev) {
        case 0:
        case 6:
        case 12:
        case 18:
            _mp->enable[dev] = 'r';
            break;
        default:
            _mp->enable[dev] = 'e';
            break;
        }
    }
    for (i = 0; i < MPDRV_PORTS; i++) {
        if (_mp->enable[_mp_RootDeviceNo[i]]) {
            mpdrv_set_dreq_ns(_mp_RootDeviceNo[i]);
        }
    }
    mpdrv_set_end_ns();
    _mp->received = true;
    _mp->reg[MAPLE_PROTECTION] = MAIN_MEMORY_ONLY;
    _mp->reg[MAPLE_TRIGGER] = 0;
    _mp->reg[MAPLE_SYSTEM] = _mp->timeout | _mp->speed;
    _mp->reg[MAPLE_ENABLE] = 1;
    return 0;
}

static Sint32 make_full_frame(void)
{
    Sint32 i;
    Sint32 func;
    struct maple_device *device = &_mp->device[0];
    KDS_DEVICEINFO *info = &_mp->info[0];

    if (_mp->nops > 0) {
        mpdrv_insertnop(_mp->nops);
    }
    for (i = 0; i < KDD_DEV_MAX; i++, device++, info++) {
        if (!_mp->enable[i] || device->queued) {
            continue;
        }
        switch (device->command) {
        case MPDRV_CMD_DREQ:
            mpdrv_set_dreq_ns(i);
            break;
        case MPDRV_CMD_ALLSTATREQ:
            mpdrv_set_allstatreq_ns(i);
            break;
        case MPDRV_CMD_DRESET:
            mpdrv_set_dreset_ns(i);
            break;
        case MPDRV_CMD_DKILL:
            mpdrv_set_dkill_ns(i);
            break;
        case MPDRV_CMD_GETCOND:
            func = info->function;
            if (func & KDD_FUNC_CONTROLLER) {
                func = KDD_FUNC_CONTROLLER;
            }
            mpdrv_set_getcond_ns(i, func);
            break;
        case MPDRV_CMD_GETMINFO:
        case MPDRV_CMD_BREAD:
        case MPDRV_CMD_BWRITE:
        case MPDRV_CMD_GETLERR:
        case MPDRV_CMD_NONE:
        case MPDRV_CMD_ABSENT:
            break;
        }
    }
    mpdrv_set_end_ns();
    return 0;
}

/* as before, except that a change of gun ports takes effect here: the bus
 * gets the gun's timeout while any port is in gun mode, and the start timeout
 * otherwise. it reads _mp through a word pointer to it, so _mp is loaded
 * afresh for each statement instead of being kept across a branch */
#define MP_W ((struct mp_context_145 *)*mpp)
Sint32 mpdrv_frame_send(void)
{
    Sint32 i;
    struct maple_device *device;
    Uint32 *mpp = (Uint32 *)&_mp;

    if (MP_W->received != true) {
        return -3;
    }
    if (MP_W->reg[MAPLE_START] & 1) {
        return -1;
    }
    if (!tas(_mp_SemaphoreAddress)) {
        mpdrv_dpf("***FATAL ERROR:Cannot get semaphore!\n");
        return -2;
    }
    if (MP_W->gun_ports != MP_W->gunmode) {
        MP_W->gun_ports = MP_W->gunmode;
        if (MP_W->gunmode) {
            MP_W->timeout = (Sint32)MAPLE_TIMEOUT(
                (us_mp_gun_timeout_8c66d344 * 1000) / 20);
        } else {
            MP_W->timeout = (Sint32)MAPLE_TIMEOUT(START_TIMEOUT);
        }
        MP_W->reg[MAPLE_ENABLE] = 0;
        MP_W->reg[MAPLE_SYSTEM] = MP_W->timeout | MP_W->speed;
        MP_W->reg[MAPLE_ENABLE] = 1;
    }
    make_full_frame();
    MP_W->last_send = MP_W->send_frame[MP_W->send_side];
    MP_W->reg[MAPLE_DMA_TABLE] =
        (Sint32)mpdrv_v2p(MP_W->send_frame[MP_W->send_side]);
    MP_W->reg[MAPLE_START] = 1;
    MP_W->last_cmd_words = 0;
    MP_W->send_side ^= 1;
    MP_W->last_cmd = (Uint32 *)MP_W->send_frame[MP_W->send_side];
    MP_W->recv_side ^= 1;
    MP_W->send_size = 0;
    device = &MP_W->device[0];
    i = 0;
    for (; i < KDD_DEV_MAX; i++, device++) {
        if (!MP_W->enable[i]) {
            continue;
        }
        device->sent = device->queued;
        device->queued = 0;
        device->sent_seq = device->queued_seq;
        device->queued_seq = 0;
    }
    MP_W->received = false;
    *_mp_SemaphoreAddress = 0;
    return 0;
}
#undef MP_W

Sint32 mpdrv_frame_recv_pre(void)
{
    if (_mp->received) {
        return -3;
    }
    if (_mp->reg[MAPLE_START] & 1) {
        return -1;
    }
    if (!tas(_mp_SemaphoreAddress)) {
        mpdrv_dpf("***FATAL ERROR:Cannot get semaphore!\n");
        return -2;
    }
    return 0;
}

Sint32 mpdrv_frame_recv_post(void)
{
    _mp->received = true;
    *_mp_SemaphoreAddress = 0;
    return 0;
}

Sint32 mpdrv_frame_recv_main(void)
{
    Sint32 port;
    Sint32 i;

    for (port = 0; port < MPDRV_PORTS; port++) {
        if (!_mp->enable[_mp_RootDeviceNo[port]]) {
            continue;
        }
        mpdrv_check_port(port);
        for (i = 0; i < PORT_DEVICES; i++) {
            if (_mp->enable[(port * PORT_DEVICES) + i]) {
                mpdrv_make_devicedata((port * PORT_DEVICES) + i, port);
            }
        }
    }
    return 0;
}

Sint32 mpdrv_exit(void)
{
    Uint32 start = syTmrGetCount();

    while (_mp->reg[MAPLE_START] & 1) {
        if ((Sint32)syTmrDiffCount(start, syTmrGetCount()) > FRAME_WAIT) {
            break;
        }
    }
    _mp->reg[MAPLE_START] = 0;
    _mp->reg[MAPLE_ENABLE] = 0;
    _mp->reg[MAPLE_TRIGGER] = 0;
    _mp->reg[MAPLE_PROTECTION] = MAIN_MEMORY_ONLY;
    _mp->reg[MAPLE_SYSTEM] = MAPLE_TIMEOUT(START_TIMEOUT);
    _mp->reg[MAPLE_DMA_TABLE] = IDLE_MEMORY;
    start = syTmrGetCount();
    while (_mp->reg[MAPLE_START] & 1) {
        if ((Sint32)syTmrDiffCount(start, syTmrGetCount()) > STOP_WAIT) {
            break;
        }
    }
    return 0;
}

void mpdrv_dpf(const char *format, ...)
{
    va_list args;

    if (_mp->debugmode) {
        va_start(args, format);
        vsprintf(debug_text, format, args);
        va_end(args);
        if (_mpdrv_dbg_out) {
            _mpdrv_dbg_out(debug_text);
        }
    }
}

const struct maple_device *mpdrv_get_device(Sint32 device)
{
    return &_mp->device[device];
}

const KDS_DEVICEINFO *mpdrv_get_deviceinfo(Sint32 device)
{
    return &_mp->info[device];
}

const KDS_PORT *mpdrv_get_portstatus(Sint32 port)
{
    return &_mp->port[port];
}

Sint32 mpdrv_stat(Sint32 device, Sint32 seq)
{
    const struct maple_device *dev = mpdrv_get_device(device);

    if (dev->done_seq == seq) {
        return true;
    }
    return false;
}

Sint32 mpdrv_ischanged(Sint32 device)
{
    const struct maple_device *dev = mpdrv_get_device(device);

    return dev->changed;
}

void mpdrv_recognize(Sint32 device)
{
    struct maple_device *dev = (struct maple_device *)mpdrv_get_device(device);

    dev->recognized = true;
}

void mpdrv_timeout(Sint32 value)
{
    _mp->timeout = (Sint32)MAPLE_TIMEOUT(value);
}

Sint32 mpdrv_get_timeout(void)
{
    return (Uint16)(_mp->timeout >> 16);
}

void mpdrv_swapmode(Sint32 value)
{
    _mp->swapmode = value & 1;
}

Sint32 mpdrv_get_swapmode(void)
{
    return _mp->swapmode;
}

void mpdrv_nopcount(Sint32 value)
{
    _mp->nopcount = value;
}

Sint32 mpdrv_get_nopcount(void)
{
    return _mp->nopcount;
}

void mpdrv_speed(Sint32 value)
{
    _mp->speed = value;
}

Sint32 mpdrv_get_speed(void)
{
    return _mp->speed;
}

void mpdrv_get_version(Sint32 *major, Sint32 *minor)
{
    if (major) {
        *major = _mp_MajorVersion;
    }
    if (minor) {
        *minor = _mp_MinorVersion;
    }
}

void mpdrv_debugmode(Sint32 value)
{
    _mp->debugmode = value;
}

Sint32 mpdrv_get_debugmode(void)
{
    return _mp->debugmode;
}

void mpdrv_dreqcount(Sint32 value)
{
    _mp->dreqcount = value;
}

Sint32 mpdrv_get_dreqcount(void)
{
    return _mp->dreqcount;
}

/* the newer driver takes the NOP count itself */
void mpdrv_optimize(Sint32 value)
{
    _mp->optimize = value;
    _mp->nops = value;
}

Sint32 mpdrv_get_optimize(void)
{
    return _mp->nops;
}

void *mpdrv_get_lastsendaddr(void)
{
    return _mp->last_send;
}

void mpdrv_rootplay(Sint32 value)
{
    _mp->rootplay = value;
}

Sint32 mpdrv_get_rootplay(void)
{
    return _mp->rootplay;
}

void mpdrv_gunmode(Sint32 value)
{
    _mp->gunmode = value;
}

Sint32 mpdrv_get_gunmode(void)
{
    return _mp->gun_ports;
}

void mpdrv_gunborder(Sint32 value)
{
    _mp->gun_border = value;
}

Sint32 mpdrv_get_gunborder(void)
{
    return _mp->gun_border;
}
#else
static Sint32 make_gun_frame(void);
static Sint32 make_full_frame(void);
static Sint32 receive_frame(void);
static Sint32 receive_gun_frame(void);

/* each port's root device number, as _mp_RootDeviceNo holds it */
static const Sint32 mp_roots[MPDRV_PORTS] = {0, 6, 12, 18};
/* where mpdrv_dpf sends its text in debug mode; NULL sends it nowhere */
void (*_mpdrv_dbg_out)(const char *str) = NULL;
static char debug_text[256];

Sint32 mpdrv_init(void *sendbuf, Sint32 sendsize, void *recvbuf,
                  Sint32 recvsize)
{
    Sint32 port;

    _mp = &_mp_Context;
    _mp->sendbuf = (Uint32)sendbuf;
    _mp->recvbuf = (Uint32)recvbuf;
    if (_mp->sendbuf & (BUFFER_ALIGN - 1)) {
        _mp->sendbuf += BUFFER_ALIGN;
        _mp->sendbuf &= ~(BUFFER_ALIGN - 1);
    }
    if (_mp->recvbuf & (BUFFER_ALIGN - 1)) {
        _mp->recvbuf += BUFFER_ALIGN;
        _mp->recvbuf &= ~(BUFFER_ALIGN - 1);
    }
    _mp->sendbuf |= P2;
    _mp->recvbuf |= P2;
    mpdrv_init_globals();
    for (port = 0; port < MPDRV_PORTS; port++) {
        if (_mp->enable[_mp_RootDeviceNo[port]]) {
            mpdrv_set_dreq_ns(_mp_RootDeviceNo[port]);
        }
    }
    mpdrv_set_end_ns();
    _mp->received = true;
    _mp->reg[MAPLE_PROTECTION] = MAIN_MEMORY_ONLY;
    _mp->reg[MAPLE_TRIGGER] = 0;
    _mp->reg[MAPLE_SYSTEM] = _mp->timeout | _mp->speed;
    _mp->reg[MAPLE_ENABLE] = 1;
    return 0;
}

static Sint32 make_frame(void)
{
    if (_mp->gun_ports == 0) {
        return make_full_frame();
    }
    return make_gun_frame();
}

/* finish a gun mode frame for _mp->gun_port. the port's root device gets its
 * standing command, after a kill for the device in the port's first expansion
 * socket. it gets neither while it has a command queued, or for
 * MPDRV_CMD_NONE and MPDRV_CMD_ABSENT. the pattern that selects the port for
 * the gun's read comes last */
static Sint32 make_gun_frame(void)
{
    Sint32 root;
    Sint32 func;
    /* @hack redundant: device and info set to device 0's, which root's
     * replace. SHC computes these first addresses in R5 and R6 (0x8c1241fa to
     * 0x8c124202 in 1ST_READ.BIN) and adds root's offsets to them (ADD R3,R5 at
     * 0x8c124212, ADD R2,R6 at 0x8c12421e); declared bare, 20 of 111 words
     * differ in each image */
    struct maple_device *device = &_mp->device[0];
    KDS_DEVICEINFO *info = &_mp->info[0];

    root = mp_roots[_mp->gun_port];
    device = &_mp->device[root];
    info = &_mp->info[root];
    if (!device->queued) {
        switch (device->command) {
        case MPDRV_CMD_DREQ:
            mpdrv_set_dkill_ns(root + 1);
            mpdrv_set_dreq_ns(root);
            break;
        case MPDRV_CMD_ALLSTATREQ:
            mpdrv_set_dkill_ns(root + 1);
            mpdrv_set_allstatreq_ns(root);
            break;
        case MPDRV_CMD_DRESET:
            mpdrv_set_dkill_ns(root + 1);
            mpdrv_set_dreset_ns(root);
            break;
        case MPDRV_CMD_DKILL:
            mpdrv_set_dkill_ns(root + 1);
            mpdrv_set_dkill_ns(root);
            break;
        case MPDRV_CMD_GETCOND:
            func = info->function;
            if (func & KDD_FUNC_CONTROLLER) {
                func = KDD_FUNC_CONTROLLER;
            }
            mpdrv_set_dkill_ns(root + 1);
            mpdrv_set_getcond_ns(root, func);
            break;
        /* @hack redundant: case labels for the commands the frame sends nothing
         * for, which keep the image's compare of the command with each (CMP/EQ
         * #0,R0 at 0x8c124228, and CMP/EQ #10,R0 at 0x8c124242 to CMP/EQ R1,R0
         * at 0x8c124254, in 1ST_READ.BIN); without them, the function runs 36
         * bytes short and 79 of 111 words differ in each image */
        case MPDRV_CMD_NONE:
        case MPDRV_CMD_GETMINFO:
        case MPDRV_CMD_BREAD:
        case MPDRV_CMD_BWRITE:
        case MPDRV_CMD_GETLERR:
        case MPDRV_CMD_ABSENT:
            break;
        }
    }
    mpdrv_sdckbenable(_mp->gun_port);
    mpdrv_set_end_ns();
    return 0;
}

/* finish a frame outside gun mode. after the commands already queued, it adds
 * _mp->nops NOPs, then the standing command of each enabled device that has
 * no command queued. MPDRV_CMD_NONE and MPDRV_CMD_ABSENT send nothing */
static Sint32 make_full_frame(void)
{
    Sint32 i;
    Sint32 func;
    struct maple_device *device = &_mp->device[0];
    KDS_DEVICEINFO *info = &_mp->info[0];

    if (_mp->nops > 0) {
        mpdrv_insertnop(_mp->nops);
    }
    for (i = 0; i < KDD_DEV_MAX; i++, device++, info++) {
        if (!_mp->enable[i] || device->queued) {
            continue;
        }
        switch (device->command) {
        case MPDRV_CMD_DREQ:
            mpdrv_set_dreq_ns(i);
            break;
        case MPDRV_CMD_ALLSTATREQ:
            mpdrv_set_allstatreq_ns(i);
            break;
        case MPDRV_CMD_DRESET:
            mpdrv_set_dreset_ns(i);
            break;
        case MPDRV_CMD_DKILL:
            mpdrv_set_dkill_ns(i);
            break;
        case MPDRV_CMD_GETCOND:
            func = info->function;
            if (func & KDD_FUNC_CONTROLLER) {
                func = KDD_FUNC_CONTROLLER;
            }
            mpdrv_set_getcond_ns(i, func);
        /* @hack spelling: no break, so case MPDRV_CMD_GETCOND falls through to
         * the empty cases' break, which leaves R3 to call mpdrv_set_end_ns
         * (0x8c1243b0, 0x8c1243b2 in 1ST_READ.BIN); with a break of its own,
         * R2 does, and 2 of 109 words differ in each image */
        /* @hack redundant: case labels for the commands the frame sends nothing
         * for, which keep the image's compare of the command with each (CMP/EQ
         * #0,R0 at 0x8c12433c, and CMP/EQ #10,R0 at 0x8c124354 to CMP/EQ R1,R0
         * at 0x8c124366, in 1ST_READ.BIN); without them, the function runs 32
         * bytes short and 80 of 109 words differ in each image */
        case MPDRV_CMD_NONE:
        case MPDRV_CMD_GETMINFO:
        case MPDRV_CMD_BREAD:
        case MPDRV_CMD_BWRITE:
        case MPDRV_CMD_GETLERR:
        case MPDRV_CMD_ABSENT:
            break;
        }
    }
    mpdrv_set_end_ns();
    return 0;
}

/* finish the frame being built, start its DMA, and begin the next frame in
 * the other buffer. each enabled device's queued command becomes its sent
 * one. returns 0, or a failure mpdrv.h lists */
Sint32 mpdrv_frame_send(void)
{
    Sint32 i;
    struct maple_device *device;

    if (_mp->received != true) {
        return -3;
    }
    if (_mp->reg[MAPLE_START] & 1) {
        return -1;
    }
    if (!tas(_mp_SemaphoreAddress)) {
        mpdrv_dpf("***FATAL ERROR:Cannot get semaphore!\n");
        return -2;
    }
    _mp->gun_ports = _mp->gunmode;
    make_frame();
    _mp->last_send = _mp->send_frame[_mp->send_side];
    _mp->reg[MAPLE_DMA_TABLE] =
        (Sint32)mpdrv_v2p(_mp->send_frame[_mp->send_side]);
    _mp->reg[MAPLE_START] = 1;
    _mp->last_cmd_words = 0;
    _mp->send_side ^= 1;
    _mp->last_cmd = (Uint32 *)_mp->send_frame[_mp->send_side];
    _mp->recv_side ^= 1;
    _mp->send_size = 0;
    device = &_mp->device[0];
    for (i = 0; i < KDD_DEV_MAX; i++, device++) {
        if (_mp->enable[i]) {
            device->sent = device->queued;
            device->queued = 0;
            device->sent_seq = device->queued_seq;
            device->queued_seq = 0;
        }
    }
    _mp->received = false;
    *_mp_SemaphoreAddress = 0;
    return 0;
}

Sint32 mpdrv_frame_recv_pre(void)
{
    if (_mp->received) {
        return -3;
    }
    if (_mp->reg[MAPLE_START] & 1) {
        return -1;
    }
    if (!tas(_mp_SemaphoreAddress)) {
        mpdrv_dpf("***FATAL ERROR:Cannot get semaphore!\n");
        return -2;
    }
    return 0;
}

Sint32 mpdrv_frame_recv_post(void)
{
    _mp->received = true;
    *_mp_SemaphoreAddress = 0;
    return 0;
}

Sint32 mpdrv_frame_recv_main(void)
{
    if (_mp->gun_ports == 0) {
        return receive_frame();
    }
    return receive_gun_frame();
}

static Sint32 receive_frame(void)
{
    Sint32 port;
    Sint32 i;

    for (port = 0; port < MPDRV_PORTS; port++) {
        if (!_mp->enable[_mp_RootDeviceNo[port]]) {
            continue;
        }
        mpdrv_check_port(port);
        for (i = 0; i < PORT_DEVICES; i++) {
            if (_mp->enable[(port * PORT_DEVICES) + i]) {
                mpdrv_make_devicedata((port * PORT_DEVICES) + i, port);
            }
        }
    }
    return 0;
}

static Sint32 receive_gun_frame(void)
{
    Sint32 port;
    Sint32 i;

    for (port = 0; port < MPDRV_PORTS; port++) {
        if (!_mp->enable[_mp_RootDeviceNo[port]]) {
            continue;
        }
        if (_mp->gun_ports & (1 << port)) {
            mpdrv_check_port_gun(port);
        } else {
            mpdrv_check_port_dmy(port);
        }
        for (i = 0; i < PORT_DEVICES; i++) {
            if (_mp->enable[(port * PORT_DEVICES) + i]) {
                mpdrv_make_devicedata((port * PORT_DEVICES) + i, port);
            }
        }
    }
    _mp_GunModeInfo.enable = true;
    _mp_GunModeInfo.port = _mp->gun_ports;
    _mp_GunModeInfo.current_port = _mp->gun_port;
    return 0;
}

Sint32 mpdrv_exit(void)
{
    Uint32 start = syTmrGetCount();

    while (_mp->reg[MAPLE_START] & 1) {
        if ((Sint32)syTmrDiffCount(start, syTmrGetCount()) > FRAME_WAIT) {
            break;
        }
    }
    _mp->reg[MAPLE_START] = 0;
    _mp->reg[MAPLE_ENABLE] = 0;
    _mp->reg[MAPLE_TRIGGER] = 0;
    _mp->reg[MAPLE_PROTECTION] = MAIN_MEMORY_ONLY;
    _mp->reg[MAPLE_SYSTEM] = MAPLE_TIMEOUT(START_TIMEOUT);
    _mp->reg[MAPLE_DMA_TABLE] = IDLE_MEMORY;
    start = syTmrGetCount();
    while (_mp->reg[MAPLE_START] & 1) {
        if ((Sint32)syTmrDiffCount(start, syTmrGetCount()) > STOP_WAIT) {
            break;
        }
    }
    return 0;
}

void mpdrv_dpf(const char *format, ...)
{
    va_list args;

    if (_mp->debugmode) {
        va_start(args, format);
        vsprintf(debug_text, format, args);
        va_end(args);
        if (_mpdrv_dbg_out) {
            _mpdrv_dbg_out(debug_text);
        }
    }
}

const struct maple_device *mpdrv_get_device(Sint32 device)
{
    return &_mp->device[device];
}

const KDS_DEVICEINFO *mpdrv_get_deviceinfo(Sint32 device)
{
    return &_mp->info[device];
}

const KDS_PORT *mpdrv_get_portstatus(Sint32 port)
{
    return &_mp->port[port];
}

Sint32 mpdrv_stat(Sint32 device, Sint32 seq)
{
    const struct maple_device *dev = mpdrv_get_device(device);

    /* @hack spelling: the comparison's result returned through an if, which
     * leaves MOVT R0 ahead of the RTS and a NOP in its slot (0x8c124864 to
     * 0x8c124868 in 1ST_READ.BIN); returned directly, the MOVT takes the
     * slot, the function runs 4 bytes short, and 3 of 13 words differ in each
     * image */
    if (dev->done_seq == seq) {
        return true;
    }
    return false;
}

Sint32 mpdrv_ischanged(Sint32 device)
{
    const struct maple_device *dev = mpdrv_get_device(device);

    return dev->changed;
}

void mpdrv_recognize(Sint32 device)
{
    struct maple_device *dev = (struct maple_device *)mpdrv_get_device(device);

    dev->recognized = true;
}

/* the timeout is kept shifted into MAPLE_SYSTEM's field */
void mpdrv_timeout(Sint32 value)
{
    _mp->timeout = (Sint32)MAPLE_TIMEOUT(value);
}

Sint32 mpdrv_get_timeout(void)
{
    return (Uint16)(_mp->timeout >> 16);
}

void mpdrv_swapmode(Sint32 value)
{
    _mp->swapmode = value & 1;
}

Sint32 mpdrv_get_swapmode(void)
{
    return _mp->swapmode;
}

void mpdrv_nopcount(Sint32 value)
{
    _mp->nopcount = value;
}

Sint32 mpdrv_get_nopcount(void)
{
    return _mp->nopcount;
}

void mpdrv_speed(Sint32 value)
{
    _mp->speed = value;
}

Sint32 mpdrv_get_speed(void)
{
    return _mp->speed;
}

void mpdrv_get_version(Sint32 *major, Sint32 *minor)
{
    if (major) {
        *major = _mp_MajorVersion;
    }
    if (minor) {
        *minor = _mp_MinorVersion;
    }
}

void mpdrv_debugmode(Sint32 value)
{
    _mp->debugmode = value;
}

Sint32 mpdrv_get_debugmode(void)
{
    return _mp->debugmode;
}

void mpdrv_dreqcount(Sint32 value)
{
    _mp->dreqcount = value;
}

Sint32 mpdrv_get_dreqcount(void)
{
    return _mp->dreqcount;
}

void mpdrv_optimize(Sint32 value)
{
    _mp->optimize = value;
    switch (value) {
    case KDD_OPTIMIZE_NONE:
        _mp->nops = 0;
        break;
    case KDD_OPTIMIZE_1MS:
        _mp->nops = 208;
        break;
    case KDD_OPTIMIZE_2MS:
        _mp->nops = 192;
        break;
    case KDD_OPTIMIZE_4MS:
        _mp->nops = 160;
        break;
    case KDD_OPTIMIZE_8MS:
        _mp->nops = 96;
        break;
    }
}

void *mpdrv_get_lastsendaddr(void)
{
    return _mp->last_send;
}

void mpdrv_rootplay(Sint32 value)
{
    _mp->rootplay = value;
}

Sint32 mpdrv_get_rootplay(void)
{
    return _mp->rootplay;
}

/* value takes effect at the next frame's send, which copies gunmode to
 * gun_ports */
void mpdrv_gunmode(Sint32 value)
{
    _mp->gunmode = value;
}

Sint32 mpdrv_get_gunmode(void)
{
    return _mp->gun_ports;
}

const KDS_GUNMODEINFO *mpdrv_get_gunmodeinfo(void)
{
    return &_mp_GunModeInfo;
}
#endif
