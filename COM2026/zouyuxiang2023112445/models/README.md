# models/ 放什么

预训练模型文件，体积大，**不提交 git**，每台机器按下面的方式自己下载。

| 模型 | 用途 | 下载方式 |
|---|---|---|
| CAM++（3dspeaker_speech_campplus_sv_zh-cn_16k） | 声纹 embedding 提取，sherpa-onnx 用 | 见 `docs/环境搭建.md` 第 6 节 |
| Silero VAD（可选，第二期） | 判断音频帧是否为人声 | 同上 |

目录内容示例：

```
models/
└── campplus/
    ├── model.onnx
    └── README.md   # 模型自带说明
```
