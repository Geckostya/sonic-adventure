/* Kaede, the Maple bus driver's interface. kdVbInHandler sends a frame at
 * each vertical blank, and kdDmaEndHandler0 receives its responses when the
 * Maple DMA ends */
#include <kaede.h>
#include <machine.h>
#include <mpdrv.h>
#include <sg_chain.h>
#include <sg_xpt.h>
#include <string.h>

/* the system bus's normal interrupt status, error interrupt status and
 * level 4 normal interrupt mask registers. INT_STATUS and INT_LEVEL4_MASK
 * hold the two Maple bits, and INT_ERROR_STATUS the four Maple error bits.
 * writing 1 to a status bit clears it */
#define INT_STATUS (*(volatile Uint32 *)0xa05f6900)
#define INT_ERROR_STATUS (*(volatile Uint32 *)0xa05f6908)
#define INT_LEVEL4_MASK (*(volatile Uint32 *)0xa05f6920)
#define INT_MAPLE_DMA_END 0x1000UL
#define INT_MAPLE_VBLANK_OVER 0x2000UL
#define INT_MAPLE_ERRORS 0xf00
#define INT_MAPLE_ERROR(n) (0x800 >> (n))

/* the video sync generator's vertical blank and status registers.
 * SYNC_VBLANK's VBLANK_START field holds the line a vertical blank starts on,
 * and SYNC_STATUS's SCAN_LINE field the line the signal is on */
#define SYNC_VBLANK (*(volatile Uint32 *)0xa05f80dc)
#define SYNC_STATUS (*(volatile Uint32 *)0xa05f810c)
#define VBLANK_START 0x3ff
#define SCAN_LINE 0x3ff
#ifdef SA_US
/* the video sync generator's trigger position register, which latches the
 * beam's position when a light gun sees it: the horizontal count in the low
 * bits, the line from bit 16 up. the video output's border colour and control
 * registers; VO_BLANK in VO_CONTROL blanks the picture to the border colour */
#define SYNC_TRIGGER (*(volatile Sint32 *)0xa05f80c4)
#define TRIGGER_POS 0x3ff
#define VO_BORDER (*(volatile Uint32 *)0xa05f8040)
#define VO_CONTROL (*(volatile Uint32 *)0xa05f80e8)
#define VO_BLANK 8

/* Kaede 1.45's mp_context has two more words after gun_port, the second the
 * border colour a gun frame flashes, so received and everything after it lie
 * 8 bytes further on than mpdrv.h, which follows 1.23, has them. the fields
 * this file reads, where 1.45 has them */
struct mp_context_145 {
    Uint8 unk_0[0xfb0];
    Uint32 gun_ports;
    Sint32 gun_port;
    Uint32 unk_fb8;
    Uint32 gun_border;
    Sint32 received;
    Uint8 unk_fc4[0x10e8 - 0xfc4];
    Sint32 recv_pending;
    Uint32 unk_10ec;
    Uint32 tag_func;
    volatile Sint32 *reg;
};
#define MP_145 ((struct mp_context_145 *)_mp)
#define MP_GUN_BORDER MP_145->gun_border
#define MP_RECEIVED MP_145->received
#define MP_RECV_PENDING MP_145->recv_pending
#define MP_REG MP_145->reg

/* the Maple light gun mode command word: end of table, pattern 2, and the
 * port in bits 16 and 17 */
#define MAPLE_GUN_MODE(port) (0x80000200 | ((Uint32)(port) << 16))
/* the bit a light gun device has in its function word, and the trigger's
 * bit in the condition data's ninth byte, clear while it's pulled */
#define GUN_FUNCTION 0x80
#define GUN_TRIGGER 4
/* driver mode types new in 1.45 */
#define KDD_MODE_GUNBORDER 9

Sint32 mpdrv_init_ex(void *a, void *b, void *c, void *d);
Sint32 mpdrv_get_optimize(void);
void mpdrv_gunborder(Sint32 value);
Sint32 mpdrv_get_gunborder(void);
#else
#define MP_RECEIVED _mp->received
#define MP_RECV_PENDING _mp->recv_pending
#endif

/* the size kdInitSystem passes mpdrv_init for each buffer, which mpdrv_init
 * doesn't read */
#define BUFFER_SIZE 0xc000

/* the type of kdgErrFunc, which Kaede calls when it meets an error. where is
 * a KD_IN_ value, err a KD_ERR_ value, and vbin_count
 * kdgSystemInfo.vbin_count. detail is INT_ERROR_STATUS for KD_ERR_BUS, 0 for
 * KD_ERR_BLOCKED, and for the rest the result of the mpdrv_ call that
 * failed */
typedef void (*kd_err_func)(Sint32 where, Sint32 err, Sint32 vbin_count,
                            Sint32 detail);
enum { KD_IN_VBLANK, KD_IN_SEND, KD_IN_RECV };
#define KD_ERR_BLOCKED (-1)
#define KD_ERR_BUS(n) (-2 - (n))
#define KD_ERR_SEND_AGAIN (-6)
#define KD_ERR_SEND (-7)
#define KD_ERR_RECV (-8)

/* a callback slot. once device has answered the command with sequence number
 * seqno, kdRecvFrame clears func and calls it. func is NULL in a slot that
 * waits for nothing */
struct kd_callback {
    Sint32 device;
    Sint32 seqno;
    KD_CALLBACK func;
};

void kdVbInHandler(void *arg);
void kdDmaEndHandler0(void *arg);
void kdDmaEndHandler1(void *arg);
void kdVbOverHandler(void *arg);

#ifdef SA_US
char *kdgBuild = "\nkd Ver 1.45 Build:Mar 02 1999 20:53:33\n";
#else
char *kdgBuild = "\nkd Ver 1.23 Build:Nov 05 1998 18:35:15\n";
#endif
/* the chain priorities kdInitSystem gives kdVbInHandler, kdDmaEndHandler0,
 * kdDmaEndHandler1 and kdVbOverHandler, in that order */
