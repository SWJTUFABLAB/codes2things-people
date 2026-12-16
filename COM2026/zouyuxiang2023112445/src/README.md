# src/ 代码目录

Python 原型代码。一个模块一个文件，能独立跑，不提前搭框架。

## 计划中的文件

| 文件 | 目标 | 说明 |
|---|---|---|
| `face_demo.py` | G1 人脸朝向 | 打开摄像头，MediaPipe 取人脸关键点，算偏航角并在画面标注"正对/偏转" |
| `voice_demo.py` | G2 声纹注册与验证 | 录 3 秒声音存 wav，sherpa-onnx 提取 embedding，再录一段算余弦相似度 |
| `state_machine.py` | 第二期 | 五级状态机，等 G1、G2 跑通后再写 |

## 运行方式

```
conda activate deskpet
python src/face_demo.py
```

## 约定

- 不搞配置框架，参数写在文件顶部常量里
- 每个 demo 自带 `main()`，`python src/xxx.py` 直接跑
- 阈值（正脸角度阈值、声纹相似度阈值）先写死，跑通后再考虑外提
