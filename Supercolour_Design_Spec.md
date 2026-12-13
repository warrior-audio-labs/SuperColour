# Supercolour — Design Spec

Version 1 design, co-designed with the owner on 2026-12-12 (questions
one at a time). Conceptual clone of the Acid Rain Technology Ripsaw
hardware supersaw oscillator (researched from the manufacturer's
published product page and manual), re-implemented originally for
VCV Rack + RackAccess. Owner decisions marked; builder details
marked and ear-tunable.

## Identity

- Module name (spoken): **Supercolour** (provisional — may change
  before first packaging)
- Plugin slug: `SuperColour` (no spaces)
- Brand: **Warrior Audio Labs**
- Basis: Acid Rain Technology **Ripsaw** (4 voices × 7 morphing
  saw-to-square waves, spread detune, per-wave hard sync Shift,
  stereo spread). Original implementation throughout: no Acid Rain
  code, firmware, detune tables, text or artwork are copied; the
  name is our own, not the product name. Detune curves are derived
  by the builder to approximate classic supersaw spacing behaviour
  and tuned by ear. (General information only, not legal advice.)

## Purpose in one paragraph

Supercolour is a supersaw machine: 28 detuned oscillators (4 voices
of 7 waves) morphing from sawtooth to square, each with its own
hard-sync shadow oscillator under the Shift control, spread across
a stereo output with soft clipping and automatic voice-count level
compensation. Voices are played by individual mono pitch inputs or
one polyphonic pitch cable with routing modes, transposed globally
by Master V/Oct and triggered together by Master Gate. Few controls,
all live on one compact panel.

## Voices, waves and detune (owner decisions)

- **4 voices × 7 waves.** Each voice is one pitch; its 7 waves are
  detuned apart by the **Spread** knob (0–100%) using builder-derived
  nonlinear spacing curves in the classic 1990s supersaw manner
  (centre wave on pitch, outer waves progressively wider; exact
  cents table is a builder detail tuned by ear against reference
  behaviour, not copied data).
- **Waveform morph (Shape knob):** every wave morphs saw→square.
  Implementation (builder detail): harmonic-additive waves with
  morph-interpolated harmonic weights (saw 1/h all harmonics;
  square 1/h odd harmonics only), harmonic count capped by the
  Nyquist limit for the current pitch, loudness-normalised across
  the morph.
- **Shape Flick switch (two positions, Saw / Square):** reverses
  morph direction — the Shape knob always remains live and sweeps
  the full saw↔square range from whichever end the flick selects
  (owner correction 2026-12-12).
- **Shape Lock switch (separate, in v1 — owner decision):** when
  On, the morph position is frozen; Shape knob and Shape CV have
  no effect until unlocked.
- **Shift knob (0 to +24 semitones, snapped):** each heard wave has
  a hard-sync slave at master pitch × 2^(shift/12), phase-reset
  every master cycle. Shift 0 = slave at unison (no added colour).
  28 sync pairs total.

## Pitch inputs and routing (owner decisions)

- **Four mono V/Oct inputs** (one per voice) **plus one Poly Pitch
  Input** cable pair: Poly Pitch In and Poly Gate In... (hardware
  has no gate inputs; in Rack the poly gate, when patched, ORs as a
  voice-activity gate per channel following Master Gate semantics —
  builder detail finalised in the implementation plan).
- **Voice activation is cable-detected**, as on the hardware: a
  voice sounds only when fed (mono jack patched, or its poly
  channel present). With nothing patched, **Voice 1 sounds at the
  root pitch** so the module sings on creation.
- **Routing modes** (context menu): **Distribute** (poly ch1–4 →
  voices 1–4) and **Broadcast** (every voice plays every channel,
  pitch-stacked). A patched mono jack **overrides** poly routing
  for that voice.
- **Master V/Oct In** (polyphonic) adds to every voice pitch;
  **Master Gate In** (polyphonic) ORs into every voice gate —
  retained from the hardware design.
