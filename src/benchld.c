/* BenchLd: adjustable DSP and memory stress effect for Zoom MS ZDL. */
#include <stdint.h>

#include "benchld_params.h"

#ifndef BENCHLD_AUDIO_FUNC
#define BENCHLD_AUDIO_FUNC Fx_MOD_BenchLd
#endif

#pragma CODE_SECTION(BENCHLD_AUDIO_FUNC, ".audio")

#define BL_MAGIC 0x444C424Eu  /* "NBLD" */
#define BL_VER   1u
#define BT_MAGIC 0x4D4C5442u  /* "BTLM" */
#define BT_VER   1u

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t blocks;
    float acc;
} BlState;

typedef struct {
    uint32_t magic;      /* "BTLM" */
    uint32_t version;
    uint32_t blocks;
    uint32_t alive;
    uint32_t alu_ui;     /* 0..4000 */
    uint32_t mem_ui;     /* 0..4000 */
    uint32_t stride_ui;  /* 100..4000, 100 = 1 float */
    uint32_t write_ui;   /* 0..100 */
    uint32_t mix_ui;     /* 0..100 */
    uint32_t spare[7];
} BlTelemetry;

_Pragma("FUNC_ALWAYS_INLINE(bl_ui)")
static inline float bl_ui(float raw, float def_ui)
{
    /* ZDL passes UI * 0.01: 100 -> 1.0, 4000 -> 40.0. */
    if (!(raw >= 0.0f && raw <= 100.0f)) return def_ui;
    return raw * 100.0f;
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
    BlTelemetry *tm;
    volatile float *buf;
    uint32_t cap, alu, mem, stride, write_thresh, idx, j;
    float acc, sum, mix, residue;
    float alu_ui, mem_ui, stride_ui, write_ui, mix_ui;
    int i;

    *dst = *src;
    if (!desc) return;
    base = (uintptr_t)desc[0];
    end = (uintptr_t)desc[1];
    if (!base || end <= base ||
        (end - base) < (sizeof(BlState) + sizeof(BlTelemetry) + 4u)) return;

    st = (BlState *)base;
    if (st->magic != BL_MAGIC || st->version != BL_VER) {
        st->magic = BL_MAGIC;
        st->version = BL_VER;
        st->blocks = 0u;
        st->acc = 0.001f;
    }
    st->blocks++;

    alu_ui = bl_ui(params[BENCHLD_ALU_SLOT], 0.0f);
    mem_ui = bl_ui(params[BENCHLD_MEM_SLOT], 0.0f);
    stride_ui = bl_ui(params[BENCHLD_STRIDE_SLOT], 100.0f);
    write_ui = bl_ui(params[BENCHLD_WRITE_SLOT], 0.0f);
    mix_ui = bl_ui(params[BENCHLD_MIX_SLOT], 0.0f);

    tm = (BlTelemetry *)(void *)(end - sizeof(BlTelemetry));
    if (tm->magic != BT_MAGIC || tm->version != BT_VER) {
        uint32_t k;
        tm->magic = BT_MAGIC;
        tm->version = BT_VER;
        for (k = 0u; k < 7u; k++) tm->spare[k] = 0u;
    }
    tm->blocks = st->blocks;
    tm->alive = 0x424C4431u;  /* "BLD1" */
    tm->alu_ui = (uint32_t)(int32_t)(alu_ui + 0.5f);
    tm->mem_ui = (uint32_t)(int32_t)(mem_ui + 0.5f);
    tm->stride_ui = (uint32_t)(int32_t)(stride_ui + 0.5f);
    tm->write_ui = (uint32_t)(int32_t)(write_ui + 0.5f);
    tm->mix_ui = (uint32_t)(int32_t)(mix_ui + 0.5f);

    if (params[0] < 0.5f) return;

    alu = tm->alu_ui;
    mem = tm->mem_ui;
    stride = (uint32_t)(int32_t)(stride_ui * 0.01f + 0.5f);
    write_thresh = tm->write_ui;
    mix = mix_ui * 0.01f;

    if (alu > 4000u) alu = 4000u;
    if (mem > 4000u) mem = 4000u;
    if (stride < 1u) stride = 1u;
    if (stride > 40u) stride = 40u;
    if (write_thresh > 100u) write_thresh = 100u;
    if (mix < 0.0f) mix = 0.0f;
    if (mix > 1.0f) mix = 1.0f;

    buf = (volatile float *)(void *)(base + sizeof(BlState));
    cap = (uint32_t)((end - base - sizeof(BlState) - sizeof(BlTelemetry)) >> 2);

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
