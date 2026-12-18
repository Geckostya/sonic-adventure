/* SPSD stream header readers: the header's size, and each of its parameters by
 * number */
#include <sg_xpt.h>
#include <sofdec.h>

#ifdef SA_US
/* the US release's newer ADXB has, where SDK 1.20J's adx_spsd module was, its
 * PCM readers for AIFF, AU, SPSD and WAV streams (US 0x8c669528 to
 * 0x8c66ab9c): each a check of a header's marks, a header reader, and a step
 * that copies samples into the ring, by ADXB_ExecHndl */
#include <string.h>

/* the US release built the readers as four objects: US_PART 1 is AIFF, 2 AU,
 * 3 SPSD and 4 WAV. a build of no US_PART builds all four */
#ifdef US_PART
#define PCM_PART US_PART
#else
#define PCM_PART 0
#endif

/* a little-endian word at p, and a word's bytes swapped, which reads the
 * big-endian fields of AIFF and AU headers */
#define ADXB_LE16(p) (((Uint8 *)(p))[0] | (((Uint8 *)(p))[1] << 8))
#define ADXB_LE32(p)                                                       \
    (((Uint8 *)(p))[0] | (((Uint8 *)(p))[1] << 8) |                         \
     (((Uint8 *)(p))[2] << 16) | (((Uint8 *)(p))[3] << 24))
#define ADXB_SWAP16(x) ((((x) >> 8) & 0xff) | (((x) << 8) & 0xff00))
#define ADXB_SWAP32(x)                                                     \
    ((((x) >> 24) & 0xff) | (((x) >> 8) & 0xff00) |                         \
     (((x) << 8) & 0xff0000) | ((x) << 24))
/* the marks, read as little-endian words */
#define AIFF_FORM 0x4d524f46 /* "FORM" */
#define AIFF_AIFF 0x46464941 /* "AIFF" */
#define AIFF_COMM 0x4d4d4f43 /* "COMM" */
#define AIFF_SSND 0x444e5353 /* "SSND" */
#define AIFF_COMM_LEN 18
/* the 80-bit float's exponent for a mantissa read as a 16-bit integer */
#define AIFF_EXP_BIAS 0x400e
#define AU_SND 0x646e732e /* ".snd" */
#define AU_SD 0x0064732e /* ".sd" */
#define AU_ULAW 1
#define AU_PCM8 2
#define AU_PCM16 3
/* the total an AU header of another encoding gives */
#define AU_TOTAL_UNKNOWN 0x7fff0000
/* a header shorter than this is no AIFF or AU header */
#define AIFF_MIN_SIZE 0x1000
#define AU_MIN_SIZE 8

/* the US data the readers use, which the US image has at 0x8c67c3ec: the
 * u-law table, and the WAV reader's RIFF form type and data chunk ID */
extern Sint16 adxb_ulaw_tbl[256];
extern char *adxb_wave_id;
extern char *adxb_data_id;

/* EXEC_PREP and EXEC_END frame a step: the room get_wr gives, and n, the
 * samples of each channel the step copies, as many as the ring's end, the
 * room and the data allow; then the count of what it copied */
