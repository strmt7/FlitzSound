// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Checked-in candidate stub (docs/AI_CORPUS449_FREEZE.md
// section 9.12): kind=candidate, empty spans, empty identity.
// I6 always links exactly one candidate TU -- this stub or
// the I5-generated TU under gitignored ai449/. With the stub,
// --tables candidate aborts on view validation before opening
// any input; shipped tables are never silently substituted.
// feature_count/hidden carry the intended candidate shape
// (65/48, section 9.16); validation still fails on the empty
// identity/spans. Class (A): inert/uncompiled in wave 37.
#include "flitzsound/mode3_hook.hpp"

namespace flitzsound::ai449_candidate {

const Mode3TablesView kMode3TablesView = [] {
    Mode3TablesView v;
    v.kind = Mode3TablesKind::kCandidate;
    v.identity = "";
    v.feature_count = 65;
    v.hidden = 48;
    return v;
}();

} // namespace flitzsound::ai449_candidate
