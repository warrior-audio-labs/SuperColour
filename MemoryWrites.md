# Memory Writes - Supercolour

Persistent project memory. Update at every milestone.

## 2026-12-12 - Design session (owner co-design, questions one at a time)

- New Warrior module **Supercolour** (provisional name, slug
  `SuperColour`): conceptual clone of the Acid Rain Technology
  **Ripsaw** hardware supersaw (researched from the manufacturer's
  product page + manual: 4 voices × 7 waves, Spread detune table
  from classic 90s supersaw, Shape saw→square morph, Shift per-wave
  hard sync ×28, stereo spread outs with soft clipping + voice-count
  compensation, encoder root pitch + fine tune, ±5V CVs, pitch clamp
  C0–C7). Original DSP implementation planned (harmonic-additive
  waves with morph weights); no Acid Rain code/tables/branding copied.
- Documentation at build standard in this folder:
  `Supercolour_Design_Spec.md`, `Supercolour_Implementation_Plan.md`,
  `Supercolour_Acceptance_Checklist.md`, `AGENTS.md`.
- Key owner decisions:
  - Full feature scope (no stripped core).
  - Voices cable-detected like hardware (nothing patched → Voice 1
    drones at root); **single Poly Pitch/Gate cable in v1 too** with
    routing modes **Distribute + Broadcast** (menu), mono jacks
    override per voice. Master V/Oct (additive) + Master Gate (OR)
    retained polyphonically.
  - Root Pitch snapped knob speaking note names (default C2) +
    Fine Tune cents knob (replaces encoder/screen).
  - Shift = hard-sync slave offset 0…+24 semitones snapped.
  - Shape: morph knob **always live**, plus **two-position Flick
    switch (Saw/Square) reversing morph sweep direction**, plus a
    **separate Shape Lock switch in v1** freezing morph incl. CV
    (owner corrections over an earlier 3-position lock interpretation).
  - Outputs: stereo pair only, always-both n/a; single patched
    output carries mono sum L+R/2.
  - No per-voice outs. CVs: Shape/Spread/Shift only (±5 V scaled).
  - Six factory presets: Init, Supersaw Classic, Hollow Square,
    Sync Screech, Sub Bass, Wide Chord.
  - Panel: compact full panel, no focused editor; audit safeguards
    explicit (creation=panel order, scripted bounds/overlap checks,
    SVG from final coords, dead-control scan).
- NOT built yet. Next: build on owner go-ahead per plan phases 0–6.
- BUILD COMPLETE 2026-12-13 (owner go-ahead): single-file src/Supercolour.cpp per spec/plan. Harmonic-additive waves (Chebyshev recurrence, Nyquist-capped harmonics, morph-weighted saw/square), per-wave hard-sync slaves at 2^(shift/12) resetting on master wrap, own nonlinear spread detune curves (max 160c at spread 1), soft-clip + 1/sqrt(activeWaves) compensation, cable-detected voices (nothing patched -> voice 1 at root C2), single Poly Pitch/Gate in with Distribute/Broadcast routing + mono jack override, Master V/Oct+Gate, Root Pitch note-name knob + Fine cents, Shape Flick 2-pos reversing morph direction (knob always live) + separate Shape Lock switch freezing morph incl CV captured on lock edge, Shape/Spread/Shift CVs (+-5V scaled), stereo pair outs with mono-sum when only one side patched. Panel 420x380 SVG from coords, audit script clean (no dups/OOB in textual coords). 6 factory presets. Compiles clean. Packaged plain-named SuperColour-mac-arm64.vcvplugin to test builds/Supercolour, clean-installed HASH-OK. RESTART RACK. Owner ear tests pending per acceptance checklist (spread curve/sync tuning is the main by-ear item vs hardware references).
- Installed plugin.dylib SHA-256 a3c3d4588d0726f1c2942488145a898a1c3a35eab1562c05e5726a401e64a779 (hash-verified dist==installed).
