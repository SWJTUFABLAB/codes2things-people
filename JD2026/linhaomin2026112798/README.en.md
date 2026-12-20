# Lin Haomin's HTMLLog · From Code to Things (JD2026)

A personal course log for *From Code to Things* (JD2026), built as a plain static website. It records the full making process: Git, 3D design and printing, soldering, embedded programming, PCB design, design thinking, a smart desktop companion, and an MSL exposure-timer storage box.

> **Entry point: `html/index.html`** (required by the course)
>
> Repository: <https://gitee.com/linhaomindezhuanshukongjian/linhaomindezhuanshucangkuya>

## Preview

Gitee Pages was discontinued in 2024, so there is no `*.gitee.io` address. The course only requires the Gitee repository link. To view the site:

- Clone the repository and open `html/index.html` directly; or
- Run `python -m http.server 8000` in the repository root and open `http://localhost:8000/html/`; or
- Mirror the repository to GitHub and enable GitHub Pages (root directory), then open `https://<user>.github.io/<repo>/html/`.

The root `index.html` redirects to `html/index.html`, so hosting the repository root also works.

## Sections

| # | Page | Topic |
| --- | --- | --- |
| 01 | [Profile](html/01-profile.html) | Who I am, why this course, semester goals |
| 02 | [What is a Maker](html/02-maker.html) | FabLab, open hardware, the maker loop |
| 03 | [Git](html/03-git.html) | Three areas, commands, commit messages, Gitee |
| 04 | [3D Design & Printing](html/04-3d.html) | Parametric modelling, slicing, tolerances |
| 05 | [Soldering](html/05-soldering.html) | Five-step method, joint inspection, debugging |
| 06 | [Embedded Computing](html/06-embedded.html) | ESP32-S2, ST7789 display, DHT11, non-blocking code |
| 07 | [Midterm Project](html/07-midterm.html) | Smart desktop companion: requirements, BOM, ST7789 bring-up, weather UI, enclosure |
| 08 | [PCB Design](html/08-pcb.html) | Schematic, layout, routing, fabrication, bring-up |
| 09 | [Design Thinking](html/09-design-thinking.html) | Double diamond, interviews, prototypes, testing |
| 10 | [Final Project](html/10-final.html) | Semiconductor package MSL exposure timer storage box (5-person team, completed · demo) |

## Structure

```text
.
├── index.html                 # redirect to html/index.html
├── html/
│   ├── index.html             # required entry
│   ├── 01-profile.html … 10-final.html
│   └── assets/
│       ├── css/style.css
│       ├── js/main.js
│       └── img/               # avatar, covers, PCB layout (SVG)
├── README.md
├── README.en.md
├── 使用说明.md
└── .gitignore
```

## Tech

Hand-written HTML, CSS and JavaScript. No framework, no build step, no external CDN. Responsive, light/dark theme, print-friendly, keyboard accessible.

## License

MIT — see [LICENSE](LICENSE).