#define EXEC_PREP                                                          \
    if (adxb->stat == ADXB_STAT_PREP) {                                    \
        if (ADXPD_GetStat(adxb->xpd) == ADXPD_STAT_STOP) {                 \
            adxb->get_wr(adxb->get_obj, &dec->wpos, &dec->nroom,           \
                         &dec->nleft);                                     \
            n = dec->obufsize - dec->wpos;                                 \
            if (n > dec->nroom) {                                          \
                n = dec->nroom;                                            \
            }                                                              \
            if (n > dec->nblk) {                                           \
                n = dec->nblk;                                             \
            }                                                              \
            obuf = dec->obuf;                                              \
            obufl = obuf + dec->wpos;                                      \
            if (adxb->nch == 2) {                                          \
                obufr = obuf + (dec->obufdist + dec->wpos);
#define EXEC_END(dtlen)                                                    \
            adxb->dec_nsmpl = n;                                           \
            adxb->dec_dtlen = (dtlen);                                     \
            adxb->stat = ADXB_STAT_EXEC;                                   \
        }                                                                  \
    }                                                                      \
    if (adxb->stat == ADXB_STAT_EXEC) {                                    \
        adxb->add_wr(adxb->add_obj, adxb->dec_dtlen, adxb->dec_nsmpl);     \
        adxb->stat = ADXB_STAT_END;                                        \
    }

#if PCM_PART == 0 || PCM_PART == 1
/* read the AIFF header at hdr: the sample rate, channels, bits and frames
 * from its COMM chunk, and the address of the data from its SSND chunk's
 * offset. returns that address, or 0 for no FORM AIFF header or a short COMM
 * chunk */
#ifdef SA_US
Sint8 *ADX_ScanAiff(Sint8 *hdr, Sint32 *sfreq, Sint32 *nch, Sint32 *bps,
                    Sint32 *total)
{
    /* @hack spelling, from the permuter: register exp declared first, the
     * steps over the chunk header and the COMM fields written as p = 4 + p,
     * comm set before the last step and ssnd before data. each one alone
     * leaves the function 2 to 10 bytes short of the US 738 (0x8c669528 in
     * 1ST_READ.BIN) */
    register Uint16 exp;
    Uint16 w;
    Sint8 *p;
    Sint8 *end;
    /* @bug uninitialized: a header with no SSND chunk returns data as the
     * stack slot left it */
    Sint8 *data;
    Uint32 form;
    Sint32 len;
    Uint32 type;
    Uint32 id;
    Sint32 comm;
    Uint32 x;
    Sint32 ssnd;
    Uint32 ofst;

    p = hdr;
    ssnd = 0;
    comm = 0;

    form = ADXB_LE32(p);
    p += 4;
    x = ADXB_LE32(p);
    len = ADXB_SWAP32((Sint32)x);
    p += 4;
    type = ADXB_LE32(p);
    p += 4;
    if (form != AIFF_FORM || type != AIFF_AIFF) {
        return NULL;
    }
    end = p + len - 4;
    while (p < end) {
        id = ADXB_LE32(p);
        p = p + (4);
        x = ADXB_LE32(p);
        len = ADXB_SWAP32((Sint32)x);
        p = (4) + p;
        switch (id) {
        case AIFF_COMM:
            if (comm) {
                continue;
            }
            if (len < AIFF_COMM_LEN) {
                return NULL;
            }
            w = ADXB_LE16(p);
            *nch = ADXB_SWAP16(w);
            p = (2) + p;
            x = ADXB_LE32(p);
            *total = ADXB_SWAP32((Sint32)x);
            p = (4) + p;
            w = ADXB_LE16(p);
            *bps = ADXB_SWAP16(w);
            p += 2;
            w = ADXB_LE16(p);
            exp = ADXB_SWAP16(w);
            p += 2;
            w = ADXB_LE16(p);
            w = ADXB_SWAP16(w);
            *sfreq = w >> (AIFF_EXP_BIAS - exp);
            comm = 1;
            p = (8) + p;
            break;
        case AIFF_SSND:
            if (ssnd) {
                continue;
            }
            ofst = ADXB_LE32(p);
            ofst = ADXB_SWAP32(ofst);
            p += 4;
            ssnd = 1;
            data = p + ofst;
            break;
        default:
            p += (len + 1) & ~1;
            continue;
        }
        if (comm && ssnd) {
            break;
        }
    }
    return data;
}
#else
Sint8 *ADX_ScanAiff(Sint8 *hdr, Sint32 *sfreq, Sint32 *nch, Sint32 *bps,
                    Sint32 *total)
{
    Sint8 *p = hdr;
    Sint8 *end;
    /* @bug uninitialized: a header with no SSND chunk returns data as the
     * stack slot left it */
    Sint8 *data;
    Uint32 form;
    Sint32 len;
    Uint32 type;
    Uint32 id;
    Uint32 x;
    Uint32 ofst;
    Uint16 w;
    Uint16 exp;
    Sint32 comm = 0;
    Sint32 ssnd = 0;

    form = ADXB_LE32(p);
    p += 4;
    x = ADXB_LE32(p);
    len = ADXB_SWAP32((Sint32)x);
    p += 4;
    type = ADXB_LE32(p);
    p += 4;
    if (form != AIFF_FORM || type != AIFF_AIFF) {
        return NULL;
    }
    end = p + len - 4;
    while (p < end) {
        id = ADXB_LE32(p);
        p += 4;
        x = ADXB_LE32(p);
        len = ADXB_SWAP32((Sint32)x);
        p += 4;
        switch (id) {
        case AIFF_COMM:
            if (comm) {
                continue;
            }
            if (len < AIFF_COMM_LEN) {
                return NULL;
            }
            w = ADXB_LE16(p);
            *nch = ADXB_SWAP16(w);
            p += 2;
            x = ADXB_LE32(p);
            *total = ADXB_SWAP32((Sint32)x);
            p += 4;
            w = ADXB_LE16(p);
            *bps = ADXB_SWAP16(w);
            p += 2;
            w = ADXB_LE16(p);
            exp = ADXB_SWAP16(w);
            p += 2;
            w = ADXB_LE16(p);
            w = ADXB_SWAP16(w);
            *sfreq = w >> (AIFF_EXP_BIAS - exp);
            p += 8;
            comm = 1;
            break;
        case AIFF_SSND:
            if (ssnd) {
                continue;
            }
            ofst = ADXB_LE32(p);
            ofst = ADXB_SWAP32(ofst);
            p += 4;
            data = p + ofst;
            ssnd = 1;
            break;
        default:
            p += (len + 1) & ~1;
            continue;
        }
        if (comm && ssnd) {
            break;
        }
    }
    return data;
}
#endif

Sint32 ADXB_CheckAiff(Sint8 *hdr)
{
    if (memcmp(hdr, "FORM", 4) == 0 && memcmp(hdr + 8, "AIFF", 4) == 0) {
        return 1;
    }
    return 0;
}

/* read the AIFF header of size bytes at hdr. returns 0, or -1 for a header
 * shorter than AIFF_MIN_SIZE or one ADX_ScanAiff can't read */
Sint32 ADX_DecodeInfoAiff(Sint8 *hdr, Sint32 size, Sint16 *dtofs, Sint8 *enc,
                          Sint8 *bps, Sint8 *blklen, Sint8 *nch, Sint32 *sfreq,
                          Sint32 *total, Sint32 *blksmpl)
{
    Sint32 sf;
    Sint32 ch;
    Sint32 bits;
    Sint32 n;
    /* @hack register: data declared register, which swaps the saved hdr and
     * dtofs stack slots to the US build's (found by tools/us_permute.py;
     * plain, 0.908 of the words match, register 0.947) */
    register Sint8 *data;
    Sint16 ofs;

    if (size < AIFF_MIN_SIZE) {
        *dtofs = 0;
        return -1;
    }
    data = ADX_ScanAiff(hdr, &sf, &ch, &bits, &n);
    if (data == NULL) {
        return -1;
    }
    ofs = data - hdr;
    *dtofs = ofs;
    if (ofs <= 0) {
        return -1;
    }
    *sfreq = sf;
    *nch = ch;
    *bps = bits;
    *total = n;
    *enc = -1;
    *blklen = (*nch * *bps) / 8;
    *blksmpl = 1;
    return 0;
}

Sint32 ADXB_DecodeHeaderAiff(ADXB adxb, Sint8 *hdr, Sint32 size)
{
    Sint16 dtofs;
    Sint32 err;

    adxb->unk_02 = 1;
    err = ADX_DecodeInfoAiff(hdr, size, &dtofs, &adxb->enc, &adxb->bps,
                             &adxb->blklen, &adxb->nch, &adxb->sfreq,
                             &adxb->total, &adxb->blksmpl);
    if (err < 0) {
        return 0;
    }
    adxb->cof = 0;
    adxb->k1 = 0;
    adxb->k0 = 0;
    adxb->lp_type = 0;
    adxb->nloop = 0;
    adxb->lp_end_ofst = 0;
    adxb->lp_end_pos = 0;
    adxb->lp_start_ofst = 0;
    adxb->lp_start_pos = 0;
    adxb->lp_ins_nsmpl = 0;
    /* NOLINTNEXTLINE(bugprone-signed-char-misuse) */
    adxb->dec.nch = adxb->nch;
    /* NOLINTNEXTLINE(bugprone-signed-char-misuse) */
    adxb->dec.blklen = adxb->blklen;
    adxb->dec.blksmpl = adxb->blksmpl;
    adxb->dec.obuf = adxb->pcmbuf;
    adxb->dec.obufsize = adxb->pcmbsize;
    adxb->dec.obufdist = adxb->pcmbdist;
    adxb->dec.coef[0] = adxb->k0;
    adxb->dec.coef[1] = adxb->k1;
    adxb->dec.dly = adxb->dly;
    adxb->wpos = 0;
    adxb->nsmpl = 0;
    adxb->format = ADXB_FORMAT_AIFF;
    if (adxb->bps == 8) {
        adxb->pcmtype = ADXB_PCM_8;
    } else {
        adxb->pcmtype = ADXB_PCM_16;
    }
    memset(adxb->dly, 0, sizeof(adxb->dly));
    return dtofs;
}

/* 16-bit big-endian samples */
void ADXB_ExecOneAiff16(ADXB adxb)
{
    ADXB_DEC *dec = &adxb->dec;
    Sint16 *ibuf = (Sint16 *)dec->ibuf;
    Sint16 *obuf;
    Sint16 *obufl;
    Sint16 *obufr;
    Uint16 w;
    Sint32 n;
    Sint32 i;

    EXEC_PREP
                for (i = 0; i < n; i++) {
                    w = ibuf[i * 2];
                    obufl[i] = (w << 8) | (w >> 8);
                    w = ibuf[(i * 2) + 1];
                    obufr[i] = (w << 8) | (w >> 8);
                }
            } else {
                for (i = 0; i < n; i++) {
                    w = ibuf[i];
                    obufl[i] = (w << 8) | (w >> 8);
                }
            }
    EXEC_END(n * adxb->nch * 2)
}

