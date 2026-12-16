# 2023112450 Zhang Tianxin · Codes to Things HTMLLog

Personal log site for the course *From Code to Things: Make What You Imagine* (Fall 2026, Southwest Jiaotong University).

The site follows the course template: one index page plus twelve standalone chapter pages (`0.html` ~ `11.html`), sharing the template `style.css`.

## Structure

```
index.html     table of contents (title, student ID and name, links to 0~11)
style.css      template colours and page styles
0.html         about me
1.html         what is a maker
2.html         Git project management
3.html         3D design
4.html         3D printing
5.html         soldering
6.html         embedded computing (E1~E8, ESP32-S2)
7.html         mid-term maker project
8.html         PCB design
9.html         laser cutting
10.html        design thinking
11.html        final project
Project/       code, images, videos and project files for each chapter
serve.py       local preview server (UTF-8, port 8000)
```

## Viewing it

Gitee serves `.html` files as plain source code, not rendered pages, and the Pages service has been offline since May 2024. So the repository link is what gets submitted, and the pages are checked locally:

```
python serve.py
# then open http://127.0.0.1:8000/index.html
```

## Notes

- Code, screenshots and videos for each chapter live under `Project/`, grouped by chapter.
- Videos are compressed before being committed; the original 1080p files are too large for the repository.
- WiFi credentials in the ESP32 examples are placeholders (`你的WiFi名称` / `********`).

Chinese version: [README.md](README.md)