const Uint32 kdgChLevel[4] = {56, 1, 64, 1};
#ifdef SA_US
/* a count mpdrv.c reads */
const Sint32 kdgGunWait = 300;
/* each port's root device */
static const Uint8 port_device[4] = {0, 6, 12, 18};
#endif
static const char no_semaphore[] = "***FATAL ERROR:Cannot get semaphore!\n";
SYCHAIN kdgChID[4];
#ifdef SA_US
/* functions kdDmaEndHandler0 calls after each frame it receives */
void (*kdgFrameFunc[32])(void);
#endif
KDS_DEVICE kdgDevice[KDD_DEV_MAX];
KDS_SYSTEMINFO kdgSystemInfo;
kd_err_func kdgErrFunc;
#ifdef SA_US
/* asked after a gun mode frame whether to look for a trigger pull; NULL
 * always looks */
Sint32 (*kdgGunFunc)(void);
#endif
/* two callback slots for each device. kdgCbTbl[2 * device + _mp->received]
 * holds the callback of a command queued while _mp->received had that value.
 * _mp->received is 0 while a frame is out, and 1 between frames */
struct kd_callback kdgCbTbl[2 * KDD_DEV_MAX];
#ifdef SA_US
/* set once kdInitSystem has run. kdSendFrame sends nothing until then */
Uint32 kdgInitialized;
#endif
/* the index, 0 or 1, of the kdgSystemInfo.send_line, recv_line and
 * vover_count entries that the frame on the bus fills. kdRecvFrame flips it
 * once it has received a frame */
Uint32 kdgSurface;
/* set while kdRecvFrame receives a frame, and while a receive waits for the
 * semaphore. kdVbInHandler sends no frame while it is set */
Uint32 kdgBlockFlag;
#ifdef SA_US
/* light gun state. a pull of a gun's trigger in a gun mode frame sets
 * kdgGunReq to its port + 1. the next frame then flashes the screen to the
 * mode's border colour, saving the border in kdgGunBorder and setting
 * kdgGunFlash, and kdDmaEndHandler0 starts a gun mode DMA for the port, which
 * sets kdgGunDma and kdgGunSent. the send after it reads where the gun saw
 * the beam into kdgGunPos, and the port into kdgGunPort, -1 for none */
Uint32 kdgGunBorder;
Uint32 kdgGunFlash;
Sint32 kdgGunReq;
Sint32 kdgGunPort;
Sint32 kdgGunSent;
Sint32 kdgGunPos[2];
Sint32 kdgGunReserved[2];
Uint32 kdgGunFlashCount;
Uint32 kdgGunDma;
Uint32 kdgGunDmaCount;
/* the gun mode DMA's command table, 32-byte aligned within */
Uint8 kdgGunTable[64];
/* each port's trigger bit in the last two frames */
Uint8 kdgTriggerOld[4];
Uint8 kdgTriggerNew[4];

static void start_gun_dma(void);
#endif

/* send a frame at each vertical blank. with kdgBlockFlag set, count the
 * blank as blocked and report KD_ERR_BLOCKED instead */
void kdVbInHandler(void *arg)
{
    kdgSystemInfo.vbin_count++;
    if (kdgBlockFlag) {
        kdgSystemInfo.blocked_count++;
        if (kdgErrFunc) {
            kdgErrFunc(KD_IN_VBLANK, KD_ERR_BLOCKED, kdgSystemInfo.vbin_count,
                       0);
        }
    } else {
        kdSendFrame();
    }
}

/* receive the frame's responses when the Maple DMA ends, with every
 * interrupt masked */
void kdDmaEndHandler0(void *arg)
{
#ifdef SA_US
    Sint32 i;
    void (*func)(void);

    /* in 1.45 the end of a gun mode DMA only counts it. after a frame, it
     * starts any gun DMA asked for, and calls the frame functions */
    set_imask(IMASK_ALL);
    if (!kdgGunDma) {
        kdgSystemInfo.dmaend_count++;
        kdRecvFrame();
        start_gun_dma();
        for (i = 0; i < 32; i++) {
            if (kdgFrameFunc[i]) {
                func = kdgFrameFunc[i];
                func();
            }
        }
    } else {
        kdgGunDma = 0;
        kdgGunDmaCount++;
    }
#else
    set_imask(IMASK_ALL);
    kdgSystemInfo.dmaend_count++;
    kdRecvFrame();
#endif
}

#ifdef SA_US
/* with a gun asked for, start a gun mode DMA for its port, and queue a
 * condition request for the port's root device */
static void start_gun_dma(void)
{
    Sint32 port;
    Uint32 table;
    Uint32 func;

    if (kdgGunReq) {
        port = kdgGunReq - 1;
        table = ((Uint32)kdgGunTable & 0x1fffffe0) + 32;
        *(volatile Uint32 *)(table | 0xa0000000) = MAPLE_GUN_MODE(port);
        kdgGunDma = true;
        MP_REG[1] = table;
        MP_REG[6] = 1;
        func = KDD_FUNC_CONTROLLER;
        /* outside the device's queue (0x8c64617c in 1ST_READ.BIN) */
        mpdrv_setcmd_direct(port * 6, 9, &func, 1, NULL, 0);
        kdgGunSent = kdgGunReq;
    }
}
#endif

/* clear the Maple DMA end interrupt. kdInitSystem chains it to the same event
 * as kdDmaEndHandler0 */
void kdDmaEndHandler1(void *arg)
{
    INT_STATUS = INT_MAPLE_DMA_END;
}

void kdVbOverHandler(void *arg)
{
    kdgSystemInfo.total_vover_count++;
    kdgSystemInfo.vover_count[kdgSurface]++;
    INT_STATUS = INT_MAPLE_VBLANK_OVER;
}