/* 8-bit samples, into the high byte */
void ADXB_ExecOneAiff8(ADXB adxb)
{
    ADXB_DEC *dec = &adxb->dec;
    Uint8 *ibuf = (Uint8 *)dec->ibuf;
    Sint16 *obuf;
    Sint16 *obufl;
    Sint16 *obufr;
    Sint32 n;
    Sint32 i;

    EXEC_PREP
                for (i = 0; i < n; i++) {
                    obufl[i] = ibuf[i * 2] << 8;
                    obufr[i] = ibuf[(i * 2) + 1] << 8;
                }
            } else {
                for (i = 0; i < n; i++) {
                    obufl[i] = ibuf[i] << 8;
                }
            }
    EXEC_END(n * adxb->nch * 2)
}

void ADXB_ExecOneAiff(ADXB adxb)
{
    if (adxb->pcmtype == ADXB_PCM_8) {
        ADXB_ExecOneAiff8(adxb);
    } else {
        ADXB_ExecOneAiff16(adxb);
    }
}

#endif

#if PCM_PART == 0 || PCM_PART == 2
/* read the AU header at hdr. *pcmtype gets ADXB_PCM_4 for u-law, ADXB_PCM_8
 * for 8-bit and ADXB_PCM_16 for 16-bit samples. returns the address of the
 * data, or 0 for no .snd header, a header longer than size, or another
 * encoding */
