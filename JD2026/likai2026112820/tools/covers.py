#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""生成 13 张周次封面 SVG（480x300），放在 html/assets/covers/。
这些图是占位性质的"图纸风"封面，之后可以直接换成实拍照片。"""
from pathlib import Path

OUT = Path(__file__).resolve().parent.parent / "html" / "assets" / "covers"

PAPER = "#f3f0e7"
GRID = "#e2ddcf"
INK = "#1b1e1b"
MUTED = "#8a8f84"
ACCENT = "#0f6b5c"
COPPER = "#b45a1e"

MOTIFS = {
    "00": """
      <circle cx="240" cy="126" r="34"/>
      <path d="M182 214c0-32 26-58 58-58s58 26 58 58"/>
      <circle cx="240" cy="126" r="5" fill="{copper}" stroke="none"/>""",
    "01": """
      <g>
        <circle cx="240" cy="150" r="46"/>
        <circle cx="240" cy="150" r="18"/>
        {teeth}
        <circle cx="240" cy="150" r="6" fill="{copper}" stroke="none"/>
      </g>""",
    "02": """
      <path d="M196 104v92"/>
      <path d="M196 104c0 34 24 46 48 46s48 12 48 46"/>
      <circle cx="196" cy="104" r="9" fill="{paper}"/>
      <circle cx="196" cy="196" r="9" fill="{paper}"/>
      <circle cx="292" cy="196" r="9" fill="{paper}"/>
      <circle cx="292" cy="196" r="4" fill="{copper}" stroke="none"/>""",
    "03": """
      <path d="M240 82l64 34v68l-64 34-64-34V116z"/>
      <path d="M176 116l64 34 64-34M240 150v68"/>
      <path d="M176 214v18M240 230v-18" stroke="{copper}"/>
      <path d="M176 226h128" stroke="{copper}"/>""",
    "04": """
      <path d="M222 96h36l-8 30h-20z"/>
      <path d="M240 126v22" stroke-dasharray="3 5"/>
      <path d="M172 168h136M172 182h136M172 196h136M190 210h100"/>
      <path d="M172 168c34-10 102-10 136 0" stroke="{copper}"/>""",
    "05": """
      <rect x="188" y="150" width="92" height="46" rx="6"/>
      <circle cx="234" cy="173" r="9"/>
      <path d="M280 150c18-8 34-2 40 12-16 10-32 8-40-12z" stroke="{copper}"/>
      <path d="M300 96l-22 42"/>
      <path d="M300 96l14-10" stroke="{copper}"/>""",
    "06": """
      <rect x="204" y="118" width="72" height="64" rx="6"/>
      <path d="M192 130h12M192 146h12M192 162h12M276 130h12M276 146h12M276 162h12"/>
      <path d="M216 138h16v26h16v-14h16" stroke="{copper}"/>
      <circle cx="266" cy="128" r="4" fill="{copper}" stroke="none"/>""",
    "07": """
      <rect x="202" y="132" width="78" height="56" rx="8"/>
      <rect x="222" y="104" width="38" height="22" rx="6"/>
      <path d="M280 146h26v-22"/>
      <path d="M306 124l-8-10M306 124l8-10" stroke="{copper}"/>
      <circle cx="214" cy="198" r="10"/>
      <circle cx="268" cy="198" r="10"/>""",
    "08": """
      <path d="M150 206h44v-52h54v-38h44"/>
      <path d="M150 236h74v-30h58v-30h46"/>
      <circle cx="194" cy="206" r="6" fill="{paper}"/>
      <circle cx="248" cy="154" r="6" fill="{paper}"/>
      <circle cx="282" cy="176" r="6" fill="{paper}"/>
      <rect x="246" y="118" width="44" height="34" rx="4" stroke="{copper}"/>""",
    "09": """
      <path d="M158 88l26 18-14 30"/>
      <path d="M184 106l52 66" stroke="{copper}" stroke-dasharray="6 5"/>
      <path d="M262 150l30 18v34l-30 18-30-18v-34z"/>
      <path d="M238 128l6 6M256 118l4 8" stroke="{copper}"/>""",
    "10": """
      <path d="M144 164l48-44 48 44-48 44z"/>
      <path d="M240 164l48-44 48 44-48 44z" stroke="{copper}"/>
      <path d="M192 164h48" />""",
    "11": """
      <path d="M240 88c14 16 22 34 22 54 0 16-4 28-10 38h-24c-6-10-10-22-10-38 0-20 8-38 22-54z"/>
      <path d="M226 180l-16 26 20-6M254 180l16 26-20-6"/>
      <circle cx="240" cy="138" r="10" stroke="{copper}"/>
      <path d="M240 206v18M234 224l6 10 6-10" stroke="{copper}"/>""",
}

TEETH = "".join(
    f'<rect x="234" y="92" width="12" height="22" rx="3" transform="rotate({a} 240 150)"/>'
    for a in range(0, 360, 45)
)


def cover(num: str) -> str:
    motif = MOTIFS[num].format(teeth=TEETH, copper=COPPER, paper=PAPER)
    return f"""<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 480 300" width="480" height="300" role="img" aria-label="第 {int(num)} 周封面">
  <defs>
    <pattern id="g{num}" width="24" height="24" patternUnits="userSpaceOnUse">
      <path d="M24 0H0v24" fill="none" stroke="{GRID}" stroke-width="1"/>
    </pattern>
  </defs>
  <rect width="480" height="300" fill="{PAPER}"/>
  <rect width="480" height="300" fill="url(#g{num})" opacity=".7"/>
  <text x="26" y="40" font-family="ui-monospace, Consolas, monospace" font-size="12" letter-spacing="2.6" fill="{MUTED}">WEEK {num}</text>
  <text x="454" y="286" text-anchor="end" font-family="ui-monospace, Consolas, monospace" font-size="132" font-weight="700" fill="#e7e2d3">{num}</text>
  <g fill="none" stroke="{ACCENT}" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round">
    {motif}
  </g>
  <path d="M26 60h54" stroke="{COPPER}" stroke-width="2"/>
</svg>
"""


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    for num in [f"{i:02d}" for i in range(12)]:
        (OUT / f"w{num}.svg").write_text(cover(num), encoding="utf-8")
    print(f"OK 生成 12 张封面 -> {OUT}")


if __name__ == "__main__":
    main()
