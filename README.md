# Supercolour

This is super colour. A module for VCV Rack. Which gives you the stacked and detuned  supersaw/supersquare sound. You may be familiar with this sound in terms of supersaws from genres like 90s Trance and in terms of supersquares from genres like UK Grime. I wanted to be able to experiment with these sounds in the context of VCV Rack, so I made this plugin. It is completely compatible with rack access and should be able to be used by blind users using screen readers. It was vibe coded with AI, open code specifically. I am not a software developer and I do not claim to be. If you are a user, feel free to enjoy this plugin and let me know and report any bugs or any errors you find. If you are a developer and feel that you can make meaningful contributions to this plugin, then please feel free to submit your contributions for review.

An accessible four-voice supersaw oscillator for VCV Rack, designed for
RackAccess: four voices of seven morphing saw-to-square waves with spread
detune, per-wave hard sync, stereo output, and cable-detected voice routing —
the accessible equivalent of a hardware supersaw module, with every control a
standard Rack widget speaking real-world values.

## Using Supercolour with VoiceOver and RackAccess

Tab order follows the panel, top to bottom:

**Sound shaping:**

- **Root Pitch** — snapped knob speaking note names (default C2), range
  C0–C6.
- **Fine Tune** — ±50 cents, spoken in cents.
- **Shape Morph** — morphs every wave continuously from sawtooth to square,
  spoken as percent. The knob is always live, including while Shape CV is
  patched.
- **Shape Flick** — two-position switch (Saw / Square) that reverses the morph
  direction: in Square, the Shape knob sweeps from square back to saw instead.
- **Shape Lock** — freezes the current morph position (including CV) until
  switched off, so you can lock a shape and then move Shape freely.
- **Spread** — detune spread across the seven waves, spoken as percent, with a
  nonlinear curve (gentle at low values, wide chorus at high).
- **Shift Sync** — per-wave hard sync offset, snapped semitones 0 to +24
  (spoken as effective semitones including Shift CV). At 0 the slaves track
  their masters exactly, giving the clean supersaw; higher settings add the
  metallic sync harmonics.

**Playing it:** with nothing patched into the pitch inputs, Voice 1 sounds at
the root pitch. Patching any jack activates that path, hardware-style:

- **Voice 1–4 Pitch Inputs** (mono) — each patched jack plays that voice
  (patched mono jacks override the poly input for their voice).
- **Poly Pitch Input / Poly Gate Input** — one polyphonic cable in. Routing is
  chosen in the module’s context menu: **Poly routing mode → Distribute**
  (channels 1–4 to Voices 1–4) or **Broadcast** (every channel to every
  voice). When a poly gate is patched, it gates each channel.
- **Master V/Oct Input** — global transpose added to every voice.
- **Master Gate Input** — plays voices that would otherwise be silent.
- **Shape CV / Spread CV / Shift CV Inputs** — ±5 V modulation added to the
  knobs (Shape and Spread at ±50% of range, Shift at 2.4 semitones per volt,
  all clamped); spoken values are the effective combined values while CV moves.

**Outputs:** **Output Left** and **Output Right** (stereo pair, panned by
wave position with soft clipping and voice-count compensation). Patch only one
side and that output carries the mono sum of both channels.

Six factory presets are included: Init, Supersaw Classic, Hollow Square, Sync
Screech, Sub Bass, and Wide Chord (Broadcast routing).

## Controls reference

| Control | Range | Default | Spoken value |
|---|---|---|---|
| Root Pitch | C0–C6 (72 semitones) | C2 | note name |
| Fine Tune | −50 to +50 cents | 0 cents | cents |
| Shape Morph | 0–100% | 0% (saw, or square with Flick) | percent, effective with CV/Flick |
| Shape Flick | Saw / Square | Saw | label |
| Shape Lock | Off / On | Off | On/Off |
| Spread | 0–100% | 50% | percent, effective with CV |
| Shift Sync | 0 to +24 semitones | 0 | semitones, effective with CV |

## Ports

| Port | Type | Notes |
|---|---|---|
| Poly Pitch Input | CV in (poly) | routed per Poly routing mode |
| Poly Gate Input | CV in (poly) | per-channel gate when patched |
| Master V/Oct Input | CV in | global transpose |
| Master Gate Input | CV in | plays silent voices |
| Shape CV Input | CV in | morph modulation (±5 V = ±50%) |
| Voice 1–4 Pitch Input | CV in (mono) | per-voice pitch; overrides poly for that voice |
| Spread CV Input | CV in | spread modulation (±5 V = ±50%) |
| Shift CV Input | CV in | sync modulation (2.4 st/V, clamped) |
| Output Left / Output Right | audio out | stereo pair; mono-sum when only one side patched |

## Building from source

Requirements: [VCV Rack](https://vcvrack.com/) 2.x and the
[Rack SDK](https://vcvrack.com/downloads/) for your platform, plus GNU Make and a
C++11 compiler. This plugin has no extra dependencies.

```
export RACK_DIR=/path/to/Rack-SDK
make            # build plugin.dylib / plugin.dll / plugin.so
make dist       # create dist/SuperColour-<version>-<os>-<cpu>.vcvplugin
make install    # build and install into your Rack user plugins folder
```

On Windows, build inside MSYS2 (mingw64 shell) with the Windows Rack SDK.
GitHub Actions builds all four packages (macOS x64 and ARM64, Windows x64,
Linux x64) on every push; pushing a tag such as `v2.0.0` publishes them as a
GitHub Release (the tag must match the version in `plugin.json`).

Design notes live in `Supercolour_Design_Spec.md` and the companion plan and
acceptance checklist in this folder.

## Installation

Manual install: unzip the `.vcvplugin` package into Rack’s user plugins folder
(`Documents/Rack2/plugins-mac-arm64/` on macOS ARM64, `plugins-win-x64/` on
Windows, `plugins-lin-x64/` on Linux), then restart Rack. Or use `make install`
when building from source.

## Licence and origins

Supercolour is free software under the **GNU General Public License v3.0 or
later** (see the `LICENSE` file). It is an original implementation of the
conceptual supersaw architecture (four voices × seven morphing waves) from
published specifications; no third-party code, tables, or branding is used.