#ifdef SA_US
Sint8 *ADX_ScanAu(Sint8 *hdr, Sint32 size, Sint32 *sfreq, Sint32 *nch,
                  Sint32 *bps, Sint32 *total, Sint32 *pcmtype)
{
    Sint8 *p = hdr;
    Uint32 x;
    Uint32 hdsize;
    Uint32 dtlen;
    Uint32 code;
    Sint32 y;

    x = ADXB_LE32(p);
    p += 4;
    if (x != AU_SND && x != AU_SD) {
        return NULL;
    }
    x = ADXB_LE32(p);
    hdsize = ADXB_SWAP32(x);
    p += 4;
    if (hdsize > (Uint32)size) {
        return NULL;
    }
    x = ADXB_LE32(p);
    dtlen = ADXB_SWAP32(x);
    p += 4;
    x = ADXB_LE32(p);
    code = ADXB_SWAP32(x);
    p += 4;
    switch (code) {
    case AU_ULAW:
        *pcmtype = ADXB_PCM_4;
        *bps = 8;
        break;
    case AU_PCM8:
        *pcmtype = ADXB_PCM_8;
        *bps = 8;
        break;
    case AU_PCM16:
        *pcmtype = ADXB_PCM_16;
        *bps = 16;
        break;
    default:
        return NULL;
    }
    y = ADXB_LE32(p);
    *sfreq = ADXB_SWAP32(y);
    p += 4;
    y = ADXB_LE32(p);
    *nch = ADXB_SWAP32(y);
    /* the US library picks the sample count with a switch, and returns once
     * past it */
    switch (*pcmtype) {
    case ADXB_PCM_4:
    case ADXB_PCM_8:
        *total = dtlen / *nch;
        break;
    case ADXB_PCM_16:
        *total = (dtlen / 2) / *nch;
        break;
    default:
        *total = AU_TOTAL_UNKNOWN;
        break;
    }
    return hdr + hdsize;
}
#else
Sint8 *ADX_ScanAu(Sint8 *hdr, Sint32 size, Sint32 *sfreq, Sint32 *nch,
                  Sint32 *bps, Sint32 *total, Sint32 *pcmtype)
{
    Sint8 *p = hdr;
    Uint32 x;
    Uint32 hdsize;
    Uint32 dtlen;
    Uint32 code;
    Sint32 y;

    x = ADXB_LE32(p);
    p += 4;
    if (x != AU_SND && x != AU_SD) {
        return NULL;
    }
    x = ADXB_LE32(p);
    hdsize = ADXB_SWAP32(x);
    p += 4;
    if (hdsize > (Uint32)size) {
        return NULL;
    }
    x = ADXB_LE32(p);
    dtlen = ADXB_SWAP32(x);
    p += 4;
    x = ADXB_LE32(p);
    code = ADXB_SWAP32(x);
    p += 4;
    switch (code) {
    case AU_ULAW:
        *pcmtype = ADXB_PCM_4;
        *bps = 8;
        break;
    case AU_PCM8:
        *pcmtype = ADXB_PCM_8;
        *bps = 8;
        break;
    case AU_PCM16:
        *pcmtype = ADXB_PCM_16;
        *bps = 16;
        break;
    default:
        return NULL;
    }
    y = ADXB_LE32(p);
    *sfreq = ADXB_SWAP32(y);
    p += 4;
    y = ADXB_LE32(p);
    *nch = ADXB_SWAP32(y);
    if (*pcmtype == ADXB_PCM_4 || *pcmtype == ADXB_PCM_8) {
        *total = dtlen / *nch;
        return hdr + hdsize;
    }
    if (*pcmtype == ADXB_PCM_16) {
        *total = (dtlen / 2) / *nch;
        return hdr + hdsize;
    }
    *total = AU_TOTAL_UNKNOWN;
    return hdr + hdsize;
}
#endif

Sint32 ADXB_CheckAu(Sint8 *hdr)
{
    if (memcmp(hdr, ".snd", 4) == 0 || memcmp(hdr, ".sd", 4) == 0) {
        return 1;
    }
    return 0;
}

/* read the AU header of size bytes at hdr. returns 0, or -1 for a header
 * shorter than AU_MIN_SIZE or one ADX_ScanAu can't read */
Sint32 ADX_DecodeInfoAu(Sint8 *hdr, Sint32 size, Sint16 *dtofs, Sint8 *enc,
                        Sint8 *bps, Sint8 *blklen, Sint8 *nch, Sint32 *sfreq,
                        Sint32 *total, Sint32 *blksmpl, Sint32 *pcmtype)
{
    Sint32 sf;
    Sint32 ch;
    Sint32 bits;
    Sint32 n;
    Sint8 *data;
    Sint16 ofs;

    if (size < AU_MIN_SIZE) {
        *dtofs = 0;
        return -1;
    }
    data = ADX_ScanAu(hdr, size, &sf, &ch, &bits, &n, pcmtype);
    if (data == NULL) {
        return -1;
    }
    ofs = data - hdr;
    *dtofs = ofs;
    if (ofs <= 0) {
        return -1;
    }
    *sfreq = sf;
    *nch = ch;
    *bps = bits;
    *total = n;
    *enc = -1;
    *blklen = (*nch * *bps) / 8;
    *blksmpl = 1;
    return 0;
}

