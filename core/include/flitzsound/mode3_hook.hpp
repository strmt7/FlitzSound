// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// R7 mode-3 tables hook interface (docs/AI_CORPUS449_FREEZE.md
// sections 9.10-9.16). Class (A): authored inert/uncompiled in
// wave 37; no build target references this header yet. The hook
// implementation lands in core/src/codec.cpp (class L) only in a
// RAM-safe slot with the section 9.9 conformance + round-trip
// bit-identity smoke. Nothing here authorises dumps or training
// (B1-B3 unchanged).
//
// The tables view replaces only the fitted mode3_tables.hpp
// arrays (17 spans, section 9.14.6). Correction/localmax/logit/
// sigmoid/odds/gelu tables remain shipped constants in both
// views (sections 9.11, 9.15.4). View identity is not
// recomputable from the spans: shipped identity is the packed
// blob SHA-256 (including odds/gelu/MLP), candidate identity is
// the full bundle.txt bytes hash (including dropped sections);
// validation checks format and caller-expected equality only.
#pragma once

#include <cstdint>
#include <functional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>

#include "flitzsound/mode3_tables.hpp"

namespace flitzsound {

enum class Mode3TablesKind { kShipped, kCandidate };

// Span field names/shapes are the section 9.14.6 contract.
// Bundle spans are present for both kinds; the nine MLP spans
// are present iff kind == kShipped and empty iff kCandidate
// (section 9.14.4). feature_count is 64|65 (shipped implies
// 64; candidate 65 is metadata-only, nothing sizes from it);
// hidden is 48. identity is 64-char lowercase hex.
struct Mode3TablesView {
    Mode3TablesKind kind = Mode3TablesKind::kCandidate;
    std::string_view identity;
    int feature_count = 0;
    int hidden = 0;
    std::span<const uint16_t> warm_ctx;      // [24][8]
    std::span<const uint16_t> warm_isse;     // [24][16][8]
    std::span<const uint16_t> warm_cross7;   // [24][65]
    std::span<const uint16_t> cs_ctx_q1;     // [24][8]
    std::span<const uint16_t> cs_ctx2_q1;    // [24][8]
    std::span<const int32_t> iw0;            // [512]
    std::span<const int32_t> iw1;            // [512]
    std::span<const int8_t> feat_delta_step; // [2][32][24][2][9]
    std::span<const int8_t> mlp_w0;          // [48][64]
    std::span<const int32_t> mlp_mult0;      // [48]
    std::span<const int32_t> mlp_bias0;      // [48]
    std::span<const int8_t> mlp_w1;          // [48][48]
    std::span<const int32_t> mlp_mult1;      // [48]
    std::span<const int32_t> mlp_bias1;      // [48]
    std::span<const int8_t> mlp_w2;          // [48]
    std::span<const int32_t> mlp_mult2;      // [1]
    std::span<const int32_t> mlp_bias2;      // [1]
};

// Public mirror of codec.cpp's anonymous-namespace EntropyMeta
// (section 9.12); codec.cpp converts. Field meanings/defaults
// match the core struct exactly.
struct Mode3EntropyMeta {
    int stream = 0;
    int stream_bits = 16; // Pre-wasted-bits stream width.
    int wasted = 0;
    int decorr = 0;
    int depth = 0; // Segment-tree depth (decoder recursion).
    int pred_kind = 0;
    int order = 0;
    bool nlms = false;
    int nlms_order = 0;
    bool stage2 = false;
    bool signsign = false;
};

// Public mirror of the cross-residual input: frame-length
// zigzag values + known mask, indexed by sample within the
// frame (section 9.12). Reads are bounds-checked by the hook;
// indices outside the spans are unknown. z/known sizes must
// match when cross_enabled is true.
struct Mode3CrossResiduals {
    std::span<const uint64_t> z;
    std::span<const char> known;
};

// Observer invoked per coded bit in submode 0 encode only, by
// value, between range-coding the bit and the model update
// (section 9.12). Observation-only: it cannot mutate
// probability state, coded bits, or admission. A non-null
// observer in submode 1 throws. Exceptions propagate.
using Mode3BitObserver = std::function<void(uint16_t p_bundle, int bit)>;

namespace detail {

inline void mode3_view_fail(const char* what) {
    throw std::runtime_error(std::string("mode3 tables view: ") + what);
}

template <typename T>
void mode3_check_span(std::span<const T> s, size_t expect,
                      const char* name) {
    if (s.size() != expect) mode3_view_fail(name);
}

inline void mode3_check_warm(std::span<const uint16_t> s,
                             const char* name) {
    // Section 9.12: warm p1 in [1, 32767], no downstream clamp.
    for (uint16_t v : s)
        if (v < 1 || v > 32767) mode3_view_fail(name);
}

inline void mode3_check_cs(std::span<const uint16_t> s,
                           const char* name) {
    // Section 9.12: cs_*_q1 in [0, 1024] (ctor computes 1024-q1).
    for (uint16_t v : s)
        if (v > 1024) mode3_view_fail(name);
}

} // namespace detail

// Validates identity/shape/submode/ranges before any coding or
// input opening (sections 9.11, 9.12, 9.16). Throws
// std::runtime_error on any mismatch; no fallback, no silent
// substitution. feat-delta step is int8 by type; iw/mult/bias
// are int32 unbounded (clamped downstream).
inline void validate_mode3_tables_view(const Mode3TablesView& view,
                                       int submode) {
    using detail::mode3_check_cs;
    using detail::mode3_check_span;
    using detail::mode3_check_warm;
    using detail::mode3_view_fail;
    if (submode != 0 && submode != 1) mode3_view_fail("submode");
    if (view.hidden != 48) mode3_view_fail("hidden");
    if (view.feature_count != 64 && view.feature_count != 65)
        mode3_view_fail("feature_count");
    if (view.identity.size() != 64) mode3_view_fail("identity");
    for (char c : view.identity) {
        const bool ok = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
        if (!ok) mode3_view_fail("identity");
    }
    mode3_check_span(view.warm_ctx, 24 * 8, "warm_ctx");
    mode3_check_span(view.warm_isse, 24 * 16 * 8, "warm_isse");
    mode3_check_span(view.warm_cross7, 24 * 65, "warm_cross7");
    mode3_check_span(view.cs_ctx_q1, 24 * 8, "cs_ctx_q1");
    mode3_check_span(view.cs_ctx2_q1, 24 * 8, "cs_ctx2_q1");
    mode3_check_span(view.iw0, 512, "iw0");
    mode3_check_span(view.iw1, 512, "iw1");
    mode3_check_span(view.feat_delta_step, 2 * 32 * 24 * 2 * 9,
                     "feat_delta_step");
    mode3_check_warm(view.warm_ctx, "warm_ctx range");
    mode3_check_warm(view.warm_isse, "warm_isse range");
    mode3_check_warm(view.warm_cross7, "warm_cross7 range");
    mode3_check_cs(view.cs_ctx_q1, "cs_ctx_q1 range");
    mode3_check_cs(view.cs_ctx2_q1, "cs_ctx2_q1 range");
    if (view.kind == Mode3TablesKind::kShipped) {
        if (view.feature_count != 64) mode3_view_fail("shipped features");
        mode3_check_span(view.mlp_w0, 48 * 64, "mlp_w0");
        mode3_check_span(view.mlp_mult0, 48, "mlp_mult0");
        mode3_check_span(view.mlp_bias0, 48, "mlp_bias0");
        mode3_check_span(view.mlp_w1, 48 * 48, "mlp_w1");
        mode3_check_span(view.mlp_mult1, 48, "mlp_mult1");
        mode3_check_span(view.mlp_bias1, 48, "mlp_bias1");
        mode3_check_span(view.mlp_w2, 48, "mlp_w2");
        mode3_check_span(view.mlp_mult2, 1, "mlp_mult2");
        mode3_check_span(view.mlp_bias2, 1, "mlp_bias2");
    } else {
        // Candidate is bundle-only; submode 1 refused (9.10).
        if (submode == 1) mode3_view_fail("candidate submode 1");
        if (!view.mlp_w0.empty() || !view.mlp_mult0.empty() ||
            !view.mlp_bias0.empty() || !view.mlp_w1.empty() ||
            !view.mlp_mult1.empty() || !view.mlp_bias1.empty() ||
            !view.mlp_w2.empty() || !view.mlp_mult2.empty() ||
            !view.mlp_bias2.empty())
            mode3_view_fail("candidate mlp spans");
    }
}

// Shipped view: adapter over the shipped globals, values
// unchanged (section 9.10). Identity transcribed from the
// mode3_tables.hpp blob-SHA comment and cross-checked against
// it at authoring (wave 37, section 9.12); mismatch would have
// aborted authoring, not silently chosen either value.
inline Mode3TablesView shipped_mode3_tables_view() {
    Mode3TablesView v;
    v.kind = Mode3TablesKind::kShipped;
    v.identity =
        "a405af7a9aade36fdf2f1dc49abe0cb3f586c2c04c9250dfb69997382857b9c0";
    v.feature_count = 64;
    v.hidden = 48;
    v.warm_ctx = {detail::kMode3WarmCtx[0], 24 * 8};
    v.warm_isse = {detail::kMode3WarmIsse[0][0], 24 * 16 * 8};
    v.warm_cross7 = {detail::kMode3WarmCross7[0], 24 * 65};
    v.cs_ctx_q1 = {detail::kMode3CsCtxQ1[0], 24 * 8};
    v.cs_ctx2_q1 = {detail::kMode3CsCtx2Q1[0], 24 * 8};
    v.iw0 = detail::kMode3Iw0;
    v.iw1 = detail::kMode3Iw1;
    v.feat_delta_step = {detail::kMode3FeatDeltaStep[0][0][0][0],
                         2 * 32 * 24 * 2 * 9};
    v.mlp_w0 = {detail::kMode3MlpW0[0], 48 * 64};
    v.mlp_mult0 = detail::kMode3MlpMult0;
    v.mlp_bias0 = detail::kMode3MlpBias0;
    v.mlp_w1 = {detail::kMode3MlpW1[0], 48 * 48};
    v.mlp_mult1 = detail::kMode3MlpMult1;
    v.mlp_bias1 = detail::kMode3MlpBias1;
    v.mlp_w2 = detail::kMode3MlpW2;
    v.mlp_mult2 = detail::kMode3MlpMult2;
    v.mlp_bias2 = detail::kMode3MlpBias2;
    return v;
}

// Exactly one candidate TU is linked into I6: the I5-generated
// TU (gitignored ai449/) or tools/ai449_candidate_stub.cpp
// (section 9.12). Declared here so I6 needs no local extern.
namespace ai449_candidate {
extern const Mode3TablesView kMode3TablesView;
} // namespace ai449_candidate

// R7 hook (implementation in core/src/codec.cpp, class L).
// Returns per-leaf exact payload bits excluding the 27/28-bit
// header charge, i.e. range-coder finish bytes * 8 (9.11,
// 9.16). Validates the view first (validate_mode3_tables_view).
// Throws std::runtime_error on: empty leaf, max_plane > 62,
// residual INT64_MIN (rejected before max_plane computation),
// non-null observer in submode 1, cross span size mismatch
// when cross_enabled. cross_enabled is explicit and distinct
// from known-mask presence (9.12); when false the cross spans
// and offset are ignored. Single-threaded per leaf.
int64_t mode3_hook_payload_bits(const Mode3TablesView& view, int submode,
                                std::span<const int64_t> residuals,
                                bool cross_enabled,
                                Mode3CrossResiduals cross,
                                size_t cross_offset,
                                const Mode3EntropyMeta& meta,
                                const Mode3BitObserver& observer);

} // namespace flitzsound
