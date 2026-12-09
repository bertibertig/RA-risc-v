# Optimisations

Every optimisation, explained for the presentation: what was slow, what was done, why it helps,
numbers before and after. Both frame rates are given: **simulated** (100 MHz model, SystemC time) and
**wall-clock** (what the VNC player sees). Every change must keep the frame hashes identical.

Method (from the earlier ports): profile first (region profiler) → software (compiler flags,
Zba/Zbb/Zbs, hot loops) → SystemC/TLM accelerators.

## Baseline

Not measured yet (host reference at M3, VP numbers from M6).

## Expected topics

- **Sprite ("shape") drawing** with shadows, team-colour remaps and fog — originally hand-written x86
  assembly, now C. Probably the biggest hotspot; candidate for a sprite blitter device in VP++.
- **Buffer-to-page copies** of the map view and sidebar.
- **LCW decompression** of shapes and map data.
- **Frame copy** — already handled by the palette blitter from day one.

## Log

| # | Optimisation | Sim FPS before → after | Wall FPS before → after | Commit |
|---|---|---|---|---|
