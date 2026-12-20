/* Ninja's matrix stack for the game's functional tests: the current matrix
 * apart from the stack, as XMTRX is on the console, and the stack in the
 * game's memory that njInitMatrix names. a test that wants calls of its own
 * defines every function here, or none */
#include <string.h>

#include "xmtrx.h"

NJS_MATRIX *_nj_current_matrix_ptr_;
NJS_MATRIX *_nj_base_matrix_ptr_;
Sint32 _max_stack_size_;
Sint32 _stack_size_;
Int _nj_matrix_flag_;
NJS_MATRIX host_xmtrx = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};

NJS_MATRIX *host_matrix(NJS_MATRIX *m)
{
    return m != NULL ? m : &host_xmtrx;
}

void host_identity(NJS_MATRIX *m)
{
    static const NJS_MATRIX unit = {1, 0, 0, 0, 0, 1, 0, 0,
                                    0, 0, 1, 0, 0, 0, 0, 1};

    memcpy(m, unit, sizeof unit);
}

/* the stack holds one matrix, the unit, in m[0] and XMTRX */
void njInitMatrix(NJS_MATRIX *m, Sint32 n, Int flag)
{
    _stack_size_ = 1;
    _max_stack_size_ = n;
    _nj_matrix_flag_ = flag;
    _nj_current_matrix_ptr_ = m;
    _nj_base_matrix_ptr_ = m;
    host_identity(m);
    host_identity(&host_xmtrx);
}

void njClearMatrix(void)
{
    _stack_size_ = 1;
    _nj_current_matrix_ptr_ = _nj_base_matrix_ptr_;
    memcpy(host_xmtrx, *_nj_current_matrix_ptr_, sizeof host_xmtrx);
}

/* store XMTRX in the top's slot and move the top up. with m null XMTRX
 * stays and the new top takes it too; else XMTRX takes m */
Bool njPushMatrix(NJS_MATRIX *m)
{
    NJS_MATRIX *top = _nj_current_matrix_ptr_;

    if (_stack_size_ >= _max_stack_size_) {
        return FALSE;
    }
    _stack_size_++;
    memcpy(*top, host_xmtrx, sizeof host_xmtrx);
    _nj_current_matrix_ptr_ = top + 1;
    if (m == NULL) {
        memcpy(*(top + 1), host_xmtrx, sizeof host_xmtrx);
    } else {
        memcpy(host_xmtrx, *m, sizeof host_xmtrx);
    }
    return TRUE;
}

/* move the top down n slots and load XMTRX from it. refuses an n of the
 * depth or more */
Bool njPopMatrix(Uint32 n)
{
    Sint32 depth = (Sint32)((Uint32)_stack_size_ - n);

    if ((Sint32)n < 0 || depth <= 0) {
        return FALSE;
    }
    _stack_size_ = depth;
    _nj_current_matrix_ptr_ -= n;
    memcpy(host_xmtrx, *_nj_current_matrix_ptr_, sizeof host_xmtrx);
    return TRUE;
}

void njUnitMatrix(NJS_MATRIX *m)
{
    host_identity(host_matrix(m));
}

void njGetMatrix(NJS_MATRIX *m)
{
    memcpy(*m, host_xmtrx, sizeof host_xmtrx);
}

/* md = ms; a null md is XMTRX, a null ms XMTRX too */
void njSetMatrix(NJS_MATRIX *md, NJS_MATRIX *ms)
{
    memmove(*host_matrix(md), *host_matrix(ms), sizeof host_xmtrx);
}
