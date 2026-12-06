# PETROLEUM FIELD SIMULATOR — PSP Homebrew starter

This is the first native PSP Homebrew source project for PPSSPP, based on the uploaded
10-page lecture "Drilling Fluid Volume and Capacities".

## Current prototype features
- Native PSP program structure (PSPSDK Makefile and `EBOOT.PBP` target).
- A simple 3D drilling-rig / well cutaway scene rendered with PSP GU.
- Navigation between four learning stations:
  1. Drilling rig and well cross-section
  2. Internal and annular capacities
  3. Pump strokes and circulation time
  4. Barite and mud-volume increase
- On-device text guide with lecture formulas and values.

## Controls
- D-pad: move/adjust the camera
- CROSS: next station
- CIRCLE: previous station
- START: open/close lecture guide
- SELECT: return to first station

## Build requirement
This source must be compiled with the **PSPSDK** toolchain. A normal Android or desktop
C compiler cannot produce a PSP executable. After installing/configuring PSPSDK:

```sh
export PSPDEV=/path/to/pspdev
export PSPSDK=$PSPDEV/psp/sdk
export PATH=$PATH:$PSPDEV/bin
make
```

The build should produce `EBOOT.PBP`. Copy the output into a folder such as
`PSP/GAME/PETROFIELD/EBOOT.PBP` on a PSP memory stick, or point PPSSPP at that folder.

## Important status
This is source code, not a compiled or tested EBOOT.PBP. The current 3D scene is a
starter visualization, not a photorealistic open world. It is intentionally a small
foundation to expand into detailed models, interactive equipment, complete calculations,
and the remaining lecture content.

## Source-derived lecture facts included
- Internal pipe capacity: `d² / 1029.4` bbl/ft.
- Annular capacity: `(OD² - ID²) / 1029.4` bbl/ft.
- Pump strokes = volume / pump output per stroke.
- Time = strokes / SPM.
- Lecture pump output example: 0.1017 bbl/stroke at 97% volumetric efficiency.
- Lecture barite chart example: 224 actual 100-lb sacks per 100 bbl; 2,016 sacks for 900 bbl.
- Lecture volume increase example: 22.5 bbl per 100 bbl, or 202.5 bbl for 900 bbl.
