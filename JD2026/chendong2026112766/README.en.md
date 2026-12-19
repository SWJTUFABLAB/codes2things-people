# car

STM32F103C8T6 electronics-contest smart-car project. The repository currently contains the hardware bring-up log from 2026-12-18 (10 photos with captions), selected firmware for hardware self-tests, and the first firmware snapshot.

- [Hardware bring-up and flashing log (Chinese)](JD2026/2026112766/README.md)
- [Selected firmware code (Chinese notes)](JD2026/2026112766/code/)
- [First firmware snapshot](JD2026/2026112766/index.htm1)

## Status

- The controller, motor driver, encoder motors, battery, MPU6050, five-channel infrared line sensor, and 4x4 matrix keypad have been wired on the bench.
- A firmware image was downloaded through USB-TTL with FlyMcu over normal ISP and RAM ISP; the RAM ISP run reports a matching MD5 checksum.
- Motor control loops, gyro calibration, line-following parameters, and full navigation still need to be verified with serial test output.
