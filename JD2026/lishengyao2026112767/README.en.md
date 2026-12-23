# From Code to Physical Things — Coursework & Practice Log

This repository records my learning and hands-on work in the **From Code to Physical Things** course, from Git, 3D printing, soldering and embedded development to a midterm maker project and a final innovation project.

## Final Innovation Project: Simulated Vertical Furnace for Silicon-Wafer Oxidation and Film Coating

![Final-project team with the finished prototype: team members posing with the simulated apparatus in the laboratory](images/final-project-team.jpg)

**In one sentence:** This small device simulates a vertical furnace for oxidation and film coating of silicon wafers. Starting from power delivery, temperature sensing and power regulation, it now uses **a PI closed loop with model prediction** to deal with thermal inertia and bring temperature control to a real physical device.

> **Latest update — 2026-12-20: the PI closed loop ran successfully!** On the real apparatus we successfully ran PI closed-loop control, with **model prediction to reduce the effect of thermal inertia**. The device can also **adapt to the ambient temperature and autonomously adjust its simulation range**. The project has moved from basic debugging into closed-loop operation.

### Today's milestones

- **PI closed loop successfully operated.** Temperature sensing, power regulation, heating and airflow actuation, temperature feedback and the control algorithm are connected as a complete control loop on the physical device.
- **Model prediction reduces the effect of thermal inertia.** Heating has a delayed response and significant thermal inertia. Model prediction was introduced into the PI feedback loop to reduce the influence of that inertia and respond more promptly to temperature trends.
- **Ambient-temperature adaptation and autonomous simulation-range adjustment.** The device adapts to the ambient temperature and adjusts its simulation range by itself, changing the operating range for different ambient conditions.

| Item | Details |
| --- | --- |
| Project | Simulated vertical furnace for silicon-wafer oxidation and film coating |
| Team topic name | Silicon thermal oxidation (tube furnace) |
| Course / stage | From Code to Physical Things · Final innovation project |
| My role | Project planning, overall system design, and power supply for each module |
| Latest achievement | PI closed loop running; model prediction reduces thermal inertia; ambient-temperature adaptation and autonomous simulation-range adjustment |
| Key hardware | ESP32-S3 main controller, ESP32-S2 Mini auxiliary controllers, NTC thermistor, nichrome resistance wire and aluminium-tube furnace chamber, TB6612 ventilation driver, 5 V fan, 12 V-to-5 V auxiliary supply, switching power supply module, OLED, Wi-Fi module |
| Status | **2026-12-20: PI closed loop successfully running; closed-loop control achieved** |

### Goal

Oxidation and film coating in a vertical furnace depend on a carefully controlled temperature profile. The temperature must not only reach a target; it must also evolve over time in the desired way. Our small simulator focuses on **closed-loop temperature-curve control**: sense temperature, drive the actuators, observe the response, and let data and models guide the controller.

The project began with basic links such as temperature measurement, fan airflow and PWM duty-cycle regulation. After repeated debugging, we successfully ran a PI closed loop with model prediction. The model-prediction part addresses thermal inertia, the PI feedback loop keeps regulating, and ambient adaptation lets the device choose its simulation range for the surrounding temperature. What was once a plan to “run the loop” is now an operating result on real hardware.

### My role and teamwork

My main responsibilities were:

- **Project planning:** helping define the problem to simulate, the overall goals and the roadmap.
- **Overall design:** coordinating power, temperature sensing, fan airflow, power/duty-cycle regulation, display and data collection at the system level.
- **Module power supplies:** powering each module, including the 12 V output from the mains plug into the 12 V-to-5 V auxiliary supply and the 12 V input requirement of the switching power module.

This was a team project. According to the team's public project records:

| Member | Main contribution |
| --- | --- |
| 李圣尧 (me) | Project planning, overall design, power supply for each module; recorded as auxiliary power design in the teammate's log |
| 李红宇 | Hardware for the heating and ventilation modules |
| 李俊霆 | Sensor assembly and debugging |
| 黄睿竣 | Main control panel and data integration |
| 闫泽涵 | 3D modelling and printing |