/* copy the driver's device state to kdgDevice, for kdGetDevice */
static void publish_devices(void)
{
    Sint32 i;
    KDS_DEVICE *dev = kdgDevice;
    const struct maple_device *device = _mp->device;

    for (i = 0; i < KDD_DEV_MAX; i++, dev++, device++) {
        dev->on = device->on;
        dev->old = device->old;
        dev->connect = device->connect;
        dev->remove = device->remove;
        dev->recvdata = device->recvdata;
        dev->response = device->response;
        dev->dst_ap = device->dst_ap;
        dev->src_ap = device->src_ap;
        dev->datasize = device->datasize;
        dev->errcode = device->errcode;
    }
}

#ifdef SA_US
/* chain the handlers and clear the driver's state, for both kdInitSystem
 * forms */
static void reset_system(void)
{
    kdgChID[0] = syChainAddHandler(SYD_CHAIN_EVENT_IML6_VBLANK, kdVbInHandler,
                                   kdgChLevel[0], NULL);
    kdgChID[1] = syChainAddHandler(SYD_CHAIN_EVENT_IML4_MPDMAE,
                                   kdDmaEndHandler0, kdgChLevel[1], NULL);
    kdgChID[2] = syChainAddHandler(SYD_CHAIN_EVENT_IML4_MPDMAE,
                                   kdDmaEndHandler1, kdgChLevel[2], NULL);
    kdgChID[3] = syChainAddHandler(SYD_CHAIN_EVENT_IML4_MPVOVR, kdVbOverHandler,
                                   kdgChLevel[3], NULL);
    kdgErrFunc = NULL;
    kdgSurface = 0;
    kdgGunBorder = 0;
    kdgGunFlash = false;
    kdgGunReq = 0;
    kdgGunSent = 0;
    kdgGunPort = -1;
    kdgGunFlashCount = 0;
    kdgGunDma = false;
    kdgGunDmaCount = 0;
    memset(&kdgSystemInfo, 0, sizeof(kdgSystemInfo));
    memset(kdgDevice, 0, sizeof(kdgDevice));
    memset(kdgCbTbl, 0, sizeof(kdgCbTbl));
    memset(kdgFrameFunc, 0, sizeof(kdgFrameFunc));
}

/* 1.45 passes mpdrv_init the buffers the other way round, and leaves the
 * Maple interrupts' mask to it */
Sint32 kdInitSystem(void *sendbuf, void *recvbuf)
{
    Uint32 mask = get_imask();
    Sint32 err;

    set_imask(IMASK_ALL);
    reset_system();
    err = mpdrv_init(recvbuf, BUFFER_SIZE, sendbuf, BUFFER_SIZE);
    publish_devices();
    kdgInitialized = true;
    set_imask(mask);
    return err;
}

Sint32 kdInitSystemEx(void *a, void *b, void *c, void *d)
{
    Uint32 mask = get_imask();
    Sint32 err;

    set_imask(IMASK_ALL);
    reset_system();
    err = mpdrv_init_ex(a, b, c, d);
    publish_devices();
    kdgInitialized = true;
    set_imask(mask);
    return err;
}
#else
Sint32 kdInitSystem(void *sendbuf, void *recvbuf)
{
    Uint32 mask = get_imask();
    Sint32 err;

    set_imask(IMASK_ALL);
    kdgChID[0] = syChainAddHandler(SYD_CHAIN_EVENT_IML6_VBLANK, kdVbInHandler,
                                   kdgChLevel[0], NULL);
    kdgChID[1] = syChainAddHandler(SYD_CHAIN_EVENT_IML4_MPDMAE,
                                   kdDmaEndHandler0, kdgChLevel[1], NULL);
    kdgChID[2] = syChainAddHandler(SYD_CHAIN_EVENT_IML4_MPDMAE,
                                   kdDmaEndHandler1, kdgChLevel[2], NULL);
    kdgChID[3] = syChainAddHandler(SYD_CHAIN_EVENT_IML4_MPVOVR, kdVbOverHandler,
                                   kdgChLevel[3], NULL);
    kdgErrFunc = NULL;
    kdgSurface = 0;
    memset(&kdgSystemInfo, 0, sizeof(kdgSystemInfo));
    memset(kdgDevice, 0, sizeof(kdgDevice));
    memset(kdgCbTbl, 0, sizeof(kdgCbTbl));
    err = mpdrv_init(sendbuf, BUFFER_SIZE, recvbuf, BUFFER_SIZE);
    publish_devices();
    INT_LEVEL4_MASK |= INT_MAPLE_DMA_END | INT_MAPLE_VBLANK_OVER;
    set_imask(mask);
    return err;
}
#endif

/* send a frame. returns mpdrv_frame_send's result. after a Maple bus error,
 * it first counts and reports each error bit, clears the bits, and receives
 * the last frame's responses */
