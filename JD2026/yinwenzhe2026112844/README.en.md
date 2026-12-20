# shenle

Personal development log of Yin Wenzhe (尹文哲), majoring in integrated circuits.

## Course HTMLLog (updated 2026-12-19)

- [Course log home page (index.html)](index.html) — a 14-page HTMLLog following the course 0–13 framework, with index cards, previous/next navigation and topic fields.
- Topic pages: `0.html` (profile) through `13.html` (final project).
- [Full long-form log](full-log.html) — detailed WaferHand build record, blade-ramp iterations, 3MF test pack, verification boundaries and images.
- [Appendix](appendix.html) — related Xiaozhi project, downloads and sources.
- Static assets are local: `style.css`, `assets/img/`, `assets/fonts/`, `assets/site.js`. No external CDN is required.

> Update 2026-12-20: the appendix now includes the full-size Xiaozhi hardware workbench photo (ESP32-S3 breadboard, speaker and two SG90 servos).

## Projects

### Midterm / Motor: ArduinoCrane

ESP32-S2 Mini crane with two SG90 servos, 40 ms ramps, a self-hosted WiFi AP and a phone web UI. Physical tests passed on 2026-12-18 under the old travel limits and power bank; the latest 0°–180° / GPIO16 changes still need re-testing.

- [Course page 9](9.html) · [Course page 8](8.html)
- [ArduinoCrane full HTML log](ArduinoCrane/开发日志.html)

### Final: WaferHand wafer-transfer robot

34 main parts reconstructed from three STEP part sheets, 7 assembly modules and an 8-step build sequence, with a 7-page manual. A 5-object A1 test pack and a wafer-fork leading edge with a 30 mm ramp, 0.2 mm edge and ~6.3° slope were produced. Nothing has been printed or physically assembled yet; the final project is a team project and team details are pending.

- [Course page 13](13.html)
- [WaferHand notes](wafer_hand/README.md)
- [Assembly manual PDF](wafer_hand/files/wafer_transfer_robot_assembly_manual.pdf)
- [A1 test pack (3MF)](wafer_hand/files/test_pack_A1.3mf)
- [Wafer fork STL](wafer_hand/files/未命名_铲子_薄边.stl)
- [Full 14-body assembly STL](wafer_hand/files/未命名_完整装配_薄边.stl)

## Related project

- **Xiaozhi AI voice assistant (ESP32-S3)**: [F-N2H4-B/diy-xiaozhi-ai-chatbot](https://gitee.com/F-N2H4-B/diy-xiaozhi-ai-chatbot). Enclosure modeling, SolidWorks assembly, Bambu print layout and a PC-side MCP bridge; the enclosure has not been printed and the voice-to-arm path has not been tested end-to-end on real hardware.

## License

MIT — see [LICENSE](LICENSE).