> Other members' roles and some hardware details are referenced from the teammate's public log: [RicardoMLee0721/weiwonaixuyongcun](https://gitee.com/RicardoMLee0721/weiwonaixuyongcun). This repository reflects our own project's actual progress.

### System and key modules

- **Power input — mains to 12 V:** a plug connects to the mains and outputs 12 V to power the 12 V-to-5 V auxiliary supply.
- **Auxiliary supply — 12 V to 5 V:** converts 12 V to 5 V for the 5 V modules. Powering each module is one of my main responsibilities.
- **Duty-cycle regulation — PWM and switching power module:** the switching power module requires a 12 V input, and PWM adjusts its duty cycle as part of the power-control chain for temperature regulation.
- **Main controller — ESP32-S3:** the teammate's hardware list records an ESP32-S3 as the main controller for data processing and output, with ESP32-S2 Mini boards assisting with acquisition and ventilation drive.
- **Heating — nichrome resistance wire and aluminium-tube chamber:** the team record describes an aluminium tube as the furnace chamber with nichrome alloy resistance wire wound around it as the heating element. Its thermal inertia is a key challenge for closed-loop control and a reason for introducing model prediction.
- **Temperature sensing — NTC thermistor:** temperature is measured with an NTC thermistor. Early readings drifted, so the team averaged multiple samples to reduce drift; reliable feedback is essential for the closed loop.
- **Airflow actuator — 5 V fan with a series resistor:** the fan is powered at 5 V. Its airflow was too strong during testing, so a resistor was added in series to reduce it; the teammate's hardware list also records a TB6612 driver for the ventilation module.
- **Data collection — from manual sampling to Wi-Fi:** temperature was initially sampled manually; later we chose a Wi-Fi module for collecting and transmitting temperature data. Handwritten notes and online data both provided evidence for prediction and debugging.
- **Display and monitoring — OLED and host-computer interface:** temperature data will ultimately appear on an OLED screen; during this experiment we also followed the real-time state and curves of the silicon thermal-oxidation process in a host-computer interface. Changing the OLED content to a control curve remains a later plan.

### Experiment log — 2026-12-20: the day the loop ran

Today we **successfully ran the PI closed loop**. It includes **model prediction to reduce thermal inertia**, and the device can **adapt to the ambient temperature and autonomously adjust its simulation range**. From handwritten samples to software monitoring, from powering individual modules to making the whole system regulate itself from temperature feedback, the project completed a real journey from code to a physical object.

![Final-project apparatus beside a laptop: the apparatus on the left, and the laptop screen showing the silicon thermal-oxidation process interface, equipment diagram and operating curves](images/final-project-apparatus-dashboard.jpg)

> **Apparatus and host-computer monitoring interface:** the apparatus and laptop sit side by side; the screen shows the silicon thermal-oxidation interface, equipment diagram and curves, helping us relate the physical state to the software view.

![Closed-loop debugging bench: energized breadboard circuit, controller board, OLED module and laptop, with handwritten temperature logs on the desk](images/final-project-closed-loop-bench.jpg)

> **Closed-loop debugging bench:** the breadboard circuit, controller board and OLED module are powered, with jumper wires to test points and handwritten notes beside the computer.

![Original handwritten temperature sampling sheet: temperature readings recorded over time, with draft tests under fan and no-fan conditions](images/final-project-temperature-log.jpg)

> **Handwritten temperature samples:** readings recorded over time, including draft comparisons with and without a fan. These raw observations helped us understand heating and thermal inertia and supported model and control debugging.

### Debugging journey: every step prepared the loop

The breakthrough did not happen overnight. Earlier we focused on temperature regulation and testing, working through power, wiring, temperature sensing, fan airflow and duty cycle. Real hardware raised real problems:

- At 5 V the fan produced too much airflow, so a resistor was placed in series.
- Temperature acquisition started with manually writing down each reading and later moved to a Wi-Fi module.
- NTC readings drifted, so multiple samples were averaged.
- According to the teammate's log, the resistance-wire heater had strong thermal inertia and tended to overshoot; an intermediate approach of staged heating and slow approach was used to keep it stable.

These practical issues led us to use data and models to improve the controller. Ultimately, model prediction, PI feedback, power and actuator modules were joined into a working loop — no longer only a plan in a document.

![Early final-project lab photo: team members wiring modules, checking power and testing temperature regulation](images/final-project-lab-testing.jpg)

![Close-up of thermal-control wiring: a blue circuit module connected by screw terminals beside a black cylindrical component](images/final-project-thermal-wiring.jpg)

![Early electronics debugging setup: OLED module and small blue fan on a breadboard with jumper wires and a circuit board on the right](images/final-project-control-setup.jpg)

### Stage summary

From collecting data to model prediction, from temperature testing to a PI closed loop actually running on hardware, and to automatic ambient-temperature adaptation and simulation-range adjustment, the earlier control goal has now been realised on a physical device. Starting with basics such as each module's power supply and wiring, getting the temperature measured accurately and the actuators working properly is what allows models and algorithms to run on a real, verifiable apparatus. That is the most valuable lesson I take from this final project.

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
- [images/final-project-team.jpg](images/final-project-team.jpg) — final-project team with the finished prototype (2364 × 1774).
- [images/final-project-apparatus-dashboard.jpg](images/final-project-apparatus-dashboard.jpg) — apparatus and host-computer monitoring interface (1920 × 1440).
- [images/final-project-closed-loop-bench.jpg](images/final-project-closed-loop-bench.jpg) — closed-loop debugging bench (1774 × 2364).
- [images/final-project-temperature-log.jpg](images/final-project-temperature-log.jpg) — handwritten temperature sampling log (1774 × 2364).
- [images/final-project-lab-testing.jpg](images/final-project-lab-testing.jpg) — earlier final-project lab photo (1440 × 1080).
- [images/final-project-thermal-wiring.jpg](images/final-project-thermal-wiring.jpg) — final-project thermal wiring close-up (1440 × 1080).
- [images/final-project-control-setup.jpg](images/final-project-control-setup.jpg) — final-project electronics debugging setup (1440 × 1080).
- [images/cyber-fish-tank-team.jpg](images/cyber-fish-tank-team.jpg) — midterm team photo (2364 × 1773).
- [images/cyber-fish-tank.jpg](images/cyber-fish-tank.jpg) — midterm making photo (1706 × 1280).
- [images/paint1.jpg](images/paint1.jpg) — soldering practice photo.

All HTML pages are self-contained static files. Download or clone the repository and open them in a browser to view the full pages.
