我是集成电路尹文哲。

- 选这门课的原因：想要锻炼自己的实践操作能力
- 这学期想造一台半导体设备

## 课程个人日志（HTMLLog）

- [打开课程日志首页 index.html](index.html)：按照课程 0–13 框架组织的个人 HTMLLog，含 14 个主题页、课程目录与附录。
- 主题页：`0.html`（个人简介）到 `13.html`（期末创新项目）；每页保留“返回首页 / 上一条 / 下一条”和该主题的固定字段。
- [完整版日志](full-log.html)：2026-12-19 的详细记录，含装配尺寸、铲子前缘三轮迭代、测试包、验证边界与全部图片。
- [附录与关联项目](appendix.html)：小智语音四舵机机械臂（独立仓库，关联项目）、工程文件下载与来源说明。
- 页面样式为自包含静态资源：`style.css`、`assets/img/`、`assets/fonts/`、`assets/site.js`；不依赖外部 CDN。

> 2026-12-20 更新：附录已更新小智语音四舵机机械臂的实物验收状态（四路舵机、语音、网页、超声波、OLED/麦克风/喇叭）、四路接线表与未逐脚核对项；此前补入的桌面硬件调试照片保留；第 13 页补入期末项目团队合照（5 人，成员姓名与分工仍待补充）。

> 课程站点部署时可把仓库根目录中的 `index.html`、`0.html`–`13.html`、`appendix.html`、`full-log.html`、`style.css`、`assets/` 以及 `ArduinoCrane/`、`wafer_hand/` 一并放入 `JD2026/yinwenzhe2026112844/`。

## 项目

### 中期 / 电机项目：ArduinoCrane

ESP32-S2 Mini + 两个 SG90 的起重机模型：保留 40 ms 速度斜坡和中位吸附，通过自建 WiFi 热点，用手机网页遥控底座和吊臂。2026-12-18 在旧限位下完成实机测试，使用 5V 充电宝供电；最新 0°–180° 与 GPIO16 改动待复测。

- [课程页 9：中期创客项目](9.html)
- [课程页 8：电机项目](8.html)
- [ArduinoCrane 完整 HTML 日志](ArduinoCrane/开发日志.html)
- [项目简介](ArduinoCrane/项目简介.md) · [接线与使用说明](ArduinoCrane/README.md) · [固件](ArduinoCrane/ArduinoCrane_ESP32S2_WiFi.ino)

### 期末创新项目：WaferHand 晶圆搬运机械臂

根据三块 STEP 零件板重构的晶圆搬运机械臂：34 件主零件、7 个装配模块、8 步装配流程；配套整机渲染、爆炸视图和 7 页装配手册。另生成 `test_pack_A1.3mf`（5 个测试对象），并把铲子前缘从 3.5 mm 直壁改为 30 mm 长缓坡（约 6.3°、刃口 0.2 mm）。

- [课程页 13：期末创新项目](13.html)
- [项目说明与状态边界](wafer_hand/README.md)
- [装配手册 PDF](wafer_hand/files/wafer_transfer_robot_assembly_manual.pdf)
- [A1 测试包（3MF）](wafer_hand/files/test_pack_A1.3mf)
- [铲子薄边 STL（单独零件）](wafer_hand/files/未命名_铲子_薄边.stl)
- [完整装配 STL（14 个 body，仅铲子修改）](wafer_hand/files/未命名_完整装配_薄边.stl)

> 当前状态：模型、装配重构、渲染、手册、测试包和 STL 已完成；**没有打印、实物装配或晶圆搬运演示**。期末为团队项目，团队名称、成员与个人分工待补。

## 同期关联项目

- **小智语音四舵机机械臂（ESP32-S3）**：独立仓库 [F-N2H4-B/diy-xiaozhi-ai-chatbot](https://gitee.com/F-N2H4-B/diy-xiaozhi-ai-chatbot)（桌面外壳与早期资料）。2026-12-20 已完成 ESP32-S3 本机直控四舵机机械臂的语音、网页、超声波与整机验收；旧的电脑端 MCP 桥路线已不是当前接线。当前引脚、已验证项与未逐脚核对项见 [附录](appendix.html#xiaozhi)。

## 其他文件

- [LICENSE](LICENSE)
- [README.en.md](README.en.md)
