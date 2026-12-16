"""demo2 声纹注册与验证：用电脑麦克风录音，sherpa-onnx + CAM++ 算 embedding 并做余弦相似度比对。

推荐用法（conda run 在 Windows 下会捕获 stdout，中文可能编码错误，所以加 --no-capture-output）：
    conda run -n deskpet --no-capture-output python src/voice_demo.py --enroll
    conda run -n deskpet --no-capture-output python src/voice_demo.py --verify

交互式用法：
    conda run -n deskpet --no-capture-output python src/voice_demo.py

流程：
    1. --enroll：录 3 秒主人声音完成注册，embedding 存 data/voice/enroll/master_emb.npy
    2. --verify：再录一段，和 master 比相似度。>=0.5 判同一人，<0.5 判不同人

说明：声音数据、embedding 都只在 data/，该目录已加入 .gitignore，不会提交。
"""

import argparse
import os
import sys

import numpy as np
import sounddevice as sd
import soundfile as sf
import sherpa_onnx as so

MODEL_PATH = os.path.join(
    os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
    "models", "campplus", "model.onnx",
)
SAMPLE_RATE = 16000   # CAM++ 中文声纹模型用 16kHz
DURATION = 3.0        # 每次录 3 秒
THRESHOLD = 0.5

ENROLL_DIR = os.path.join("data", "voice", "enroll")
ENROLL_WAV = os.path.join(ENROLL_DIR, "master.wav")
ENROLL_NPY = os.path.join(ENROLL_DIR, "master_emb.npy")


def ensure_dirs():
    os.makedirs(ENROLL_DIR, exist_ok=True)
    os.makedirs(os.path.join("data", "voice", "test"), exist_ok=True)


def check_model():
    if not os.path.exists(MODEL_PATH):
        print(f"模型文件不存在：{MODEL_PATH}")
        print("下载方式见 docs/环境搭建.md 第 5 节")
        sys.exit(1)


def build_extractor():
    cfg = so.SpeakerEmbeddingExtractorConfig(
        model=MODEL_PATH,
        num_threads=4,
        provider="cpu",
    )
    return so.SpeakerEmbeddingExtractor(cfg)


def record(prompt="按回车开始录音", duration=DURATION, confirm=True):
    """录一段音频，返回 float32 一维数组（范围 [-1, 1]）。

    confirm=True 时先等一次回车（交互菜单用）；
    confirm=False 时直接开录（双模态串联用，等待/倒计时由调用方负责，
    避免出现两层 input 导致 q 退出被吞）。
    """
    if confirm:
        input(prompt + f"，时长 {duration:.0f}s：")
    print("录音中...")
    frames = int(SAMPLE_RATE * duration)
    try:
        samples = sd.rec(frames, samplerate=SAMPLE_RATE, channels=1, dtype="float32")
        sd.wait()
    except Exception as e:
        print(f"录音失败：{e}")
        print("检查麦克风是否被占用，或系统采样率是否支持 16kHz")
        sys.exit(1)
    print("录音完成")
    return samples.reshape(-1)


def save_wav(path, samples):
    sf.write(path, samples, SAMPLE_RATE)


def extract_embedding(extractor, wav_path):
    """从 wav 文件提取 192 维 embedding，返回 numpy 数组"""
    samples, sr = sf.read(wav_path, dtype="float32")
    if sr != SAMPLE_RATE:
        print(f"警告：采样率 {sr} 不是 {SAMPLE_RATE}，可能影响精度")
    if samples.ndim > 1:
        samples = samples.mean(axis=1)  # 转成单声道
    s = extractor.create_stream()
    s.accept_waveform(SAMPLE_RATE, samples)
    s.input_finished()
    emb = np.array(extractor.compute(s), dtype=np.float32)
    return emb


def cosine_similarity(a, b):
    return float(np.dot(a, b) / (np.linalg.norm(a) * np.linalg.norm(b)))


def enroll(extractor, n=3):
    """声纹注册：录 n 段取平均（对齐 状态机设计.md b 阶段设计：
    「使用环境下录 3 段取平均」，抗环境/设备漂移）。覆盖旧模板。"""
    print(f"\n--- 声纹注册（录 {n} 段取平均，将覆盖旧模板）---")
    embs = []
    for i in range(n):
        samples = record(f"第 {i+1}/{n} 段：正对麦克风，用日常音量说话，按回车开始录 3 秒")
        wav = ENROLL_WAV if i == 0 else ENROLL_WAV.replace(".wav", f"_{i+1}.wav")
        save_wav(wav, samples)
        embs.append(extract_embedding(extractor, wav))
        print(f"  第 {i+1}/{n} 段完成")
    master = np.mean(embs, axis=0)
    np.save(ENROLL_NPY, master)
    print(f"已保存 embedding：{ENROLL_NPY}，维度 {master.shape}（{n} 段平均，旧模板已覆盖）")


def verify(extractor):
    print("\n--- 声纹验证 ---")
    if not os.path.exists(ENROLL_NPY):
        print("还没注册，先选 [e]nroll")
        return
    master_emb = np.load(ENROLL_NPY)
    samples = record("按回车开始录 3 秒待验证声音")
    test_wav = os.path.join("data", "voice", "test", "verify.wav")
    save_wav(test_wav, samples)
    test_emb = extract_embedding(extractor, test_wav)
    score = cosine_similarity(master_emb, test_emb)
    print(f"相似度：{score:.3f}")
    print("结果：同一人" if score >= THRESHOLD else "结果：不同人")


def interactive_loop(extractor):
    while True:
        print("\n[e]nroll 注册  |  [v]erify 验证  |  [q]uit 退出")
        try:
            choice = input("选一项：").strip().lower()
        except EOFError:
            print("\n检测到非交互式环境，请改用命令行参数：--enroll / --verify")
            break
        if choice == "e":
            enroll(extractor)
        elif choice == "v":
            verify(extractor)
        elif choice == "q":
            break
        else:
            print("请输入 e / v / q")


def main():
    parser = argparse.ArgumentParser(description="声纹注册与验证 demo")
    parser.add_argument("-e", "--enroll", action="store_true", help="注册主人声音")
    parser.add_argument("-v", "--verify", action="store_true", help="验证待测声音")
    args = parser.parse_args()

    check_model()
    ensure_dirs()
    extractor = build_extractor()
    print(f"模型加载成功，embedding 维度：{extractor.dim}")

    if args.enroll:
        enroll(extractor)
    elif args.verify:
        verify(extractor)
    else:
        interactive_loop(extractor)


if __name__ == "__main__":
    main()
