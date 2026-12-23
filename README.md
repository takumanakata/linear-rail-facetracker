# linear-rail-facetracker

**Sightline** — a browser controller for a 600 mm linear rail with a pan / tilt head.
Arduino Uno + CNC Shield V3 + GRBL, driven from Chrome or Edge over Web Serial. No install.

**Open the app: https://takumanakata.github.io/linear-rail-facetracker/**

- `index.html` — the app (single file). Pan / tilt jog, zeroing, limits, camera preview, face tracking, built-in simulator.
- `docs/DESIGN.md` — design notes (axes, zeroing, look-at motion, camera, stages). Japanese.
- `archive/rail600_controller_v0.html` — the earlier rail-only controller this grew from.

## Use

1. Open `index.html` in Chrome or Edge (or the GitHub Pages URL).
2. **Connect Arduino** (or **Simulate** to try it without hardware).
3. **Write to Arduino** once (press twice) to set steps/degree, speed and acceleration for the pan and tilt axes.
4. Jog with the arrows, then **Set zero** on each axis.
5. **Open camera**, pick the camera (an iPhone shows up on a Mac through Continuity Camera), **Start tracking**.

Space bar = stop.

## Status

- Tested against the built-in simulator only. Not yet verified on the real machine.
- Face detection loads MediaPipe from a CDN, so it needs an internet connection.
- Rail (X) control and look-at motion are next; see `docs/DESIGN.md`.