Sint32 ADXB_DecodeHeaderAu(ADXB adxb, Sint8 *hdr, Sint32 size)
{
    Sint16 dtofs;
    Sint32 pcmtype;
    Sint32 err;

    adxb->unk_02 = 1;
    err = ADX_DecodeInfoAu(hdr, size, &dtofs, &adxb->enc, &adxb->bps,
                           &adxb->blklen, &adxb->nch, &adxb->sfreq,
                           &adxb->total, &adxb->blksmpl, &pcmtype);
    if (err < 0) {
        return 0;
    }
    adxb->cof = 0;
    adxb->k1 = 0;
    adxb->k0 = 0;
    adxb->lp_type = 0;
    adxb->nloop = 0;
    adxb->lp_end_ofst = 0;
    adxb->lp_end_pos = 0;
    adxb->lp_start_ofst = 0;
    adxb->lp_start_pos = 0;
    adxb->lp_ins_nsmpl = 0;
    /* NOLINTNEXTLINE(bugprone-signed-char-misuse) */
    adxb->dec.nch = adxb->nch;
    /* NOLINTNEXTLINE(bugprone-signed-char-misuse) */
    adxb->dec.blklen = adxb->blklen;
    adxb->dec.blksmpl = adxb->blksmpl;
    adxb->dec.obuf = adxb->pcmbuf;
    adxb->dec.obufsize = adxb->pcmbsize;
    adxb->dec.obufdist = adxb->pcmbdist;
    adxb->dec.coef[0] = adxb->k0;
    adxb->dec.coef[1] = adxb->k1;
    adxb->dec.dly = adxb->dly;
    adxb->wpos = 0;
    adxb->nsmpl = 0;
    adxb->format = ADXB_FORMAT_AU;
    adxb->pcmtype = pcmtype;
    memset(adxb->dly, 0, sizeof(adxb->dly));
    return dtofs;
}

/* 16-bit big-endian samples */
void ADXB_ExecOneAu16(ADXB adxb)
{
    ADXB_DEC *dec = &adxb->dec;
    Sint16 *ibuf = (Sint16 *)dec->ibuf;
    Sint16 *obuf;
    Sint16 *obufl;
    Sint16 *obufr;
    Uint16 w;
    Sint32 n;
    Sint32 i;

    EXEC_PREP
                for (i = 0; i < n; i++) {
                    w = ibuf[i * 2];
                    obufl[i] = (w << 8) | (w >> 8);
                    w = ibuf[(i * 2) + 1];
                    obufr[i] = (w << 8) | (w >> 8);
                }
            } else {
                for (i = 0; i < n; i++) {
                    w = ibuf[i];
                    obufl[i] = (w << 8) | (w >> 8);
                }
            }
    EXEC_END(n * adxb->nch * 2)
}

/* 8-bit samples, into the high byte. the step counts one byte for each
 * sample */
void ADXB_ExecOneAu8(ADXB adxb)
{
    ADXB_DEC *dec = &adxb->dec;
    Uint8 *ibuf = (Uint8 *)dec->ibuf;
    Sint16 *obuf;
    Sint16 *obufl;
    Sint16 *obufr;
    Sint32 n;
    Sint32 i;

    EXEC_PREP
                for (i = 0; i < n; i++) {
                    obufl[i] = ibuf[i * 2] << 8;
                    obufr[i] = ibuf[(i * 2) + 1] << 8;
                }
            } else {
                for (i = 0; i < n; i++) {
                    obufl[i] = ibuf[i] << 8;
                }
            }
    EXEC_END(n * adxb->nch)
}

/* u-law samples, through adxb_ulaw_tbl */
void ADXB_ExecOneAuUlaw(ADXB adxb)
{
    ADXB_DEC *dec = &adxb->dec;
    Uint8 *ibuf = (Uint8 *)dec->ibuf;
    Sint16 *obuf;
    Sint16 *obufl;
    Sint16 *obufr;
    Sint32 n;
    Sint32 i;

    EXEC_PREP
                for (i = 0; i < n; i++) {
                    obufl[i] = adxb_ulaw_tbl[ibuf[i * 2]];
                    obufr[i] = adxb_ulaw_tbl[ibuf[(i * 2) + 1]];
                }
            } else {
                for (i = 0; i < n; i++) {
                    obufl[i] = adxb_ulaw_tbl[ibuf[i]];
                }
            }
    EXEC_END(n * adxb->nch)
}

void ADXB_ExecOneAu(ADXB adxb)
{
    if (adxb->pcmtype == ADXB_PCM_4) {
        ADXB_ExecOneAuUlaw(adxb);
    } else if (adxb->pcmtype == ADXB_PCM_8) {
        ADXB_ExecOneAu8(adxb);
    } else {
        ADXB_ExecOneAu16(adxb);
    }
}

#endif

#if PCM_PART == 0 || PCM_PART == 3
/* read the SPSD header at hdr: the header's size from byte 7, the channels
 * from byte 9, the rate from 0x2a, and the sample format from byte 8, which
 * sets *pcmtype. the stores after the switch replace the block it sets: the
 * data is read as 16-bit samples, one channel */