Sint32 kdSendFrame(void)
{
    Sint32 err;

#ifdef SA_US
    /* 1.45 sends nothing before kdInitSystem. it first notes the gun DMA's
     * port and where the gun saw the beam, and ends a screen flash */
    if (!kdgInitialized) {
        return 0;
    }
    kdgGunPort = kdgGunSent - 1;
    kdgGunSent = 0;
    if (kdgGunReq) {
        kdgGunPos[0] = SYNC_TRIGGER & TRIGGER_POS;
        kdgGunPos[1] = (SYNC_TRIGGER >> 16) & TRIGGER_POS;
    }
    kdgGunReq = 0;
    if (kdgGunFlash) {
        VO_BORDER = kdgGunBorder;
        VO_CONTROL &= ~VO_BLANK;
        kdgGunFlash = false;
    }
#endif
    if (INT_ERROR_STATUS & INT_MAPLE_ERRORS) {
        if (INT_ERROR_STATUS & INT_MAPLE_ERROR(0)) {
            kdgSystemInfo.error_count[0]++;
            if (kdgErrFunc) {
                kdgErrFunc(KD_IN_SEND, KD_ERR_BUS(0), kdgSystemInfo.vbin_count,
                           INT_ERROR_STATUS);
            }
        }
        if (INT_ERROR_STATUS & INT_MAPLE_ERROR(1)) {
            kdgSystemInfo.error_count[1]++;
            if (kdgErrFunc) {
                kdgErrFunc(KD_IN_SEND, KD_ERR_BUS(1), kdgSystemInfo.vbin_count,
                           INT_ERROR_STATUS);
            }
        }
        if (INT_ERROR_STATUS & INT_MAPLE_ERROR(2)) {
            kdgSystemInfo.error_count[2]++;
            if (kdgErrFunc) {
                kdgErrFunc(KD_IN_SEND, KD_ERR_BUS(2), kdgSystemInfo.vbin_count,
                           INT_ERROR_STATUS);
            }
        }
        if (INT_ERROR_STATUS & INT_MAPLE_ERROR(3)) {
            kdgSystemInfo.error_count[3]++;
            if (kdgErrFunc) {
                kdgErrFunc(KD_IN_SEND, KD_ERR_BUS(3), kdgSystemInfo.vbin_count,
                           INT_ERROR_STATUS);
            }
        }
        INT_ERROR_STATUS = INT_MAPLE_ERRORS;
        kdRecvFrame();
        err = mpdrv_frame_send();
        if (err >= 0) {
            publish_devices();
        } else if (kdgErrFunc) {
            kdgErrFunc(KD_IN_SEND, KD_ERR_SEND_AGAIN, kdgSystemInfo.vbin_count,
                       err);
        }
    } else {
        err = mpdrv_frame_send();
        if (err >= 0) {
#ifdef SA_US
            kdgGunDma = false;
#endif
            kdgSystemInfo.vover_count[kdgSurface] = 0;
            kdgSystemInfo.send_line[kdgSurface] = SYNC_STATUS & SCAN_LINE;
            publish_devices();
            kdgSystemInfo.send_count++;
        } else {
#ifdef SA_US
            /* 1.45 receives the frame that kept this one from going */
            kdRecvFrame();
#endif
            kdgSystemInfo.cannot_send_count++;
            if (kdgErrFunc) {
                kdgErrFunc(KD_IN_SEND, KD_ERR_SEND, kdgSystemInfo.vbin_count,
                           err);
            }
        }
    }
    return err;
}

/* receive the frame's responses, and call back each command they answer.
 * returns mpdrv_frame_recv_pre's result. without the semaphore, it sets
 * _mp->recv_pending, and the next command call receives the frame */
#ifdef SA_US
/* a gun's answer to a condition request */
struct gun_condition {
    Uint32 function;
    Uint8 unk_4[4];
    Uint8 buttons;
};

/* look for a pull of the trigger of a gun on a port in gun mode. returns
 * the first such port + 1, or 0 */
static Sint32 gun_trigger(void)
{
    Sint32 i;
    const KDS_DEVICE *dev;
    const KDS_DEVICEINFO *info;
    Uint8 ports = MP_145->gun_ports;
    Uint8 trigger;
    Uint8 changed;

    for (i = 0; i < 4; i++) {
        if (!(ports & (1 << i))) {
            continue;
        }
        dev = kdGetDevice(port_device[i]);
        info = kdGetDeviceInfo(port_device[i]);
        kdgTriggerOld[i] = kdgTriggerNew[i];
        if (!(info->function & GUN_FUNCTION)) {
            continue;
        }
        if (dev->connect) {
            continue;
        }
        if (dev->response != 8) {
            continue;
        }
        trigger = ((const struct gun_condition *)dev->recvdata)->buttons &
                  GUN_TRIGGER;
        kdgTriggerNew[i] = trigger;
        changed = kdgTriggerOld[i] ^ trigger;
        if (!trigger && changed) {
            return i + 1;
        }
    }
    return 0;
}

Sint32 kdRecvFrame(void)
{
    Sint32 err;
    Sint32 i;
    struct kd_callback *callback;
    KD_CALLBACK func;
    Sint32 (*gun_func)(void);

    /* in 1.45, after a gun mode frame, a trigger pull asks for a gun DMA,
     * and the next frame flashes the screen */
    kdgBlockFlag = true;
    err = mpdrv_frame_recv_pre();
    if (err == -2) {
        MP_RECV_PENDING = true;
    } else {
        if (err >= 0) {
            mpdrv_frame_recv_main();
            kdgSystemInfo.recv_line[kdgSurface] =
                (SYNC_STATUS & SCAN_LINE) +
                (kdgSystemInfo.vover_count[kdgSurface] *
                 (SYNC_VBLANK & VBLANK_START));
            publish_devices();
            mpdrv_frame_recv_post();
            if (mpdrv_get_gunmode()) {
                gun_func = kdgGunFunc;
                if (!gun_func || gun_func()) {
                    kdgGunReq = gun_trigger();
                }
                if (MP_GUN_BORDER && kdgGunReq) {
                    kdgGunBorder = VO_BORDER;
                    VO_BORDER = MP_GUN_BORDER;
                    VO_CONTROL |= VO_BLANK;
                    kdgGunFlash = true;
                    kdgGunFlashCount++;
                }
            }
            for (i = 0, callback = kdgCbTbl; i < 2 * KDD_DEV_MAX;
                 i++, callback++) {
                if (!callback->func) {
                    continue;
                }
                if (!kdGetStatus(callback->device, callback->seqno)) {
                    continue;
                }
                func = callback->func;
                callback->func = NULL;
                func(callback->device, callback->seqno,
                     (KDS_DEVICE *)kdGetDevice(callback->device),
                     (KDS_DEVICEINFO *)kdGetDeviceInfo(callback->device));
            }
            MP_RECV_PENDING = false;
            kdgSurface ^= 1;
            kdgSystemInfo.recv_count++;
        } else if (kdgErrFunc) {
            kdgErrFunc(KD_IN_RECV, KD_ERR_RECV, kdgSystemInfo.vbin_count, err);
        }
        kdgBlockFlag = false;
    }
    return err;
}
#else
Sint32 kdRecvFrame(void)
{
    Sint32 err;
    Sint32 i;
    struct kd_callback *callback;
    KD_CALLBACK func;

    kdgBlockFlag = true;
    err = mpdrv_frame_recv_pre();
    if (err == -2) {
        _mp->recv_pending = true;
    } else {
        if (err >= 0) {
            mpdrv_frame_recv_main();
            kdgSystemInfo.recv_line[kdgSurface] =
                (SYNC_STATUS & SCAN_LINE) +
                (kdgSystemInfo.vover_count[kdgSurface] *
                 (SYNC_VBLANK & VBLANK_START));
            publish_devices();
            mpdrv_frame_recv_post();
            /* @hack spelling: i zeroed ahead of the for, which SHC does before
             * the BRA into the loop (MOV #0,R11 at 0x8c11cbce in
             * 1ST_READ.BIN); in the for's first clause, the zero takes the
             * BRA's slot, and 2 of 119 words differ in each image */
            i = 0;
            for (callback = kdgCbTbl; i < 2 * KDD_DEV_MAX; i++, callback++) {
                /* @hack spelling: the tests as two continues, which make SHC
                 * enter the loop by a BRA to its test (0x8c11cbd0 in
                 * 1ST_READ.BIN); as one test with &&, SHC enters the body
                 * directly, and 60 of 119 words differ in each image */
                if (!callback->func) {
                    continue;
                }
                if (!kdGetStatus(callback->device, callback->seqno)) {
                    continue;
                }
                func = callback->func;
                callback->func = NULL;
                func(callback->device, callback->seqno,
                     (KDS_DEVICE *)kdGetDevice(callback->device),
                     (KDS_DEVICEINFO *)kdGetDeviceInfo(callback->device));
            }
            _mp->recv_pending = false;
            kdgSurface ^= 1;
            kdgSystemInfo.recv_count++;
        } else if (kdgErrFunc) {
            kdgErrFunc(KD_IN_RECV, KD_ERR_RECV, kdgSystemInfo.vbin_count, err);
        }
        kdgBlockFlag = false;
    }
    return err;
}
#endif

