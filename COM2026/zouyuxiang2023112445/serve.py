#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""课程日志站的本地预览/保存服务器。

启动：python serve.py
地址：http://127.0.0.1:8642

只监听本机，提供 html/ 目录静态文件；网页编辑器点「保存」时 POST /api/save，
把数据写回 html/posts.json。视频通过 POST /api/upload-video 存到 html/video/。
无第三方依赖。
"""

import json
import re
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

ROOT = Path(__file__).resolve().parent / "html"
POSTS = ROOT / "posts.json"
VIDEO_DIR = ROOT / "video"
PORT = 8642
MAX_VIDEO = 200 * 1024 * 1024  # 200MB


class WeblogHandler(SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=str(ROOT), **kwargs)

    def do_POST(self):
        path = self.path.split("?", 1)[0]
        if path == "/api/save":
            self.save_posts()
        elif path == "/api/upload-video":
            self.upload_video()
        else:
            self.send_error(404, "Not Found")

    def respond_json(self, obj, status=200):
        body = json.dumps(obj, ensure_ascii=False).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def save_posts(self):
        try:
            length = int(self.headers.get("Content-Length", "0"))
            raw = self.rfile.read(length)
            data = json.loads(raw.decode("utf-8"))
            if not isinstance(data, list):
                raise ValueError("posts.json 必须是数组")
        except Exception as exc:
            self.respond_json({"ok": False, "error": str(exc)}, 400)
            return

        POSTS.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        self.respond_json({"ok": True, "count": len(data)})

    def upload_video(self):
        """极简 multipart 解析：只取名为 file 的第一个字段，无第三方依赖。"""
        try:
            ctype = self.headers.get("Content-Type", "")
            m = re.search(r"boundary=(?:\"([^\"]+)\"|([^;]+))", ctype)
            if not m:
                raise ValueError("缺少 multipart boundary")
            boundary = (m.group(1) or m.group(2)).strip().encode()
            length = int(self.headers.get("Content-Length", "0"))
            if length <= 0 or length > MAX_VIDEO + 1024 * 1024:
                raise ValueError("视频文件过大（上限 200MB）")

            raw = self.rfile.read(length)
            for part in raw.split(b"--" + boundary):
                if b'name="file"' not in part:
                    continue
                head, sep, data = part.partition(b"\r\n\r\n")
                if not sep:
                    continue
                data = data[:-2] if data.endswith(b"\r\n") else data
                fm = re.search(r'filename="([^"]+)"', head.decode("utf-8", "ignore"))
                if not fm or not data:
                    continue
                original = Path(fm.group(1)).name
                suffix = Path(original).suffix.lower()
                if suffix not in {".mp4", ".webm", ".mov", ".m4v"}:
                    raise ValueError("仅支持 mp4 / webm / mov / m4v")
                if len(data) > MAX_VIDEO:
                    raise ValueError("视频文件过大（上限 200MB）")

                VIDEO_DIR.mkdir(exist_ok=True)
                safe = re.sub(r"[^0-9A-Za-z._-]", "_", original)
                target = VIDEO_DIR / safe
                target.write_bytes(data)
                self.respond_json({"ok": True, "src": "video/" + safe, "bytes": len(data)})
                return
            raise ValueError("没有找到名为 file 的视频字段")
        except Exception as exc:
            self.respond_json({"ok": False, "error": str(exc)}, 400)

    def log_message(self, fmt, *args):
        print("[weblog] " + (fmt % args))


if __name__ == "__main__":
    print(f"Weblog: http://127.0.0.1:{PORT}/")
    print(f"Posts : {POSTS}")
    print(f"Video : {VIDEO_DIR}")
    ThreadingHTTPServer(("127.0.0.1", PORT), WeblogHandler).serve_forever()