- **Root Pitch knob** (snapped semitones, spoken note name, e.g.
  “C2”; default C2 as the hardware long-press reset) and **Fine
  Tune knob** (cents offset, spoken in cents). Pitch range clipped
  to the hardware’s C0–C7 span (builder detail on exact clamp).

## Outputs and level management (owner decisions)

- **Out L / Out R stereo pair only.** Each voice’s 7 waves are
  panned evenly across the stereo field (builder pan law from the
  hardware description); Broadcast voices sum per voice before panning.
- **Mono-alone rule:** if only one output jack is patched, that
  jack carries the mono sum (L+R)/2 of the full mix.
- **Soft clipping** on the stereo sum plus **voice-count level
  compensation** (gain scales with active wave count, builder law),
  so adding voices grows width, not loudness explosions.
- No per-voice outputs, no mono mix jack (owner decision).

## CV inputs (owner decisions)

- **Shape CV**, **Spread CV**, **Shift CV** — hardware expects
  ±5 V; Rack implementation scales −5…+5 V across the control
  range added to the knob, clamped (builder detail: ±10 V inputs
  clamp at the ±5-equivalent ends).
- Shape CV is defeated while Shape Lock is on.
- No other CV inputs in v1.

## Controls summary

Shape (morph knob), Shape Flick (Saw/Square), Shape Lock,
Spread, Shift, Root Pitch, Fine Tune, plus routing-mode and
factory-reset entries in the context menu. No focused editor —
the control count is small and every control is live on the panel.

## Panel and RackAccess requirements (non-negotiable)

- Standard Rack widgets/ports only; specific spoken names for every
  knob, switch, menu item and jack.
- Compact full panel (few controls): proposed bands — (1) Root
  Pitch + Fine Tune; (2) Shape cluster (Shape knob, Flick, Lock);
  (3) Spread + Shift; (4) jack rows (poly pair, master V/Oct/Gate,
  mono voice pitches, Shape/Spread/Shift CVs, Out L/R).
  Final layout at build; standard height, width fitted to labels.
- Audit safeguards (owner reminder from the panel-audit incidents):
  creation order equals panel order band by band; scripted
  bounds/duplicate/overlap check before packaging; SVG generated
  from final coordinates and verified label-by-label; no stale
  shifted rows; no hidden widgets; every configured control
  verified functional (no dead switches).
- VoiceOver values in real units: note names for Root Pitch,
  semitones for Shift, % for Shape/Spread, cents for Fine.

## Presets (owner decisions)

Six factory presets (Rack preset JSONs): **Init** (voice 1 only,
saw, modest spread), **Supersaw Classic** (4 voices Distribute,
wide spread, saw-leaning), **Hollow Square** (morph to square,
moderate spread), **Sync Screech** (Shift raised over supersaw),
**Sub Bass** (voice 1, narrow spread, square-leaning), **Wide
Chord** (Broadcast, wide spread).

## Persistence

All state is Rack parameters plus the routing mode in module JSON
(additive, clamped on load). Enums frozen at scaffold in creation
order; appends only thereafter.

## Acceptance (by ear, RackAccess)

1. Fresh module sings: voice 1 at C2, saw, spread mid — 7-wave swarm.
2. Shape knob sweeps saw→square smoothly; Flick reverses direction
   endpoints with knob still live; Lock freezes under knob+CV moves.
3. Spread 0% = single tight wave per voice; 100% = wide chorus swarm.
4. Shift raises sync harmonics audibly (metallic edge), 0 = clean.
5. Distribute: 4-note chord gives one pitch per voice; Broadcast:
   full chord in every voice. Mono jack overrides its voice.
6. Master V/Oct transposes all voices; Master Gate plays silent voices.
7. One output cable only (left) carries the full mono sum.
8. All six presets load and sound as named; full tab walk in band
   order with specific names and no dead controls.