void kdExitSystem(void)
{
    Uint32 mask = get_imask();

    set_imask(IMASK_ALL);
    INT_LEVEL4_MASK &= ~(INT_MAPLE_DMA_END | INT_MAPLE_VBLANK_OVER);
#ifdef SA_US
    /* 1.45 counts the handlers from 1 here: it leaves kdVbInHandler chained,
     * and passes the word after kdgChID, the first frame function */
    syChainDeleteHandler(kdgChID[3]);
    syChainDeleteHandler(kdgChID[4]);
    syChainDeleteHandler(kdgChID[2]);
    syChainDeleteHandler(kdgChID[1]);
#else
    syChainDeleteHandler(kdgChID[3]);
    syChainDeleteHandler(kdgChID[2]);
    syChainDeleteHandler(kdgChID[1]);
    syChainDeleteHandler(kdgChID[0]);
#endif
    mpdrv_exit();
    memset(kdgDevice, 0, sizeof(kdgDevice));
    set_imask(mask);
}

const KDS_DEVICE *kdGetDevice(Sint32 device)
{
    return &kdgDevice[device];
}

const KDS_DEVICEINFO *kdGetDeviceInfo(Sint32 device)
{
    /* @hack spelling: the info through a local, which has SHC call
     * mpdrv_get_deviceinfo (JSR @R3 at 0x8c11ccf8 in 1ST_READ.BIN); returned
     * directly, the call becomes a tail jump, the function runs 4 bytes
     * short, and 6 of 7 words differ in each image */
    const KDS_DEVICEINFO *info = mpdrv_get_deviceinfo(device);

    return info;
}

const KDS_PORT *kdGetPortStatus(Sint32 port)
{
    /* @hack spelling: the status through a local, which has SHC call
     * mpdrv_get_portstatus (JSR @R3 at 0x8c11cd06 in 1ST_READ.BIN); returned
     * directly, the call becomes a tail jump, the function runs 4 bytes
     * short, and 7 of 7 words differ in each image */
    const KDS_PORT *status = mpdrv_get_portstatus(port);

    return status;
}

Sint32 kdGetStatus(Sint32 device, Sint32 seq)
{
    return mpdrv_stat(device, seq);
}

/* each command call below queues its command. then, if kdRecvFrame put off
 * a receive for want of the semaphore, it receives that frame */
Sint32 kdSetDeviceRequest(Sint32 device)
{
    Sint32 seq = mpdrv_set_dreq(device);

    if (MP_RECV_PENDING) {
        kdRecvFrame();
    }
    return seq;
}

Sint32 kdSetAllStatusRequest(Sint32 device)
{
    Sint32 seq = mpdrv_set_allstatreq(device);

    if (MP_RECV_PENDING) {
        kdRecvFrame();
    }
    return seq;
}

Sint32 kdSetDeviceReset(Sint32 device)
{
    Sint32 seq = mpdrv_set_dreset(device);

    if (MP_RECV_PENDING) {
        kdRecvFrame();
    }
    return seq;
}

Sint32 kdSetDeviceKill(Sint32 device)
{
    Sint32 seq = mpdrv_set_dkill(device);

    if (MP_RECV_PENDING) {
        kdRecvFrame();
    }
    return seq;
}

Sint32 kdSetGetCondition(Sint32 device, Sint32 func)
{
    Sint32 seq = mpdrv_set_getcond(device, func);

    if (MP_RECV_PENDING) {
        kdRecvFrame();
    }
    return seq;
}

Sint32 kdSetGetMediaInfo(Sint32 device, Sint32 func, Sint32 pt)
{
    Sint32 seq = mpdrv_set_getminfo(device, func, pt);

    if (MP_RECV_PENDING) {
        kdRecvFrame();
    }
    return seq;
}

Sint32 kdSetBlockRead(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase,
                      Sint32 block)
{
    Sint32 seq = mpdrv_set_bread(device, func, pt, phase, block);

    if (MP_RECV_PENDING) {
        kdRecvFrame();
    }
    return seq;
}