Sint32 ADX_DecodeInfoSpsd(Sint8 *hdr, Sint32 size, Sint16 *dtofs, Sint8 *enc,
                          Sint8 *bps, Sint8 *blklen, Sint8 *nch, Sint32 *sfreq,
                          Sint32 *total, Sint32 *blksmpl, Sint16 *pcmtype)
{
    /* @hack spelling: bytes 7 and 9 read through p, a copy of hdr that the
     * switch sets to hdr + 12, the data length, and every length read through
     * p. with p = hdr + 12 (not p += 12) the constants 1 and 2 take R6 and R9
     * as in the US library and the function is 200 bytes; with p += 12 and
     * the last length through p, 196 bytes */
    Sint8 *p = hdr;
    Uint8 fmt;

    *dtofs = ((Uint8 *)p)[7] * 16;
    *nch = p[9] + 1;
    *sfreq = ((Uint16 *)hdr)[21];
    fmt = hdr[8];
    switch (p = hdr + 12, fmt) {
    case 0:
        *bps = 16;
        *blklen = *nch * 2;
        *blksmpl = 1;
        *total = *(Sint32 *)p / 2;
        *pcmtype = ADXB_PCM_16;
        break;
    case 1:
        *bps = 8;
        *blklen = *nch;
        *blksmpl = 1;
        *total = *(Sint32 *)p;
        *pcmtype = ADXB_PCM_8;
        break;
    case 2:
    case 3:
        *bps = 4;
        *blklen = *nch;
        *blksmpl = 2;
        *total = *(Sint32 *)p * 2;
        *pcmtype = ADXB_PCM_4;
        break;
    }
    *blklen = 2;
    *blksmpl = 1;
    *total = *(Sint32 *)p / 2;
    *bps = 16;
    *enc = -1;
    return 0;
}

Sint32 ADXB_DecodeHeaderSpsd(ADXB adxb, Sint8 *hdr, Sint32 size)
{
    Sint16 dtofs;
    Sint32 err;

    adxb->unk_02 = 1;
    err = ADX_DecodeInfoSpsd(hdr, size, &dtofs, &adxb->enc, &adxb->bps,
                             &adxb->blklen, &adxb->nch, &adxb->sfreq,
                             &adxb->total, &adxb->blksmpl, &adxb->pcmtype);
    if (err < 0) {
        return 0;
    }
    adxb->cof = 0;
    adxb->k1 = 0;
    adxb->k0 = 0;
    adxb->lp_type = 0;
    adxb->nloop = 0;
    adxb->lp_end_ofst = 0;
    adxb->lp_end_pos = 0;
    adxb->lp_start_ofst = 0;
    adxb->lp_start_pos = 0;
    adxb->lp_ins_nsmpl = 0;
    /* NOLINTNEXTLINE(bugprone-signed-char-misuse) */
    adxb->dec.nch = adxb->nch;
    /* NOLINTNEXTLINE(bugprone-signed-char-misuse) */
    adxb->dec.blklen = adxb->blklen;
    adxb->dec.blksmpl = adxb->blksmpl;
    adxb->dec.obuf = adxb->pcmbuf;
    adxb->dec.obufsize = adxb->pcmbsize;
    adxb->dec.obufdist = adxb->pcmbdist;
    adxb->dec.coef[0] = adxb->k0;
    adxb->dec.coef[1] = adxb->k1;
    adxb->dec.dly = adxb->dly;
    adxb->wpos = 0;
    adxb->nsmpl = 0;
    adxb->format = ADXB_FORMAT_SPSD;
    memset(adxb->dly, 0, sizeof(adxb->dly));
    return dtofs;
}

/* 16-bit samples. unlike SDK 1.20J's, this step reads two channels, whose
 * samples interleave */
void ADXB_ExecOneSpsd(ADXB adxb)
{
    ADXB_DEC *dec = &adxb->dec;
    Sint16 *ibuf = (Sint16 *)dec->ibuf;
    Sint16 *obuf;
    Sint16 *obufl;
    Sint16 *obufr;
    Sint32 n;
    Sint32 i;

    EXEC_PREP
                for (i = 0; i < n; i++) {
                    obufl[i] = ibuf[i * 2];
                    obufr[i] = ibuf[(i * 2) + 1];
                }
            } else {
                for (i = 0; i < n; i++) {
                    obufl[i] = ibuf[i];
                }
            }
    EXEC_END(n * adxb->nch * 2)
}

Sint32 ADXB_CheckSpsd(Sint8 *hdr)
{
    if (memcmp(hdr, "SPSD", 4) == 0) {
        return 1;
    }
    return 0;
}

#endif

#if PCM_PART == 0 || PCM_PART == 4
/* the body of a WAV file's fmt chunk */
typedef struct {
    Sint16 tag;
    Sint16 nch;
    Sint32 sfreq;
    Sint32 byterate;
    Sint16 blkalign;
    Sint16 bps;
} ADXB_WAVFMT;
/* where the fmt chunk's body starts: past the RIFF header's 12 bytes and the
 * chunk's ID and length */
#define WAV_FMT_BODY 20

/* read the WAV header of size bytes at hdr, as SDK 1.20J's
 * ADX_DecodeInfoWav, and set *pcmtype by the depth. 4-bit data now reads as
 * 16-bit output */
