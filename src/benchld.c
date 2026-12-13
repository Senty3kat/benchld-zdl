/* BenchLd: adjustable DSP and memory stress effect for Zoom MS ZDL. */
#include <stdint.h>

#include "benchld_params.h"

#ifndef BENCHLD_AUDIO_FUNC
#define BENCHLD_AUDIO_FUNC Fx_MOD_BenchLd
#endif

#pragma CODE_SECTION(BENCHLD_AUDIO_FUNC, ".audio")

#define BL_MAGIC 0x444C424Eu  /* "NBLD" */
#define BL_VER   1u

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t blocks;
    float acc;
} BlState;

_Pragma("FUNC_ALWAYS_INLINE(bl_ui)")
static inline float bl_ui(float raw, float def_ui)
{
    if (!(raw >= 0.0f && raw <= 100.0f)) return def_ui;
    if (raw <= 1.0f) return raw * 100.0f;
    return raw;
}

void BENCHLD_AUDIO_FUNC(unsigned int *ctx)
{
    float *params = (float *)ctx[1];
    float *fx = (float *)ctx[5];
    unsigned int *src = (unsigned int *)ctx[12];
    unsigned int *dst = *(unsigned int **)ctx[11];
    volatile unsigned int *desc = (volatile unsigned int *)ctx[3];
    uintptr_t base, end;
    BlState *st;
    volatile float *buf;
    uint32_t cap, alu, mem, stride, write_thresh, idx, j;
    float acc, sum, mix, residue;
    int i;

    *dst = *src;
    if (!desc) return;
    base = (uintptr_t)desc[0];
    end = (uintptr_t)desc[1];
    if (!base || end <= base || (end - base) < (sizeof(BlState) + 4u)) return;

    st = (BlState *)base;
    if (st->magic != BL_MAGIC || st->version != BL_VER) {
        st->magic = BL_MAGIC;
        st->version = BL_VER;
        st->blocks = 0u;
        st->acc = 0.001f;
    }
    st->blocks++;

    if (params[0] < 0.5f) return;

    alu = (uint32_t)(int32_t)(bl_ui(params[BENCHLD_ALU_SLOT], 0.0f) + 0.5f);
    mem = (uint32_t)(int32_t)(bl_ui(params[BENCHLD_MEM_SLOT], 0.0f) + 0.5f);
    stride = (uint32_t)(int32_t)(bl_ui(params[BENCHLD_STRIDE_SLOT], 1.0f) + 0.5f);
    write_thresh = (uint32_t)(int32_t)(bl_ui(params[BENCHLD_WRITE_SLOT], 0.0f) + 0.5f);
    mix = bl_ui(params[BENCHLD_MIX_SLOT], 0.0f) * 0.01f;

    if (alu > 100u) alu = 100u;
    if (mem > 100u) mem = 100u;
    if (stride < 1u) stride = 1u;
    if (stride > 32u) stride = 32u;
    if (write_thresh > 100u) write_thresh = 100u;
    if (mix < 0.0f) mix = 0.0f;
    if (mix > 1.0f) mix = 1.0f;

    alu *= 40u;
    mem *= 40u;

    buf = (volatile float *)(void *)(base + sizeof(BlState));
    cap = (uint32_t)((end - base - sizeof(BlState)) >> 2);

    acc = st->acc;
    sum = 0.0f;
    for (j = 0u; j < alu; j++) {
        acc = acc * 0.9998779296875f + 0.0001220703125f;
    }
    if (acc > 1000.0f) acc *= 0.5f;

    idx = 0u;
    for (j = 0u; j < mem; j++) {
        float v = buf[idx];
        sum += v;
        if ((j & 31u) < write_thresh) {
            buf[idx] = v + acc * 0.000001f;
        }
        idx += stride;
        if (idx >= cap) idx -= cap;
    }

    st->acc = acc + sum * 0.000001f;
    residue = st->acc * 0.000001f;
    for (i = 0; i < 16; i++) {
        fx[i] = fx[i] * (1.0f - mix) + residue * mix;
    }
}