Sint32 kdSetBlockWrite(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase,
                       Sint32 block, const void *src, Sint32 size)
{
    Sint32 seq = mpdrv_set_bwrite(device, func, pt, phase, block, src, size);

    if (MP_RECV_PENDING) {
        kdRecvFrame();
    }
    return seq;
}

Sint32 kdSetGetLastError(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase,
                         Sint32 block)
{
    Sint32 seq = mpdrv_set_getlerr(device, func, pt, phase, block);

    if (MP_RECV_PENDING) {
        kdRecvFrame();
    }
    return seq;
}

Sint32 kdSetARControl(Sint32 device, const void *buf)
{
    Sint32 seq = mpdrv_set_arctrl(device, buf);

    if (MP_RECV_PENDING) {
        kdRecvFrame();
    }
    return seq;
}

Sint32 kdSetFT4Control(Sint32 device, const void *buf)
{
    Sint32 seq = mpdrv_set_ft4ctrl(device, buf);

    if (MP_RECV_PENDING) {
        kdRecvFrame();
    }
    return seq;
}

Sint32 kdSetSetCondition(Sint32 device, Sint32 func, const void *buf,
                         Sint32 size)
{
    Sint32 seq = mpdrv_set_setcond(device, func, buf, size);

    if (MP_RECV_PENDING) {
        kdRecvFrame();
    }
    return seq;
}

Sint32 kdSetTransmitAgain(Sint32 device)
{
    Sint32 seq = mpdrv_set_transagain(device);

    if (MP_RECV_PENDING) {
        kdRecvFrame();
    }
    return seq;
}

Sint32 kdSetResetPattern(Sint32 port)
{
    Sint32 seq = mpdrv_set_hreset(port);

    if (MP_RECV_PENDING) {
        kdRecvFrame();
    }
    return seq;
}

void kdGetVersion(Sint32 *major, Sint32 *minor)
{
    mpdrv_get_version(major, minor);
}

Sint32 kdIsChanged(Sint32 device)
{
    return mpdrv_ischanged(device);
}

void kdRecognizeChanged(Sint32 device)
{
    mpdrv_recognize(device);
}

const Uint8 *kdDevGetFD(const KDS_DEVICEINFO *dev, Uint32 func)
{
    Sint32 word = 0;
    Uint32 bit;
    Sint32 i;
    const Uint8 *fd = dev->fd[0];
    Uint32 function = dev->function;

    for (i = 0, bit = 0x80000000; i < 32; i++, bit >>= 1) {
        if (function & bit) {
            if (func == bit) {
                return fd;
            }
            word++;
            fd = dev->fd[word];
        }
    }
    return NULL;
}

Sint32 kdDevGetControllerInfo(KDS_CONTROLLERINFO *sinfo,
                              const KDS_DEVICEINFO *info)
{
    const Uint8 *fd = kdDevGetFD(info, KDD_FUNC_CONTROLLER);

    if (!fd) {
        return -1;
    }
    sinfo->button = ((Uint32)fd[0] << 24) | ((Uint32)fd[1] << 16) |
                    ((Uint32)fd[2] << 8) | fd[3];
    return 0;
}

Sint32 kdDevGetStorageInfo(KDS_STORAGEINFO *sinfo, const KDS_DEVICEINFO *info)
{
    const Uint8 *fd = kdDevGetFD(info, KDD_FUNC_STORAGE);

    if (!fd) {
        return -1;
    }
    sinfo->partition = fd[0] + 1;
    sinfo->blocksize = (fd[1] + 1) * 32;
    sinfo->writecount = (fd[2] >> 4) & 15;
    sinfo->readcount = fd[2] & 15;
    sinfo->removable = (fd[3] >> 7) & 1;
    return 0;
}

Sint32 kdDevGetSIPInfo(KDS_SIPINFO *sinfo, const KDS_DEVICEINFO *info)
{
    const Uint8 *fd = kdDevGetFD(info, KDD_FUNC_SOUNDINPUT);

    if (!fd) {
        return -1;
    }
    sinfo->function = ((Uint32)fd[0] << 24) | ((Uint32)fd[1] << 16) |
                      ((Uint32)fd[2] << 8) | fd[3];
    return 0;
}

Sint32 kdDevGetLCDInfo(KDS_LCDINFO *sinfo, const KDS_DEVICEINFO *info)
{
    const Uint8 *fd = kdDevGetFD(info, KDD_FUNC_LCD);

    if (!fd) {
        return -1;
    }
    sinfo->partition = fd[0] + 1;
    sinfo->blocksize = (fd[1] + 1) * 32;
    sinfo->writecount = (fd[2] >> 4) & 15;
    sinfo->direction = (fd[3] >> 6) & 3;
    sinfo->normally = (fd[3] >> 5) & 1;
    return 0;
}

Sint32 kdDevGetTimerInfo(KDS_TIMERINFO *sinfo, const KDS_DEVICEINFO *info)
{
    const Uint8 *fd = kdDevGetFD(info, KDD_FUNC_TIMER);

    if (!fd) {
        return -1;
    }
    sinfo->write_timer = fd[0];
    sinfo->read_timer = fd[1];
    sinfo->button = fd[2];
    sinfo->alarm = fd[3];
    return 0;
}

Sint32 kdDevGetGunInfo(KDS_GUNINFO *sinfo, const KDS_DEVICEINFO *info)
{
    const Uint8 *fd = kdDevGetFD(info, KDD_FUNC_ARGUN);

    if (!fd) {
        return -1;
    }
    sinfo->button = ((Uint32)fd[0] << 24) | ((Uint32)fd[1] << 16) |
                    ((Uint32)fd[2] << 8) | fd[3];
    return 0;
}

Sint32 kdDevGetVibrationInfo(KDS_VIBRATIONINFO *sinfo,
                             const KDS_DEVICEINFO *info)
{
    const Uint8 *fd = kdDevGetFD(info, KDD_FUNC_VIBRATION);

    if (!fd) {
        return -1;
    }
    sinfo->vn = fd[0];
    sinfo->se = fd[1];
    return 0;
}

