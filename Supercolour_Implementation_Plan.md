# Supercolour — Implementation Plan

Build plan for `Supercolour_Design_Spec.md` (owner co-designed
2026-12-12), a conceptual clone of the Acid Rain Ripsaw supersaw
architecture from published specifications. Brand Warrior Audio
Labs, slug `SuperColour` (provisional name). Build only on owner
go-ahead; compile per phase; sweeps, packaging, hash-verified
install, and owner ear tests (spec Acceptance) at the end.

## Phase 0 — Scaffold and frozen enums

- Project folder `Supercolour/` with `src/`, `res/`,
  `presets/SuperColour/`, `plugin.json`
  (Warrior Audio Labs, "Supercolour", Oscillator/Utility),
  suite Makefile, `plugin.hpp/cpp`.
- **Enums frozen in panel creation order:**
  Params: ROOT_PITCH (snapped semitones, note-name quantity),
  FINE_TUNE (cents), SHAPE, SHAPE_FLICK (Saw/Square switch),
  SHAPE_LOCK (switch), SPREAD, SHIFT (0–24 st snapped);
  Inputs: POLY_PITCH_IN, POLY_GATE_IN, MASTER_VOCT_IN,
  MASTER_GATE_IN, VOICE1..4_VOCT, SHAPE_CV, SPREAD_CV, SHIFT_CV;
  Outputs: OUT_L, OUT_R. (Exact order finalised in the widget
  layout pass of Phase 5 and frozen there — creation order in
  code must match this list once written.)

## Phase 1 — Harmonic wave engine

- Per-wave oscillator: harmonic-additive synthesis with
  Nyquist-capped harmonic count for the current pitch.
  Morph weights: saw component 1/h for all harmonics;
  square component 1/h for odd harmonics, 0 for even;
  effective weight = saw*(1-m) + square*m with loudness
  normalisation (builder compensation curve, ear-tuned).
- Phase accumulation per wave (28 waves) + sync slave per wave
  (another 28 harmonic series at ratio 2^(shift/12), phase reset
  on master wrap). CPU guard: harmonic cap also bounded by a
  fixed maximum (builder detail, e.g. 64 harmonics) — 56 series
  worst case must stay comfortably real-time at 44.1/48 kHz.

## Phase 2 — Spread detune curves

- Own detune table: offsets for wave indices −3..+3 as a function
  of Spread (0–1), nonlinear (inner waves tighter), maximum offset
  in cents as a builder constant tuned by ear against reference
  supersaw behaviour (classic JP-8000-style spacing described in
  references, implemented from behaviour, not copied data).
- Voice-count compensation gain = 1/sqrt(activeWaves) starting
  law (builder detail), soft-clip tanh stage on the stereo sum
  pre-output scaling to Rack ±5 V-audio conventions.

## Phase 3 — Routing and voice activation

- Routing modes Distribute/Broadcast from the context menu
  (stored in JSON). Channels from the single poly pitch cable
  (≤16 ch read, voices use their mapped channels); mono jack
  patched overrides poly for that voice.
- Activation: voice sounds when fed by mono jack, by its routed
  poly channel(s), by Master Gate, or — with nothing patched
  anywhere — voice 1 at root pitch. (Builder rule table in code
  comments; poly gate used only as activity OR when patched,
  following Master Gate semantics.)
- Master V/Oct (per global channel, fallback ch0) added to all
  voice pitches; pitch clamped to the C0–C7 span.

## Phase 4 — Shape/Flick/Lock and CVs

- Effective morph m: base from Shape knob (0 saw … 1 square);
  Flick Saw/Square reverses sweep direction:
  `m = flick==Saw ? knobPos : 1-knobPos` (builder formula
  recorded in code; knob remains fully live in both positions).
- Shape Lock: when on, m is frozen at the value captured on the
  rising edge of Lock; knob and Shape CV ignored until unlocked.
- Shape/Spread/Shift CVs: ±5 V maps to full control range added
  to knob positions, clamped (Rack ±10 V inputs clamp).

## Phase 5 — Panel, artwork, audit

- Compact panel, bands per spec; SVG generated from final
  coordinates; scripted bounds/duplicate/overlap audit must pass
  (the DSQ/MSQ incident classes: order mismatch, overlaps,
  stale artwork, dead space, dead controls).
- Every configured control verified read in process().

## Phase 6 — Presets and verification

- Six factory presets (Init, Supersaw Classic, Hollow Square,
  Sync Screech, Sub Bass, Wide Chord) generated against frozen
  param IDs.
- Harness checks: saw endpoint harmonics ≈1/h, square endpoint
  odd-only, morph midpoint blend, spread offsets monotonic in
  Spread, sync ratio at Shift 0/7/12/24 st, mono-alone sum rule,
  voice-count compensation scaling.
- Completion sweeps per workspace AGENTS.md; panel audit green;
  package plain-named `SuperColour-mac-arm64.vcvplugin`,
  clean-install with SHA-256 verification; owner ear tests per
  spec Acceptance (compare against the hardware/reference demos
  by ear; tune spread curve and clip constants in a follow-up
  pass only on go-ahead).

## Risks

- Harmonic-additive CPU at low pitches with many harmonics:
  Nyquist + fixed caps (Phase 1) keep it bounded.
- Sync aliasing brightness at high pitches: harmonic cap by
  Nyquist applies to slaves too.
- Spread curve musicality is ear-tuned (Phase 2 constants are
  starting points, documented in code for iteration).