Sint32 ADX_DecodeInfoWav(Sint8 *hdr, Sint32 size, Sint16 *dtofs, Sint8 *enc,
                         Sint8 *bps, Sint8 *blklen, Sint8 *nch, Sint32 *sfreq,
                         Sint32 *total, Sint32 *blksmpl, Sint16 *pcmtype)
{
    ADXB_WAVFMT *fmt = (ADXB_WAVFMT *)(hdr + WAV_FMT_BODY);
    Sint32 *chunk = (Sint32 *)hdr;
    Sint32 i;
    Uint32 dtlen;

    for (i = 0; i < (Sint32)(size / sizeof(Sint32)); i++) {
        if (chunk[i] == *(Sint32 *)adxb_data_id) {
            break;
        }
    }
    if (i == (Sint32)(size / sizeof(Sint32))) {
        return -1;
    }
    dtlen = chunk[i + 1];
    *dtofs = (i + 2) * 4;
    *enc = -1;
    *sfreq = fmt->sfreq;
    *nch = fmt->nch;
    *bps = fmt->bps;
    *blklen = fmt->blkalign;
    *total = (Sint32)dtlen / *blklen;
    *blksmpl = 1;
    if (*bps == 16) {
        *pcmtype = ADXB_PCM_16;
    } else if (*bps == 8) {
        *pcmtype = ADXB_PCM_8;
    } else if (*bps == 4) {
        *blklen = *nch * 2;
        *blksmpl = 4;
        *total = dtlen / 2 / *nch;
        *bps = 16;
        *pcmtype = ADXB_PCM_4;
    }
    return 0;
}

Sint32 ADXB_DecodeHeaderWav(ADXB adxb, Sint8 *hdr, Sint32 size)
{
    Sint16 dtofs;
    Sint32 err;

    adxb->unk_02 = 1;
    err = ADX_DecodeInfoWav(hdr, size, &dtofs, &adxb->enc, &adxb->bps,
                            &adxb->blklen, &adxb->nch, &adxb->sfreq,
                            &adxb->total, &adxb->blksmpl, &adxb->pcmtype);
    if (err < 0) {
        return 0;
    }
    adxb->cof = 0;
    adxb->k1 = 0;
    adxb->k0 = 0;
    adxb->lp_type = 0;
    adxb->nloop = 0;
    adxb->lp_end_ofst = 0;
    adxb->lp_end_pos = 0;
    adxb->lp_start_ofst = 0;
    adxb->lp_start_pos = 0;
    adxb->lp_ins_nsmpl = 0;
    /* NOLINTNEXTLINE(bugprone-signed-char-misuse) */
    adxb->dec.nch = adxb->nch;
    /* NOLINTNEXTLINE(bugprone-signed-char-misuse) */
    adxb->dec.blklen = adxb->blklen;
    adxb->dec.blksmpl = adxb->blksmpl;
    adxb->dec.obuf = adxb->pcmbuf;
    adxb->dec.obufsize = adxb->pcmbsize;
    adxb->dec.obufdist = adxb->pcmbdist;
    adxb->dec.coef[0] = adxb->k0;
    adxb->dec.coef[1] = adxb->k1;
    adxb->dec.dly = adxb->dly;
    adxb->wpos = 0;
    adxb->nsmpl = 0;
    adxb->format = ADXB_FORMAT_WAV;
    memset(adxb->dly, 0, sizeof(adxb->dly));
    return dtofs;
}

/* 16-bit samples */
void ADXB_ExecOneWav16(ADXB adxb)
{
    ADXB_DEC *dec = &adxb->dec;
    Sint16 *ibuf = (Sint16 *)dec->ibuf;
    Sint16 *obuf;
    Sint16 *obufl;
    Sint16 *obufr;
    Sint32 n;
    Sint32 i;

    EXEC_PREP
                for (i = 0; i < n; i++) {
                    obufl[i] = ibuf[i * 2];
                    obufr[i] = ibuf[(i * 2) + 1];
                }
            } else {
                for (i = 0; i < n; i++) {
                    obufl[i] = ibuf[i];
                }
            }
    EXEC_END(n * adxb->nch * 2)
}

/* 8-bit samples. two channels' go into the high byte, but one channel's go
 * into the low byte as they are */
void ADXB_ExecOneWav8(ADXB adxb)
{
    ADXB_DEC *dec = &adxb->dec;
    Uint8 *ibuf = (Uint8 *)dec->ibuf;
    Sint16 *obuf;
    Sint16 *obufl;
    Sint16 *obufr;
    Sint32 n;
    Sint32 i;

    EXEC_PREP
                for (i = 0; i < n; i++) {
                    obufl[i] = ibuf[i * 2] << 8;
                    obufr[i] = ibuf[(i * 2) + 1] << 8;
                }
            } else {
                for (i = 0; i < n; i++) {
                    obufl[i] = ibuf[i];
                }
            }
    EXEC_END(n * adxb->nch)
}

/* 4-bit data, as SDK 1.20J's ADXB_ExecOneWav4 */
void ADXB_ExecOneWav4(ADXB adxb)
{
    ADXB_DEC *dec = &adxb->dec;
    Uint8 *ibuf = (Uint8 *)dec->ibuf;
    Sint16 *obuf;
    Sint16 *obufl;
    Sint16 *obufr;
    Sint32 n;
    Sint32 i;

    EXEC_PREP
                for (i = 0; i < n; i++) {
                    obufl[i] = (ibuf[(i * 4) + 2] << 8) | ibuf[i * 4];
                    obufr[i] = (ibuf[(i * 4) + 3] << 8) | ibuf[(i * 4) + 1];
                }
            } else {
                for (i = 0; i < n; i++) {
                    obufl[i] = (ibuf[(i * 2) + 1] << 8) | ibuf[i * 2];
                }
            }
    EXEC_END(n * adxb->nch * 2)
}