/* set the driver mode of type to mode, and return 0. KDD_MODE_OPTIMIZE and an
 * unknown type set nothing and return -1. KDD_MODE_GUNMODE sets its mode, then
 * returns -1 */
Sint32 kdSetDriverMode(Sint32 type, Sint32 mode)
{
#ifdef SA_US
    /* 1.45 sets the optimize mode, returns 0 for KDD_MODE_GUNMODE, and adds
     * KDD_MODE_GUNBORDER */
    switch (type) {
    case KDD_MODE_NOPCOUNT:
        mpdrv_nopcount(mode);
        break;
    case KDD_MODE_TIMEOUT:
        mpdrv_timeout(mode);
        break;
    case KDD_MODE_DREQCOUNT:
        mpdrv_dreqcount(mode);
        break;
    case KDD_MODE_SPEED:
        mpdrv_speed(mode);
        break;
    case KDD_MODE_DEBUG:
        mpdrv_debugmode(mode);
        break;
    case KDD_MODE_DEVENDIAN:
        mpdrv_swapmode(mode);
        break;
    case KDD_MODE_OPTIMIZE:
        mpdrv_optimize(mode);
        break;
    case KDD_MODE_ROOTPLAY:
        mpdrv_rootplay(mode);
        break;
    case KDD_MODE_GUNMODE:
        mpdrv_gunmode(mode);
        break;
    case KDD_MODE_GUNBORDER:
        mpdrv_gunborder(mode);
        break;
    default:
        return -1;
    }
    return 0;
#else
    switch (type) {
    case KDD_MODE_NOPCOUNT:
        mpdrv_nopcount(mode);
        break;
    case KDD_MODE_TIMEOUT:
        mpdrv_timeout(mode);
        break;
    case KDD_MODE_DREQCOUNT:
        mpdrv_dreqcount(mode);
        break;
    case KDD_MODE_SPEED:
        mpdrv_speed(mode);
        break;
    case KDD_MODE_DEBUG:
        mpdrv_debugmode(mode);
        break;
    case KDD_MODE_DEVENDIAN:
        mpdrv_swapmode(mode);
        break;
    case KDD_MODE_OPTIMIZE:
        return -1;
    case KDD_MODE_ROOTPLAY:
        mpdrv_rootplay(mode);
        break;
    case KDD_MODE_GUNMODE:
        mpdrv_gunmode(mode);
        /* fall through to the default's -1 */
    default:
        return -1;
    }
    return 0;
#endif
}

Sint32 kdGetDriverMode(Sint32 type)
{
    switch (type) {
    case KDD_MODE_NOPCOUNT:
        return mpdrv_get_nopcount();
    case KDD_MODE_TIMEOUT:
        return mpdrv_get_timeout();
    case KDD_MODE_DREQCOUNT:
        return mpdrv_get_dreqcount();
    case KDD_MODE_SPEED:
        return mpdrv_get_speed();
    case KDD_MODE_DEBUG:
        return mpdrv_get_debugmode();
    case KDD_MODE_DEVENDIAN:
        return mpdrv_get_swapmode();
    case KDD_MODE_OPTIMIZE:
#ifdef SA_US
        return mpdrv_get_optimize();
#else
        return -1;
#endif
    case KDD_MODE_ROOTPLAY:
        return mpdrv_get_rootplay();
    case KDD_MODE_GUNMODE:
        return mpdrv_get_gunmode();
#ifdef SA_US
    case KDD_MODE_GUNBORDER:
        return mpdrv_get_gunborder();
#endif
    default:
        return -1;
    }
}

const KDS_SYSTEMINFO *kdGetSystemInfo(void)
{
    return &kdgSystemInfo;
}

#ifdef SA_US
/* light gun calls new in 1.45 */
void kdGetGunPosition(Sint32 *x, Sint32 *y)
{
    *x = kdgGunPos[0];
    *y = kdgGunPos[1];
}

Sint32 kdGetGunPort(void)
{
    return kdgGunPort;
}

/* read port's gun after the next gun mode frame */
void kdSetGunRequest(Sint32 port)
{
    kdgGunReq = port + 1;
}

void kdSetGunFunc(Sint32 (*func)(void))
{
    kdgGunFunc = func;
}

void kdSetFrameFunc(Uint32 n, void (*func)(void))
{
    if (n <= 31) {
        kdgFrameFunc[n] = func;
    }
}
#else
const KDS_GUNMODEINFO *kdGetGunModeInfo(void)
{
    return mpdrv_get_gunmodeinfo();
}
#endif

Sint32 kdSetCallback(Sint32 device, KD_CALLBACK func, Sint32 seqno)
{
    struct kd_callback *callback = &kdgCbTbl[(device * 2) + MP_RECEIVED];

    callback->func = func;
    callback->seqno = seqno;
    callback->device = device;
    return 0;
}

/* while a call below holds the semaphore, no frame is sent or received, so
 * _mp->received still selects its command's slot when it registers the
 * callback */
Sint32 kdSetDeviceRequestEx(Sint32 device, KD_CALLBACK cbfunc)
{
    Sint32 seq;

    if (!tas(_mp_SemaphoreAddress)) {
        mpdrv_dpf(no_semaphore);
        return -2;
    }
    seq = mpdrv_set_dreq_ns(device);
    if (seq > 0) {
        kdSetCallback(device, cbfunc, seq);
    }
    *_mp_SemaphoreAddress = 0;
    if (MP_RECV_PENDING) {
        kdRecvFrame();
    }
    return seq;
}

Sint32 kdSetAllStatusRequestEx(Sint32 device, KD_CALLBACK cbfunc)
{
    Sint32 seq;

    if (!tas(_mp_SemaphoreAddress)) {
        mpdrv_dpf(no_semaphore);
        return -2;
    }
    seq = mpdrv_set_allstatreq_ns(device);
    if (seq > 0) {
        kdSetCallback(device, cbfunc, seq);
    }
    *_mp_SemaphoreAddress = 0;
    if (MP_RECV_PENDING) {
        kdRecvFrame();
    }
    return seq;
}

