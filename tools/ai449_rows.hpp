// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Shared row-v2 / candidate-math primitives for the
// corpus-449 I1 extractor and I2 trainer
// (docs/AI_CORPUS449_FREEZE.md sections 1, 2, 9.7, 9.11,
// 9.17). Class (A): authored inert wave 38, single-TU
// syntax-checked then; wave-39 validation edits are
// syntax-check DEFERRED/UNCOMPILED (WAVE39/40_AUDIT).
// Tools are outside
// CMake; no includer yet, no link); no smoke
// has run and no I-item is checked by this file existing.
// Scope pinned section 9.17: only the fully-pinned
// primitives -- 80-byte row layout, feat[64] definition,
// soft-min loss/gradient in double, bundle-row join
// record, row validation. Extractor/trainer/probe tool
// bodies remain owed (section 9.17 blockers).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>

#include "flitzsound/enhanced_tables.hpp"

namespace flitzsound::ai449 {

// Row format v2 (freeze section 2): 80 bytes, little-endian
// row files (section 2) on an assumed little-endian host
// (section 9.16 pins POSIX, not endianness; struct fwrite
// would be host-endian — offsets asserted, endian not);
// static_asserts pin size and every field offset.
struct RowV2 {
    int8_t feat[65];    // 0-63 shipped, 64 bundle logit
    uint8_t pad0[3];    // = 0
    uint16_t p_enh;     // Q15, 1..32767
    uint16_t p_bundle;  // Q15, 1..32767
    uint8_t bit;        // 0|1
    uint8_t pad1[3];    // = 0
    int32_t leaf_id;
};
static_assert(sizeof(RowV2) == 80);
static_assert(offsetof(RowV2, feat) == 0);
static_assert(offsetof(RowV2, pad0) == 65);
static_assert(offsetof(RowV2, p_enh) == 68);
static_assert(offsetof(RowV2, p_bundle) == 70);
static_assert(offsetof(RowV2, bit) == 72);
static_assert(offsetof(RowV2, pad1) == 73);
static_assert(offsetof(RowV2, leaf_id) == 76);

// Probe/I6 per-row join record (sections 9.7, 9.11):
// p_bundle u16 @0, bit u8 @2, pad u8=0 @3, leaf_id u32 @4.
struct BundleRow {
    uint16_t p_bundle;
    uint8_t bit;
    uint8_t pad;  // = 0
    uint32_t leaf_id;
};
static_assert(sizeof(BundleRow) == 8);
static_assert(offsetof(BundleRow, p_bundle) == 0);
static_assert(offsetof(BundleRow, bit) == 2);
static_assert(offsetof(BundleRow, pad) == 3);
static_assert(offsetof(BundleRow, leaf_id) == 4);

[[noreturn]] inline void rows_fail(const std::string& what) {
    throw std::runtime_error("ai449 rows: " + what);
}

// round_div, halves away from zero (freeze section 1;
// identical form to codec.cpp mode3_round_div).
inline int64_t round_div_away(int64_t num, int64_t den) {
    return num >= 0 ? (num + den / 2) / den
                    : -((-num + den / 2) / den);
}

inline int clamp_feat(int64_t q) {
    return static_cast<int>(
        std::max<int64_t>(-127, std::min<int64_t>(127, q)));
}

// feat[64] (freeze section 1): shipped feature-0 form
// applied to p_bundle. No float logit anywhere.
inline int8_t bundle_logit_feat(int p_bundle) {
    const int p = std::max(1, std::min(32767, p_bundle));
    return static_cast<int8_t>(clamp_feat(
        round_div_away(detail::kLogitQ12[p], 256)));
}

// Trainer load assertion (freeze section 1 check 1) plus
// layout invariants; abort on any mismatch, never repair.
inline void validate_row_v2(const RowV2& r) {
    if (r.pad0[0] || r.pad0[1] || r.pad0[2] || r.pad1[0] ||
        r.pad1[1] || r.pad1[2])
        rows_fail("row v2 pad bytes nonzero");
    if (r.p_enh < 1 || r.p_enh > 32767)
        rows_fail("row v2 p_enh out of Q15 range");
    if (r.p_bundle < 1 || r.p_bundle > 32767)
        rows_fail("row v2 p_bundle out of Q15 range");
    if (r.bit > 1) rows_fail("row v2 bit not 0|1");
    for (int i = 0; i < 65; ++i)
        if (r.feat[i] < -127)
            rows_fail("row v2 feat below -127 clamp");
    if (r.leaf_id <= 0) rows_fail("row v2 leaf_id not > 0");
    if (r.feat[64] != bundle_logit_feat(r.p_bundle))
        rows_fail("row v2 feat[64] != logit_feat(p_bundle)");
}

inline void validate_bundle_row(const BundleRow& r) {
    if (r.pad) rows_fail("bundle row pad nonzero");
    if (r.p_bundle < 1 || r.p_bundle > 32767)
        rows_fail("bundle row p_bundle out of Q15 range");
    if (r.bit > 1) rows_fail("bundle row bit not 0|1");
    if (r.leaf_id == 0) rows_fail("bundle row leaf_id zero");
}

// Candidate math (freeze section 1), double precision,
// exact sigmoid/softplus, no LUT (section 9.7).
inline constexpr double kSoftminTau = 0.05;  // nats

inline double softplus_stable(double x) {
    return x > 0 ? x + std::log1p(std::exp(-x))
                 : std::log1p(std::exp(x));
}

inline double sigmoid_stable(double x) {
    return x >= 0 ? 1.0 / (1.0 + std::exp(-x))
                  : std::exp(x) / (1.0 + std::exp(x));
}

// CE_mlp in nats: softplus(L) - y*L, where the caller
// forms L = logit(p_enh/32768) + delta (float delta).
inline double ce_mlp_nats(double logit_l, int y) {
    if (y != 0 && y != 1) rows_fail("ce_mlp y not 0|1");
    return softplus_stable(logit_l) - y * logit_l;
}

// CE_bundle in nats from the stored Q15 p_bundle.
inline double ce_bundle_nats(int p_bundle, int y) {
    if (y != 0 && y != 1) rows_fail("ce_bundle y not 0|1");
    if (p_bundle < 1 || p_bundle > 32767)
        rows_fail("ce_bundle p_bundle out of Q15 range");
    const double p = p_bundle / 32768.0;
    return -(y * std::log(p) + (1 - y) * std::log(1.0 - p));
}

// loss_row = softmin_tau(CE_mlp, CE_bundle) + 0.1*CE_mlp,
// stable form mandatory (freeze section 1).
inline double softmin_loss_row(double ce_mlp, double ce_bundle) {
    const double m = std::min(ce_mlp, ce_bundle);
    const double softmin =
        m - kSoftminTau *
                std::log(std::exp(-(ce_mlp - m) / kSoftminTau) +
                         std::exp(-(ce_bundle - m) / kSoftminTau));
    return softmin + 0.1 * ce_mlp;
}

// d loss_row / d CE_mlp =
// sigmoid((CE_bundle - CE_mlp)/tau) + 0.1 (section 1).
// The I2 finite-difference check (section 9.7: central
// difference, first 1024 emitted sel244 training rows,
// eps 1e-6, rel tol 1e-5) differentiates softmin_loss_row
// through ce_mlp_nats against this weight times
// d CE_mlp/dL = sigmoid(L) - y.
inline double softmin_grad_weight(double ce_mlp,
                                  double ce_bundle) {
    return sigmoid_stable((ce_bundle - ce_mlp) / kSoftminTau) +
           0.1;
}

}  // namespace flitzsound::ai449
