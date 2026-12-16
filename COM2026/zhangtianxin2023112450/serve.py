"""本地预览用的小服务器。

直接双击 html 也能看，但 .md、.ino 这类文件在浏览器里容易按 GBK 解码成乱码，
所以这里统一给文本类型加上 charset=utf-8，顺便关掉缓存，改完刷新就是最新的。

用法：在仓库根目录执行  python serve.py，然后打开 http://127.0.0.1:8000/index.html
"""
import http.server
import os
import socketserver

ROOT = os.path.dirname(os.path.abspath(__file__))
PORT = 8000

TEXT_TYPES = {
    ".html": "text/html; charset=utf-8",
    ".htm": "text/html; charset=utf-8",
    ".css": "text/css; charset=utf-8",
    ".js": "application/javascript; charset=utf-8",
    ".md": "text/plain; charset=utf-8",
    ".txt": "text/plain; charset=utf-8",
    ".ino": "text/plain; charset=utf-8",
    ".json": "application/json; charset=utf-8",
}


class Handler(http.server.SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=ROOT, **kwargs)

    def guess_type(self, path):
        ext = os.path.splitext(path)[1].lower()
        if ext in TEXT_TYPES:
            return TEXT_TYPES[ext]
        return super().guess_type(path)

    def end_headers(self):
        self.send_header("Cache-Control", "no-store")
        super().end_headers()


class Server(socketserver.ThreadingTCPServer):
    allow_reuse_address = True
    daemon_threads = True


if __name__ == "__main__":
    with Server(("127.0.0.1", PORT), Handler) as httpd:
        print("http://127.0.0.1:%d/index.html" % PORT)
        httpd.serve_forever()