Sint32 kdSetDeviceResetEx(Sint32 device, KD_CALLBACK cbfunc)
{
    Sint32 seq;

    if (!tas(_mp_SemaphoreAddress)) {
        mpdrv_dpf(no_semaphore);
        return -2;
    }
    seq = mpdrv_set_dreset_ns(device);
    if (seq > 0) {
        kdSetCallback(device, cbfunc, seq);
    }
    *_mp_SemaphoreAddress = 0;
    if (MP_RECV_PENDING) {
        kdRecvFrame();
    }
    return seq;
}

Sint32 kdSetDeviceKillEx(Sint32 device, KD_CALLBACK cbfunc)
{
    Sint32 seq;

    if (!tas(_mp_SemaphoreAddress)) {
        mpdrv_dpf(no_semaphore);
        return -2;
    }
    seq = mpdrv_set_dkill_ns(device);
    if (seq > 0) {
        kdSetCallback(device, cbfunc, seq);
    }
    *_mp_SemaphoreAddress = 0;
    if (MP_RECV_PENDING) {
        kdRecvFrame();
    }
    return seq;
}

Sint32 kdSetGetConditionEx(Sint32 device, Sint32 func, KD_CALLBACK cbfunc)
{
    Sint32 seq;

    if (!tas(_mp_SemaphoreAddress)) {
        mpdrv_dpf(no_semaphore);
        return -2;
    }
    seq = mpdrv_set_getcond_ns(device, func);
    if (seq > 0) {
        kdSetCallback(device, cbfunc, seq);
    }
    *_mp_SemaphoreAddress = 0;
    if (MP_RECV_PENDING) {
        kdRecvFrame();
    }
    return seq;
}

Sint32 kdSetGetMediaInfoEx(Sint32 device, Sint32 func, Sint32 pt,
                           KD_CALLBACK cbfunc)
{
    Sint32 seq;

    if (!tas(_mp_SemaphoreAddress)) {
        mpdrv_dpf(no_semaphore);
        return -2;
    }
    seq = mpdrv_set_getminfo_ns(device, func, pt);
    if (seq > 0) {
        kdSetCallback(device, cbfunc, seq);
    }
    *_mp_SemaphoreAddress = 0;
    if (MP_RECV_PENDING) {
        kdRecvFrame();
    }
    return seq;
}

Sint32 kdSetBlockReadEx(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase,
                        Sint32 block, KD_CALLBACK cbfunc)
{
    Sint32 seq;

    if (!tas(_mp_SemaphoreAddress)) {
        mpdrv_dpf(no_semaphore);
        return -2;
    }
    seq = mpdrv_set_bread_ns(device, func, pt, phase, block);
    if (seq > 0) {
        kdSetCallback(device, cbfunc, seq);
    }
    *_mp_SemaphoreAddress = 0;
    if (MP_RECV_PENDING) {
        kdRecvFrame();
    }
    return seq;
}

Sint32 kdSetBlockWriteEx(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase,
                         Sint32 block, const void *src, Sint32 size,
                         KD_CALLBACK cbfunc)
{
    Sint32 seq;

    if (!tas(_mp_SemaphoreAddress)) {
        mpdrv_dpf(no_semaphore);
        return -2;
    }
    seq = mpdrv_set_bwrite_ns(device, func, pt, phase, block, src, size);
    if (seq > 0) {
        kdSetCallback(device, cbfunc, seq);
    }
    *_mp_SemaphoreAddress = 0;
    if (MP_RECV_PENDING) {
        kdRecvFrame();
    }
    return seq;
}

Sint32 kdSetGetLastErrorEx(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase,
                           Sint32 block, KD_CALLBACK cbfunc)
{
    Sint32 seq;

    if (!tas(_mp_SemaphoreAddress)) {
        mpdrv_dpf(no_semaphore);
        return -2;
    }
    seq = mpdrv_set_getlerr_ns(device, func, pt, phase, block);
    if (seq > 0) {
        kdSetCallback(device, cbfunc, seq);
    }
    *_mp_SemaphoreAddress = 0;
    if (MP_RECV_PENDING) {
        kdRecvFrame();
    }
    return seq;
}

Sint32 kdSetARControlEx(Sint32 device, const void *buf, KD_CALLBACK cbfunc)
{
    Sint32 seq;

    if (!tas(_mp_SemaphoreAddress)) {
        mpdrv_dpf(no_semaphore);
        return -2;
    }
    seq = mpdrv_set_arctrl_ns(device, buf);
    if (seq > 0) {
        kdSetCallback(device, cbfunc, seq);
    }
    *_mp_SemaphoreAddress = 0;
    if (MP_RECV_PENDING) {
        kdRecvFrame();
    }
    return seq;
}

Sint32 kdSetFT4ControlEx(Sint32 device, const void *buf, KD_CALLBACK cbfunc)
{
    Sint32 seq;

    if (!tas(_mp_SemaphoreAddress)) {
        mpdrv_dpf(no_semaphore);
        return -2;
    }
    seq = mpdrv_set_ft4ctrl_ns(device, buf);
    if (seq > 0) {
        kdSetCallback(device, cbfunc, seq);
    }
    *_mp_SemaphoreAddress = 0;
    if (MP_RECV_PENDING) {
        kdRecvFrame();
    }
    return seq;
}

Sint32 kdSetSetConditionEx(Sint32 device, Sint32 func, const void *buf,
                           Sint32 size, KD_CALLBACK cbfunc)
{
    Sint32 seq;

    if (!tas(_mp_SemaphoreAddress)) {
        mpdrv_dpf(no_semaphore);
        return -2;
    }
    seq = mpdrv_set_setcond_ns(device, func, buf, size);
    if (seq > 0) {
        kdSetCallback(device, cbfunc, seq);
    }
    *_mp_SemaphoreAddress = 0;
    if (MP_RECV_PENDING) {
        kdRecvFrame();
    }
    return seq;
}