Sint32 ADXB_CheckWav(Sint8 *hdr)
{
    if (memcmp(hdr, "RIFF", 4) == 0 && memcmp(hdr + 8, "WAVE", 4) == 0) {
        return 1;
    }
    return 0;
}

void ADXB_ExecOneWav(ADXB adxb)
{
    if (adxb->pcmtype == ADXB_PCM_4) {
        ADXB_ExecOneWav4(adxb);
    } else if (adxb->pcmtype == ADXB_PCM_8) {
        ADXB_ExecOneWav8(adxb);
    } else if (adxb->pcmtype == ADXB_PCM_16) {
        ADXB_ExecOneWav16(adxb);
    }
}
#endif
#else

/* byte offsets in the header */
#define SPSD_HDSIZE 0x07 /* the header's size, in SPSD_HDSIZE_UNIT bytes */
#define SPSD_FORMAT 0x08 /* the sample format's code */
/* the channel code, in the bits SPSD_CHCODE_MASK selects */
#define SPSD_CHCODE 0x09
#define SPSD_DTLEN 0x0c /* the data's length in bytes */
#define SPSD_UNK_16 0x16
#define SPSD_UNK_1E 0x1e
#define SPSD_UNK_1F 0x1f
#define SPSD_SFREQ 0x2a /* the sample rate, in hertz */
#define SPSD_CH 0x30 /* a table of SPSD_CH_LEN bytes for each channel */

#define SPSD_HDSIZE_UNIT 16
#define SPSD_CHCODE_MASK 3
#define SPSD_CH_LEN 4

void *nlsndStreamGetHdInfo(void *info, Sint32 *hdsize)
{
    *hdsize = ((Uint8 *)info)[SPSD_HDSIZE] * SPSD_HDSIZE_UNIT;
    return info;
}

Sint32 nlsndStreamGetParam(void *info, Sint32 no, Sint16 ch)
{
    Sint8 *hdr = info;
    Sint32 nch;
    Sint32 bits;
    Sint32 len;

    len = *(Sint32 *)(hdr + SPSD_DTLEN);
#ifdef NONMATCHING
    /* repairs the unset nch and bits the tags below name. this side starts
     * both at -1, which the function returns for an unknown no. so NLSND_NCH
     * and NLSND_BPS answer -1 for a code no case names */
    nch = -1;
    bits = -1;
#endif
    /* @bug uninitialized: a channel code of 3 sets no nch, so NLSND_NSMPL
     * and NLSND_NCH read R14 as the caller left it (0x8c677966, 0x8c67796e).
     * ADX_DecodeInfoSpsd keeps info in R14, so its channel count is the low
     * byte of the header's address (0x8c67568a, 0x8c675690) */
    switch (hdr[SPSD_CHCODE] & SPSD_CHCODE_MASK) {
    case 0:
        nch = 1;
        break;
    case 1:
        nch = 2;
        break;
    case 2:
        nch = 4;
        break;
    }
    /* @bug uninitialized: a format other than 0 to 3 sets no bits, so
     * NLSND_BPS and NLSND_NSMPL read R7 as the caller left it (0x8c677952,
     * 0x8c67795e). ADX_DecodeInfoSpsd leaves its enc pointer in R7, so its
     * bits per sample are that pointer's low byte (0x8c6756a4, 0x8c6756a8) */
    switch (hdr[SPSD_FORMAT]) {
    case 0:
        bits = 16;
        break;
    case 1:
        bits = 8;
        break;
    case 2:
    case 3:
        bits = 4;
        break;
    }
    switch (no) {
    case NLSND_SFREQ:
        return *(Uint16 *)(hdr + SPSD_SFREQ);
    case NLSND_BPS:
        return bits;
    case NLSND_NSMPL:
        return len * 8 / bits / nch;
    case NLSND_DTLEN:
        return len;
    case NLSND_NCH:
        return nch;
    case NLSND_CH_BYTE_1:
        return *(Uint8 *)(hdr + SPSD_CH + (ch * SPSD_CH_LEN) + 1);
    case NLSND_CH_BYTE_2:
        return *(Uint8 *)(hdr + SPSD_CH + (ch * SPSD_CH_LEN) + 2);
    case NLSND_CH0_BYTE_3_LOW:
        return ((Uint8 *)hdr)[SPSD_CH + 3] & 0x0f;
    case NLSND_CH0_BYTE_3_HIGH:
        return (((Uint8 *)hdr)[SPSD_CH + 3] & 0xf0) >> 4;
    case NLSND_UNK_16:
        if (((Uint8 *)hdr)[SPSD_UNK_1F] != 0) {
            return 0;
        }
        /* @hack spelling: the value through len, the local case NLSND_DTLEN
         * returns, so that both cases share one return of it (0x8c6779b6).
         * SHC then also keeps hdr + SPSD_CH + 3 in R11 (saved at 0x8c6778c2).
         * in a local of its own, 129 of 138 words differ */
        len = *(Uint16 *)(hdr + SPSD_UNK_16) >> 6;
        if (len == 0) {
            return 1;
        }
        return len;
    case NLSND_UNK_1E:
        return ((Uint8 *)hdr)[SPSD_UNK_1E];
    }
    return -1;
}
#endif
