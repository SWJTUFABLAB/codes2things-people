# From Code to Physical Things — Coursework & Practice Log

This repository records my learning and hands-on work in the **From Code to Physical Things** course, from Git, 3D printing, soldering and embedded development to a midterm maker project.

## Midterm Maker Project: Cyber Fish Tank

![Cyber Fish Tank in the making: assembling the glass cube and the OLED display module](images/cyber-fish-tank.jpg)

**In one sentence:** An ESP32 controls an OLED that displays virtual fish, and a transparent glass cube is placed on the screen so that the flat digital image looks like a tiny three-dimensional aquarium.

| Item | Details |
| --- | --- |
| Project | Cyber Fish Tank |
| Course / stage | From Code to Physical Things · Midterm maker project |
| Controller | ESP32 |
| Display | OLED screen showing virtual fish |
| Physical element | A glass cube over the OLED surface creates the “fish tank” look |

### Concept

A fish tank does not have to contain real fish. The idea is to build a small digital aquarium for a desktop: code turns pixels into fish, while a glass cube becomes the “water” and the outer shell. The project brings together **images in a program**, **light from an electronic display**, and **glass in the physical world**.

### How it works

- **ESP32 — the control core:** runs the program and drives the OLED display.
- **OLED — the display window:** shows virtual fish as the visual focus instead of real fish.
- **Glass cube — the physical tank:** sits on the OLED surface. Light from the screen passes through the glass; refraction, reflection and perspective add depth to the flat picture.

### Making and midterm notes

The midterm work focused on bringing the digital fish and the physical tank together: the transparent cube is positioned above the OLED display area, making the screen the bottom of the tank. The project combines the ESP32 control program, the OLED display and the placement of the glass cube. The next step is to refine the on-screen result and the physical presentation, and to add demonstration material from the working exhibit.

### Repository guide

- [html/index.html](html/index.html) — personal course log, including the midterm project section.
- [html/cyber-fish-tank.html](html/cyber-fish-tank.html) — dedicated project page for Cyber Fish Tank.
- [images/cyber-fish-tank.jpg](images/cyber-fish-tank.jpg) — midterm making photo (1706 × 1280).
- [images/paint1.jpg](images/paint1.jpg) — soldering practice photo.

Both HTML pages are self-contained static files. Download or clone the repository and open them in a browser to view the full pages.
