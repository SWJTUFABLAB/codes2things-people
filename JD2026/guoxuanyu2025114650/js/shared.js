/* =========================================================
   从代码到实物 · HTMLLog
   Shared helpers, icons and page chrome.
   Loaded before js/app.js (home) and js/detail.js (subpages).
   ========================================================= */
(function () {
  "use strict";

  const DATA = window.COURSE_DATA;

  if (!DATA || !Array.isArray(DATA.lessons) || !Array.isArray(DATA.sections)) {
    console.error("[HTMLLog] js/data.js 没有正确加载。");
    return;
  }

  const { course, lessons, sections } = DATA;

  const qs = (selector, root = document) => root.querySelector(selector);
  const qsa = (selector, root = document) => Array.from(root.querySelectorAll(selector));

  const pad = (number) => String(number).padStart(2, "0");

  const esc = (value) =>
    String(value == null ? "" : value).replace(/[&<>"']/g, (character) => {
      const entities = {
        "&": "&amp;",
        "<": "&lt;",
        ">": "&gt;",
        '"': "&quot;",
        "'": "&#39;"
      };
      return entities[character];
    });

  const STATUS = {
    todo: { label: "待补充", className: "todo" },
    doing: { label: "记录中", className: "doing" },
    done: { label: "已完成", className: "done" }
  };

  const ICONS = {
    user: '<path d="M20 21v-2a4 4 0 0 0-4-4H8a4 4 0 0 0-4 4v2"/><circle cx="12" cy="7" r="4"/>',
    compass:
      '<circle cx="12" cy="12" r="9"/><path d="m16 8-2.4 5.6L8 16l2.4-5.6L16 8z"/>',
    git:
      '<circle cx="6" cy="6" r="2.5"/><circle cx="6" cy="18" r="2.5"/><circle cx="18" cy="8" r="2.5"/><path d="M6 8.5v7M18 10.5c0 3.5-3 4.5-6 4.5H8.5"/>',
    cube:
      '<path d="M21 16V8a2 2 0 0 0-1-1.73l-7-4a2 2 0 0 0-2 0l-7 4A2 2 0 0 0 3 8v8a2 2 0 0 0 1 1.73l7 4a2 2 0 0 0 2 0l7-4A2 2 0 0 0 21 16z"/><path d="m3.3 7 8.7 5 8.7-5M12 22V12"/>',
    printer:
      '<path d="M6 9V3h12v6"/><path d="M6 18H4a2 2 0 0 1-2-2v-5a2 2 0 0 1 2-2h16a2 2 0 0 1 2 2v5a2 2 0 0 1-2 2h-2"/><rect x="6" y="14" width="12" height="7" rx="1"/>',
    tool:
      '<path d="M14.7 6.3a1 1 0 0 0 0 1.4l1.6 1.6a1 1 0 0 0 1.4 0l3.77-3.77a6 6 0 0 1-7.94 7.94l-6.91 6.91a2.12 2.12 0 0 1-3-3l6.91-6.91a6 6 0 0 1 7.94-7.94l-3.76 3.76z"/>',
    cpu:
      '<rect x="5" y="5" width="14" height="14" rx="2"/><rect x="9" y="9" width="6" height="6" rx="1"/><path d="M9 2v3M15 2v3M9 19v3M15 19v3M2 9h3M2 15h3M19 9h3M19 15h3"/>',
    flag:
      '<path d="M4 15s1-1 4-1 5 2 8 2 4-1 4-1V3s-1 1-4 1-5-2-8-2-4 1-4 1z"/><path d="M4 22v-7"/>',
    circuit:
      '<rect x="7" y="7" width="10" height="10" rx="2"/><path d="M12 2v5M12 17v5M2 12h5M17 12h5"/><circle cx="12" cy="12" r="2"/>',
    scissors:
      '<circle cx="6" cy="6" r="3"/><circle cx="6" cy="18" r="3"/><path d="M20 4 8.1 15.9M14.5 14.5 20 20M8.1 8.1 12 12"/>',
    bulb:
      '<path d="M9 18h6M10 22h4"/><path d="M12 2a7 7 0 0 0-4 12.7c.6.5 1 1.2 1 2.3h6c0-1.1.4-1.8 1-2.3A7 7 0 0 0 12 2z"/>',
    rocket:
      '<path d="M4.5 16.5c-1.5 1.3-2 5-2 5s3.7-.5 5-2c.7-.8.7-2 0-2.8-.8-.7-2-.7-2.8 0z"/><path d="m12 15-3-3a22 22 0 0 1 2-3.9A12.9 12.9 0 0 1 22 2a12.9 12.9 0 0 1-6.1 11 22 22 0 0 1-3.9 2z"/><path d="M9 12H4s.5-2.8 2-4 5 0 5 0M12 15v5s2.8-.5 4-2 0-5 0-5"/>',
    note:
      '<path d="M14 2H6a2 2 0 0 0-2 2v16a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2V8z"/><path d="M14 2v6h6M8 13h8M8 17h5"/>',
    help:
      '<circle cx="12" cy="12" r="9"/><path d="M9.1 9a3 3 0 0 1 5.8 1c0 2-3 2.2-3 4M12 17h.01"/>',
    folder:
      '<path d="M22 19a2 2 0 0 1-2 2H4a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2h5l2 3h9a2 2 0 0 1 2 2z"/>',
    image:
      '<rect x="3" y="3" width="18" height="18" rx="2"/><circle cx="8.5" cy="8.5" r="1.5"/><path d="m21 15-5-5L5 21"/>',
    video: '<rect x="2" y="5" width="14" height="14" rx="2"/><path d="m16 10 6-3v10l-6-3z"/>',
    file:
      '<path d="M14 2H6a2 2 0 0 0-2 2v16a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2V8z"/><path d="M14 2v6h6"/>',
    chevron: '<path d="m6 9 6 6 6-6"/>',
    arrow: '<path d="M5 12h14M13 6l6 6-6 6"/>',
    arrowLeft: '<path d="M19 12H5M11 18l-6-6 6-6"/>',
    spark:
      '<path d="M12 3v3M12 18v3M3 12h3M18 12h3M5.6 5.6l2.1 2.1M16.3 16.3l2.1 2.1M18.4 5.6l-2.1 2.1M7.7 16.3l-2.1 2.1"/><circle cx="12" cy="12" r="3"/>',
    list: '<path d="M8 6h13M8 12h13M8 18h13M3 6h.01M3 12h.01M3 18h.01"/>',
    grid:
      '<rect x="3" y="3" width="7" height="7" rx="1.6"/><rect x="14" y="3" width="7" height="7" rx="1.6"/><rect x="3" y="14" width="7" height="7" rx="1.6"/><rect x="14" y="14" width="7" height="7" rx="1.6"/>'
  };

  const icon = (name, className = "") =>
    `<svg class="icon ${className}" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">${ICONS[name] || ICONS.spark}</svg>`;

  const searchText = (item) =>
    [
      item.title,
      item.en,
      item.summary,
      item.lead,
      item.desc,
      ...(item.tags || []),
      ...(item.notes || []),
      ...(item.questions || []),
      ...(item.materials || []),
      ...(item.slots || []),
      ...(item.media || []).map((media) => media.caption || "")
    ]
      .filter(Boolean)
      .join(" ")
      .toLowerCase();

  function mediaMarkup(items, base = "") {
    const list = Array.isArray(items) ? items : [];

    const resolve = (value) => {
      const src = String(value || "");
      if (/^(?:https?:)?\/\//.test(src) || /^(?:data:|file:|\/)/.test(src)) return src;
      return base + src;
    };

    if (!list.length) {
      return `
        <div class="media">
          <div class="media__tile">${icon("image")}<span>图片位</span><em>待补充</em></div>
          <div class="media__tile">${icon("video")}<span>视频位</span><em>待补充</em></div>
          <div class="media__tile">${icon("file")}<span>文件位</span><em>待补充</em></div>
        </div>
      `;
    }

    const stacked = list.some(
      (media) => media.type === "model" || (media.type === "image" && media.fit === "contain")
    );

    return `
      <div class="media media--filled${stacked ? " media--stack" : ""}">
        ${list
          .map((media) => {
            const src = resolve(media.src);

            if (media.type === "model") {
              const caption = media.caption || "3D 模型";
              return `
                <figure class="media__item media__item--model">
                  <div class="model-card">
                    <div class="model-stage" data-model="${esc(media.key || "")}" role="group" aria-label="${esc(caption)}，可拖动旋转查看">
                      <div class="model-stage__status">载入 3D 模型…</div>
                    </div>
                    <div class="model-toolbar">
                      <span class="model-hint">拖动旋转 · 滚轮 / 双指缩放</span>
                      <button class="model-reset" type="button" data-model-reset>重置视角</button>
                    </div>
                  </div>
                  <figcaption>
                    <span>${esc(caption)}</span>
                    <a class="model-download" href="${esc(src)}" download>STL ↓</a>
                  </figcaption>
                </figure>
              `;
            }

            if (media.type === "image") {
              const caption = media.caption || "课程图片";
              return `
                <figure class="media__item">
                  <button class="media__button" type="button" data-lightbox="${esc(src)}" data-caption="${esc(caption)}" aria-label="放大查看：${esc(caption)}">
                    <img src="${esc(src)}" alt="${esc(media.alt || caption)}" loading="lazy" data-fit="${esc(media.fit || "cover")}" data-orientation="${esc(media.orientation || "")}">
                  </button>
                  <figcaption>${esc(caption)}</figcaption>
                </figure>
              `;
            }

            if (media.type === "video") {
              return `
                <figure class="media__item">
                  <video src="${esc(src)}" controls playsinline preload="metadata" data-orientation="${esc(media.orientation || "")}"></video>
                  ${media.caption ? `<figcaption>${esc(media.caption)}</figcaption>` : ""}
                </figure>
              `;
            }

            const label = media.caption || String(media.src || "").split("/").pop() || "附件";
            return `
              <a class="media__item media__file" href="${esc(src)}" target="_blank" rel="noopener">
                ${icon("file")}<span>${esc(label)}</span>
              </a>
            `;
          })
          .join("")}
      </div>
    `;
  }

  function headerMarkup(root = "..") {
    const base = root.replace(/\/$/, "");

    return `
      <header class="site-header">
        <div class="container header__inner">
          <a class="brand" href="${base}/index.html" aria-label="从代码到实物，返回首页">
            <span class="brand__mark" aria-hidden="true">
              <svg viewBox="0 0 24 24" fill="none">
                <rect x="5" y="5" width="14" height="14" rx="3" stroke="currentColor" stroke-width="1.5"/>
                <rect x="9" y="9" width="6" height="6" rx="1.2" fill="currentColor"/>
                <path d="M9 2v2M15 2v2M9 20v2M15 20v2M2 9h2M2 15h2M20 9h2M20 15h2" stroke="currentColor" stroke-width="1.5" stroke-linecap="round"/>
              </svg>
            </span>
            <span class="brand__text">
              <b>代码到实物</b>
              <small>HTMLLOG · 2026</small>
            </span>
          </a>

          <nav class="nav" aria-label="主导航">
            <a href="${base}/index.html#log">课程日志</a>
            <a href="${base}/index.html#boards">板块目录</a>
            <a href="${base}/index.html#about">关于</a>
          </nav>

          <div class="header__actions">
            <span class="header__badge"><i aria-hidden="true"></i>本地</span>
            <button class="icon-btn theme-toggle" id="themeToggle" type="button" aria-label="切换深浅色模式">
              <svg class="icon icon--sun" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">
                <circle cx="12" cy="12" r="4"/><path d="M12 2v2M12 20v2M4.9 4.9l1.4 1.4M17.7 17.7l1.4 1.4M2 12h2M20 12h2M4.9 19.1l1.4-1.4M17.7 6.3l1.4-1.4"/>
              </svg>
              <svg class="icon icon--moon" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">
                <path d="M21 12.8A8.5 8.5 0 1 1 11.2 3a6.6 6.6 0 0 0 9.8 9.8z"/>
              </svg>
            </button>
          </div>
        </div>
      </header>
    `;
  }

  function footerMarkup() {
    return `
      <footer class="site-footer">
        <div class="container footer__inner">
          <span>从代码到实物 · HTMLLog 2026</span>
          <span class="footer__note"><i class="live-dot" aria-hidden="true"></i>本地预览 · 内容只保存在这台电脑</span>
        </div>
      </footer>
    `;
  }

  function applyTheme(theme, persist = true) {
    document.documentElement.dataset.theme = theme;

    if (persist) {
      try {
        localStorage.setItem("diy-log-theme", theme);
      } catch (error) {
        /* localStorage may be blocked for file:// in some browsers */
      }
    }

    const button = document.getElementById("themeToggle");
    if (button) {
      button.setAttribute("aria-label", theme === "dark" ? "切换到浅色模式" : "切换到深色模式");
    }
  }

  function bindTheme() {
    const button = document.getElementById("themeToggle");
    if (!button) return;

    const params = new URLSearchParams(window.location.search);
    const requested = params.get("theme");
    const current = document.documentElement.dataset.theme === "dark" ? "dark" : "light";

    applyTheme(requested === "dark" || requested === "light" ? requested : current, false);

    button.addEventListener("click", () => {
      applyTheme(document.documentElement.dataset.theme === "dark" ? "light" : "dark");
    });
  }

  function setupReveal(selector = ".reveal") {
    const nodes = qsa(selector);
    const reduceMotion = window.matchMedia("(prefers-reduced-motion: reduce)").matches;

    if (!("IntersectionObserver" in window) || reduceMotion) {
      nodes.forEach((node) => node.classList.add("is-in"));
      return;
    }

    const observer = new IntersectionObserver(
      (entries) => {
        entries.forEach((entry) => {
          if (!entry.isIntersecting) return;
          entry.target.classList.add("is-in");
          observer.unobserve(entry.target);
        });
      },
      { threshold: 0.05, rootMargin: "0px 0px -8% 0px" }
    );

    nodes.forEach((node) => observer.observe(node));
  }

  window.HTML_LOG = {
    DATA,
    course,
    lessons,
    sections,
    qs,
    qsa,
    pad,
    esc,
    STATUS,
    icon,
    searchText,
    mediaMarkup,
    headerMarkup,
    footerMarkup,
    applyTheme,
    bindTheme,
    setupReveal
  };
})();
