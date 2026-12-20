# From Code to Physical Things — Coursework & Practice Log

This repository records my learning and hands-on work in the **From Code to Physical Things** course, from Git, 3D printing, soldering and embedded development to a midterm maker project and a final innovation project.

## Final Innovation Project: Simulated Vertical Furnace for Silicon-Wafer Oxidation and Film Coating

![Final project lab scene: team members wiring modules, checking the power supply and testing temperature control](images/final-project-lab-testing.jpg)

**In one sentence:** This small device simulates a vertical furnace used for oxidation and film coating of silicon wafers. It explores how temperature can follow a set curve, with the goal of collecting data, building an AI-based simulation, and developing an algorithm for closed-loop control.

| Item | Details |
| --- | --- |
| Project | Simulated vertical furnace for silicon-wafer oxidation and film coating |
| Course / stage | From Code to Physical Things · Final innovation project |
| My role | Project planning, overall system design, and power supply for each module |
| Current focus | Temperature regulation and testing; improving temperature-data collection |
| Key modules | 12 V-to-5 V auxiliary power supply, switching power supply module, thermistor, 5 V fan, Wi-Fi module, OLED |
| Status | Temperature regulation and testing are in progress; AI modelling, the control algorithm and closed-loop operation are the next stage |

### Goal

Oxidation and film coating in a vertical furnace depend on a carefully controlled temperature profile. The temperature must not only reach a target; it must also evolve over time in the desired way. Our small simulator focuses on this core problem of **closed-loop temperature-curve control**. We measure temperature, drive the actuator modules, observe how the temperature responds, and plan to use the collected data to guide the controller.

The project is currently at the temperature regulation and testing stage. The next stage is to use collected data for AI modelling and scenario fitting, develop a control algorithm, and run it in a closed loop so that the device can follow a set temperature curve.

### My responsibilities

- **Project planning:** helping define the problem the simulator should model, the goals and the route forward.
- **Overall design:** coordinating power, temperature sensing, fan airflow, power/duty-cycle regulation, display and data collection at the system level.
- **Module power supplies:** designing and connecting the power supply for each module, including the 12 V output from the mains plug that feeds the 12 V-to-5 V auxiliary supply, and paying attention to the 12 V input requirement of the switching power supply module.

### System and key modules

- **Power input — mains to 12 V:** a plug connects to the mains and outputs 12 V to power the 12 V-to-5 V auxiliary supply.
- **Auxiliary supply — 12 V to 5 V:** converts 12 V to 5 V for the 5 V modules. Powering each module is one of my main responsibilities.
- **Duty-cycle regulation — PWM and switching power module:** the switching power module requires a 12 V input, and PWM adjusts its duty cycle as part of the power-control chain for temperature regulation.
- **Temperature sensing — thermistor:** a thermistor measures temperature, providing the basis for judging the current thermal state and for the planned closed-loop control.
- **Airflow actuator — 5 V fan with a series resistor:** the fan is powered at 5 V. During testing the airflow was too strong, so we added a resistor in series to reduce it.
- **Data collection — from manual sampling to Wi-Fi:** temperature was initially sampled manually; later we chose a Wi-Fi module for collecting and transmitting temperature data.
- **Temperature display — OLED:** the temperature data will ultimately be shown on an OLED screen. The plan is to change the display to a control curve later.

### Progress in this round: temperature regulation and testing

Today we mainly carried out **temperature regulation and testing**, working on the power supply, wiring, temperature sensing, fan airflow and duty-cycle adjustment at the lab bench. We also revised the data-collection and display plan: temperature collection moved from manual sampling toward a Wi-Fi module, and the temperature data will eventually appear on the OLED. Later, the display will change to the control curve.

![Close-up of the thermal-control wiring: a blue circuit module connected by screw terminals, with a black cylindrical component nearby](images/final-project-thermal-wiring.jpg)

> **Wiring detail:** cables are connected to the blue circuit module through screw terminals, with the black cylindrical assembly beside it.

![Temperature-control circuit test setup: breadboard, OLED display, small blue fan, circuit board on the right, and coloured jumper wires](images/final-project-control-setup.jpg)

> **Circuit testing:** the OLED module on the breadboard, the small blue fan, jumper wires and the circuit board on the right show the electronic setup being connected and tested.

### Next steps

1. **Collect data** from the temperature regulation and testing process to provide a factual basis for modelling.
2. **Build an AI model and fit the scenario**, using the collected data to approximate the device's response and its thermal-control operating scenario.
3. **Develop the control algorithm** from the model and scenario fitting, turning data into a strategy for regulating temperature.
4. **Run the closed loop**, applying the algorithm so that temperature can follow a set curve, and gradually change the OLED display to the control curve.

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

### Team photo

![Team photo for the Cyber Fish Tank midterm project: team members together in the laboratory](images/cyber-fish-tank-team.jpg)

> **Team photo:** team members together in the laboratory, remembering the time spent working on the midterm maker project.

### Concept

A fish tank does not have to contain real fish. The idea is to build a small digital aquarium for a desktop: code turns pixels into fish, while a glass cube becomes the “water” and the outer shell. The project brings together **images in a program**, **light from an electronic display**, and **glass in the physical world**.

### How it works

- **ESP32 — the control core:** runs the program and drives the OLED display.
- **OLED — the display window:** shows virtual fish as the visual focus instead of real fish.
- **Glass cube — the physical tank:** sits on the OLED surface. Light from the screen passes through the glass; refraction, reflection and perspective add depth to the flat picture.

### Making and midterm notes

The midterm work focused on bringing the digital fish and the physical tank together: the transparent cube is positioned above the OLED display area, making the screen the bottom of the tank. The project combines the ESP32 control program, the OLED display and the placement of the glass cube. The next step is to refine the on-screen result and the physical presentation, and to add demonstration material from the working exhibit.

## Repository guide

- [html/index.html](html/index.html) — personal course log, including the midterm and final project sections.
- [html/final-project.html](html/final-project.html) — dedicated project page for the vertical-furnace simulator.
- [html/cyber-fish-tank.html](html/cyber-fish-tank.html) — dedicated project page for Cyber Fish Tank.
- [images/final-project-lab-testing.jpg](images/final-project-lab-testing.jpg) — final-project lab photo (1440 × 1080).
- [images/final-project-thermal-wiring.jpg](images/final-project-thermal-wiring.jpg) — final-project thermal wiring close-up (1440 × 1080).
- [images/final-project-control-setup.jpg](images/final-project-control-setup.jpg) — final-project circuit test setup (1440 × 1080).
- [images/cyber-fish-tank-team.jpg](images/cyber-fish-tank-team.jpg) — midterm team photo (2364 × 1773).
- [images/cyber-fish-tank.jpg](images/cyber-fish-tank.jpg) — midterm making photo (1706 × 1280).
- [images/paint1.jpg](images/paint1.jpg) — soldering practice photo.

All HTML pages are self-contained static files. Download or clone the repository and open them in a browser to view the full pages.
