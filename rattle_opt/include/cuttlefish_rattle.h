// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void cuttlefish_rattle_r5g6b5_batch_base(
    const float* src_ptr, size_t src_len,
    uint16_t* dst_ptr, size_t dst_len,
    size_t width, size_t height,
    size_t batch_idx, size_t batch_size);

void cuttlefish_rattle_r5g6b5_batch_opt(
    const float* src_ptr, size_t src_len,
    uint16_t* dst_ptr, size_t dst_len,
    size_t width, size_t height,
    size_t batch_idx, size_t batch_size);

void cuttlefish_rattle_rgba_unorm8_batch_base(
    const float* src_ptr, size_t src_len,
    uint8_t* dst_ptr, size_t dst_len,
    size_t width, size_t height,
    size_t batch_idx, size_t batch_size);

void cuttlefish_rattle_rgba_unorm8_batch_opt(
    const float* src_ptr, size_t src_len,
    uint8_t* dst_ptr, size_t dst_len,
    size_t width, size_t height,
    size_t batch_idx, size_t batch_size);

#ifdef __cplusplus
}
#endif
