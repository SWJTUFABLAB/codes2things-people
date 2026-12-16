# -*- coding: utf-8 -*-
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import cloud_asr

print("available:", cloud_asr.available())
for seg in ["seg_049.wav", "seg_050.wav", "seg_012.wav"]:
    p = os.path.join(HERE, "segments", seg)
    print(seg, "->", repr(cloud_asr.transcribe(p)))
