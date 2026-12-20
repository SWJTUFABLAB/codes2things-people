/* =========================================================
   从代码到实物 · HTMLLog — 独立详情页
   One shared renderer for all lesson / board pages.
   ========================================================= */
(function () {
  "use strict";

  const UI = window.HTML_LOG;

  if (!UI) {
    console.error("[HTMLLog] js/shared.js 没有正确加载。");
    return;
  }

  const { lessons, sections, qs, pad, esc, STATUS, icon, mediaMarkup, bindTheme } = UI;

  const body = document.body;
  const root = body.dataset.root || "..";
  const kind = body.dataset.kind === "board" ? "board" : "lesson";
  const id = body.dataset.id;
  const dataset = kind === "lesson" ? lessons : sections;
  const index = dataset.findIndex((item) => item.id === id);
  const item = index >= 0 ? dataset[index] : null;
  const mount = qs("#detailRoot");
  const isLesson = kind === "lesson";
  const pageLabel = isLesson ? "课程日志" : "板块目录";
  const backHref = `${root}/index.html#${isLesson ? "log" : "boards"}`;
  const baseTitle = "从代码到实物";

  // 板块目录暂时保留旧版，这里用映射维持“相关课程 / 相关板块”的链接。
  const LESSON_BOARDS = {
    "lesson-01": ["s01", "s02"],
    "lesson-02": ["s03"],
    "lesson-03": ["s04"],
    "lesson-04": [],
    "lesson-05": ["s05"],
    "lesson-06": ["s06"],
    "lesson-07": ["s06"],
    "lesson-08": ["s08"],
    "lesson-09": ["s07"],
    "lesson-10": ["s07"],
    "lesson-11": ["s07"]
  };

  const BOARD_LESSONS = {
    s01: "lesson-01",
    s02: "lesson-01",
    s03: "lesson-02",
    s04: "lesson-03",
    s05: "lesson-05",
    s06: "lesson-06",
    s07: "lesson-09",
    s08: "lesson-08"
  };

  function pageHref(entry) {
    return `${entry.id}.html`;
  }

  function statusMarkup(status) {
    const meta = STATUS[status] || STATUS.todo;
    return `<span class="detail-status detail-status--${meta.className}"><i aria-hidden="true"></i>${meta.label}</span>`;
  }

  function sideListMarkup() {
    return dataset
      .map((entry, entryIndex) => {
        const current = entryIndex === index;
        return `<a class="side-link${current ? " is-current" : ""}" href="${pageHref(entry)}"${
          current ? ' aria-current="page"' : ""
        }><i>${pad(entry.no)}</i><span>${esc(entry.title)}</span></a>`;
      })
      .join("");
  }

  function sideMarkup() {
    return `
      <aside class="detail-side" aria-label="${isLesson ? "课程导航" : "板块导航"}">
        <div class="detail-side__head">
          <span>${isLesson ? "课程导航" : "板块导航"}</span>
          <em>${dataset.length}</em>
        </div>
        <nav class="detail-side__list">${sideListMarkup()}</nav>
        <a class="detail-side__back" href="${backHref}">${icon("arrowLeft")}返回${pageLabel}</a>
      </aside>
    `;
  }

  function mobileNavMarkup() {
    return `
      <details class="detail-mobile-nav">
        <summary>
          <span>${isLesson ? "课程导航" : "板块导航"} <b>${dataset.length}</b></span>
          <span>展开</span>
        </summary>
        <div class="detail-side__list">${sideListMarkup()}</div>
      </details>
    `;
  }

  function crumbsMarkup() {
    const currentLabel = isLesson ? `第 ${pad(item.no)} 课` : `${pad(item.no)} · ${item.title}`;

    return `
      <nav class="crumbs" aria-label="面包屑">
        <a href="${root}/index.html">首页</a>
        <span aria-hidden="true">/</span>
        <a href="${backHref}">${pageLabel}</a>
        <span aria-hidden="true">/</span>
        <span aria-current="page">${esc(currentLabel)}</span>
      </nav>
    `;
  }

  function tagsMarkup(tags) {
    if (!Array.isArray(tags) || !tags.length) return "";
    return `<div class="tags detail-tags">${tags
      .map((tag) => `<span class="tag">${esc(tag)}</span>`)
      .join("")}</div>`;
  }

  function heroMarkup() {
    const status = isLesson ? statusMarkup(item.status) : "";
    const tagList = isLesson ? tagsMarkup(item.tags) : "";
    const milestone = item.milestone ? '<span class="detail-flag">里程碑</span>' : "";
    const heroTitle = isLesson ? `第 ${item.no} 课 · ${item.title}` : item.title;
    const sectionNotes = Array.isArray(item.notes) ? item.notes.length : 0;

    const meta = isLesson
      ? [
          item.date ? esc(item.date) : "日期待补充",
          `${recordCount().total} 条记录`,
          ...(item.hideMedia ? [] : [`${mediaCount()} 个素材`])
        ]
      : [
          `${item.slots.length} 个内容位`,
          `${sectionNotes} 段内容`,
          ...(item.hideMedia ? [] : [`${mediaCount()} 个素材`])
        ];

    return `
      <header class="detail-hero">
        <div class="detail-hero__top">
          <p class="detail-kicker">${isLesson ? `CLASS ${pad(item.no)} / COURSE LOG` : `BOARD ${pad(item.no)} / BOARD INDEX`}</p>
          <div class="detail-hero__badges">${milestone}${status}</div>
        </div>
        <h1>${esc(heroTitle)}</h1>
        <p class="detail-lead">${esc(isLesson ? item.summary : item.lead)}</p>
        <div class="detail-meta">${meta.map((value) => `<span>${value}</span>`).join("")}</div>
        ${tagList}
        <span class="detail-hero__num" aria-hidden="true">${pad(item.no)}</span>
      </header>
    `;
  }

  function recordCount() {
    const notes = Array.isArray(item.notes) ? item.notes.length : 0;
    const questions = Array.isArray(item.questions) ? item.questions.length : 0;
    const materials = Array.isArray(item.materials) ? item.materials.length : 0;
    return { notes, questions, materials, total: notes + questions + materials };
  }

  function mediaCount() {
    return Array.isArray(item.media) ? item.media.length : 0;
  }

  function linkify(value) {
    return esc(value).replace(
      /https?:\/\/[^\s<]+/g,
      (url) => `<a href="${url}" target="_blank" rel="noopener">${url}</a>`
    );
  }

  function materialMarkup(value) {
    const match = String(value).match(/^(.*?)[：:]\s*((?:https?:\/\/|assets\/|\.\.?\/|\/)\S+)\s*$/);
    if (match) {
      const raw = match[2];
      const href = /^(?:https?:\/\/|\/|\.\.?\/)/.test(raw) ? raw : `${root}/${raw}`;
      return `<a href="${esc(href)}" target="_blank" rel="noopener">${esc(match[1])} ↗</a>`;
    }
    return linkify(value);
  }

  function proseMarkup(items) {
    return `<div class="record-prose">${items
      .map((paragraph) => `<p>${esc(paragraph)}</p>`)
      .join("")}</div>`;
  }

  function listMarkup(items, type = "text") {
    return `<ol class="record-list">${items
      .map((entry, entryIndex) => {
        const value = String(entry);
        const content = type === "materials" ? materialMarkup(value) : esc(value);
        return `<li><span class="record-list__no">${pad(entryIndex + 1)}</span><p>${content}</p></li>`;
      })
      .join("")}</ol>`;
  }

  function emptyMarkup(hint) {
    return `
      <div class="record-empty">
        <span class="record-empty__icon">${icon("spark")}</span>
        <div class="record-empty__text"><b>还没有内容</b><p>${esc(hint)}</p></div>
        <span class="record-empty__tag">待补充</span>
      </div>
    `;
  }

  function recordSection({ number, iconName, kicker, title, count, hint, items, type }) {
    const list = Array.isArray(items) ? items : [];
    const hasContent = list.length > 0;
    const body = hasContent
      ? type === "prose"
        ? proseMarkup(list)
        : listMarkup(list, type)
      : emptyMarkup(hint);

    return `
      <section class="record-section">
        <header class="record-head">
          <span class="record-head__icon">${icon(iconName)}</span>
          <div class="record-head__text">
            <p class="record-head__kicker">RECORD ${number} / ${kicker}</p>
            <h2>${title}</h2>
          </div>
          <span class="record-head__count">${count}</span>
        </header>
        <div class="record-body">${body}</div>
      </section>
    `;
  }

  function mediaSection(number, kicker, title) {
    const count = mediaCount();
    return `
      <section class="record-section record-section--media">
        <header class="record-head">
          <span class="record-head__icon">${icon("image")}</span>
          <div class="record-head__text">
            <p class="record-head__kicker">RECORD ${number} / ${kicker}</p>
            <h2>${title}</h2>
          </div>
          <span class="record-head__count">${count} 个</span>
        </header>
        <div class="record-body">${mediaMarkup(item.media, `${root}/`)}</div>
      </section>
    `;
  }

  function mediaTitle() {
    const list = Array.isArray(item.media) ? item.media : [];
    if (!list.length) return "图片 / 视频";

    const types = new Set(list.map((media) => media.type));
    if (types.has("model")) {
      const hasOther = types.has("image") || types.has("video") || types.has("file");
      return hasOther ? "3D 模型 / 素材" : "3D 模型";
    }
    if (types.has("image") && types.has("video")) return "图片 / 视频";
    if (types.has("image")) return "图片";
    if (types.has("video")) return "视频";
    return "资料文件";
  }

  function bomSection(number) {
    const rows = Array.isArray(item.bom) ? item.bom : [];

    return `
      <section class="record-section">
        <header class="record-head">
          <span class="record-head__icon">${icon("list")}</span>
          <div class="record-head__text">
            <p class="record-head__kicker">RECORD ${number} / BOM</p>
            <h2>物料清单</h2>
          </div>
          <span class="record-head__count">${rows.length} 项</span>
        </header>
        <div class="record-body">
          <div class="bom-wrap">
            <table class="bom-table">
              <thead>
                <tr><th>序号</th><th>名称</th><th>型号</th><th>数量</th></tr>
              </thead>
              <tbody>
                ${rows
                  .map(
                    (row, rowIndex) => `
                      <tr>
                        <td>${rowIndex + 1}</td>
                        <td>${esc(row.name)}</td>
                        <td>${esc(row.model || "—")}</td>
                        <td>${esc(row.qty || "—")}</td>
                      </tr>
                    `
                  )
                  .join("")}
              </tbody>
            </table>
          </div>
        </div>
      </section>
    `;
  }

  function codeSection(number = "00") {
    const library = window.LESSON_CODE || {};
    const codes = (Array.isArray(item.code) ? item.code : [])
      .map((key) => library[key])
      .filter(Boolean);

    if (!codes.length) return "";

    return `
      <section class="record-section record-section--code">
        <header class="record-head">
          <span class="record-head__icon">${icon("cpu")}</span>
          <div class="record-head__text">
            <p class="record-head__kicker">RECORD ${number} / CODE</p>
            <h2>代码初调</h2>
          </div>
          <span class="record-head__count">${codes.length} 个文件</span>
        </header>
        <div class="record-body">
          <p class="code-note">每个代码块默认显示前 10 行，点右上角按钮展开完整代码，不用再打开 Word 文档。</p>
          <div class="code-stack">
            ${codes
              .map((code) => {
                const text = String(code.code || "").replace(/\r\n/g, "\n");
                const lineCount = text ? text.split("\n").length : 0;
                return `
                  <article class="code-card" data-code-card>
                    <header class="code-card__head">
                      <div class="code-card__title">
                        <span class="code-card__lang">${esc(code.lang || "C")}</span>
                        <h3>${esc(code.title || "代码")}</h3>
                        <span class="code-card__file">${esc(code.file || "")}${lineCount ? ` · ${lineCount} 行` : ""}</span>
                      </div>
                      <button class="code-toggle" type="button" data-code-toggle aria-expanded="false">展开完整代码</button>
                    </header>
                    <pre class="code-card__pre"><code>${esc(text)}</code></pre>
                  </article>
                `;
              })
              .join("")}
          </div>
        </div>
      </section>
    `;
  }

  function devMapSection(number = "00") {
    const map = item.devmap || {};
    const branches = Array.isArray(map.branches) ? map.branches : [];
    const chips = Array.isArray(map.chips) ? map.chips : [];

    return `
      <section class="record-section record-section--map">
        <header class="record-head">
          <span class="record-head__icon">${icon("grid")}</span>
          <div class="record-head__text">
            <p class="record-head__kicker">RECORD ${number} / DEV MAP</p>
            <h2>开发历程</h2>
          </div>
          <span class="record-head__count">${branches.length} 个节点</span>
        </header>
        <div class="record-body">
          <div class="devmap">
            <div class="devmap__root">
              <span class="devmap__kicker">${esc(map.kicker || "MIDTERM PROJECT")}</span>
              <h3>${esc(map.title || "项目")}</h3>
              <p>${esc(map.summary || "")}</p>
              <div class="devmap__chips">
                ${chips.map((chip) => `<span>${esc(chip)}</span>`).join("")}
              </div>
            </div>
            <div class="devmap__branches">
              ${branches
                .map(
                  (branch) => `
                    <article class="devmap__branch">
                      <span class="devmap__no">${esc(branch.no || "")}</span>
                      <div>
                        <h3>${esc(branch.title || "")}</h3>
                        <ul>
                          ${(Array.isArray(branch.points) ? branch.points : [])
                            .map((point) => `<li>${esc(point)}</li>`)
                            .join("")}
                        </ul>
                      </div>
                    </article>
                  `
                )
                .join("")}
            </div>
          </div>
        </div>
      </section>
    `;
  }

  function lessonContent() {
    const counts = recordCount();

    const sections = [
      recordSection({
        number: "01",
        iconName: "note",
        kicker: "NOTES",
        title: "课程笔记",
        count: `${counts.notes} 段`,
        hint: "课堂要点、老师举的例子、我自己的理解。",
        items: item.notes,
        type: "prose"
      }),
      recordSection({
        number: "02",
        iconName: "help",
        kicker: "PROBLEMS",
        title: "问题与解决",
        count: `${counts.questions} 段`,
        hint: "踩过的坑、排查过程、最后怎么解决。",
        items: item.questions,
        type: "prose"
      }),
      recordSection({
        number: "03",
        iconName: "folder",
        kicker: "MATERIALS",
        title: "资料与产出",
        count: `${counts.materials} 条`,
        hint: "课件、参考链接、代码、成品文件。",
        items: item.materials,
        type: "materials"
      })
    ];

    if (item.code) {
      sections.unshift(codeSection());
    }

    if (item.devmap) {
      sections.unshift(devMapSection());
    }

    let nextNumber = 4;

    if (Array.isArray(item.bom) && item.bom.length) {
      sections.push(bomSection(pad(nextNumber)));
      nextNumber += 1;
    }

    if (!item.hideMedia) {
      sections.push(mediaSection(pad(nextNumber), "EVIDENCE", mediaTitle()));
    }

    return sections.join("");
  }

  function boardContent() {
    const hasNotes = Array.isArray(item.notes) && item.notes.length > 0;

    const skeleton = `
      <section class="record-section">
        <header class="record-head">
          <span class="record-head__icon">${icon("list")}</span>
          <div class="record-head__text">
            <p class="record-head__kicker">BOARD STRUCTURE</p>
            <h2>内容骨架</h2>
          </div>
          <span class="record-head__count">${item.slots.length} 个</span>
        </header>
        <div class="record-body">
          <div class="skeleton">
            ${item.slots
              .map(
                (slot, slotIndex) => `
                <div class="skeleton__row">
                  <span class="skeleton__no">${pad(slotIndex + 1)}</span>
                  <span class="skeleton__name">${esc(slot)}</span>
                  <span class="skeleton__tag">待补充</span>
                </div>
              `
              )
              .join("")}
          </div>
          <p class="record-caption">${esc(item.desc || item.lead)}</p>
        </div>
      </section>
    `;

    const content = hasNotes
      ? recordSection({
          number: "01",
          iconName: "note",
          kicker: "BOARD NOTES",
          title: "板块内容",
          count: `${item.notes.length} 段`,
          hint: "这一板块的整理内容。",
          items: item.notes,
          type: "prose"
        })
      : skeleton;

    const prefix = `${item.devmap ? devMapSection("M") : ""}${item.code ? codeSection("C") : ""}`;

    return item.hideMedia
      ? `${prefix}${content}`
      : `${prefix}${content}${mediaSection("02", "EVIDENCE", "素材位")}`;
  }

  function relatedMarkup() {
    if (isLesson) {
      const related = (LESSON_BOARDS[item.id] || [])
        .map((sectionId) => sections.find((entry) => entry.id === sectionId))
        .filter(Boolean);

      return related
        .map(
          (section) => `
            <a class="detail-related" href="${root}/${section.id}.html">
              <span class="detail-related__kicker">RELATED / BOARD ${pad(section.no)}</span>
              <b>打开相关板块：${esc(section.title)}</b>
              <span class="detail-related__arrow">${icon("arrow")}</span>
            </a>
          `
        )
        .join("");
    }

    const relatedLessonIds = Array.isArray(item.relatedLessonIds)
      ? item.relatedLessonIds
      : BOARD_LESSONS[item.id]
        ? [BOARD_LESSONS[item.id]]
        : [];
    const relatedLessons = relatedLessonIds
      .map((lessonId) => lessons.find((entry) => entry.id === lessonId))
      .filter(Boolean);

    return relatedLessons
      .map(
        (lesson) => `
          <a class="detail-related" href="${root}/${lesson.id}.html">
            <span class="detail-related__kicker">RELATED / LESSON ${pad(lesson.no)}</span>
            <b>去看相关课程：第 ${lesson.no} 课 · ${esc(lesson.title)}</b>
            <span class="detail-related__arrow">${icon("arrow")}</span>
          </a>
        `
      )
      .join("");
  }

  function emptyNoteMarkup() {
    const sectionNotes = Array.isArray(item.notes) ? item.notes.length : 0;
    const empty = isLesson
      ? recordCount().total === 0 && mediaCount() === 0
      : mediaCount() === 0 && sectionNotes === 0;

    if (!empty) return "";

    return `
      <div class="detail-note">
        ${icon("spark")}
        <p><b>这一页还在等素材。</b>把课堂笔记、照片和问题发给我，我来补进来；也可以直接编辑 <code>js/data.js</code>。</p>
      </div>
    `;
  }

  function pagerMarkup() {
    const previous = dataset[index - 1];
    const next = dataset[index + 1];
    const previousLabel = isLesson ? "上一课" : "上一板块";
    const nextLabel = isLesson ? "下一课" : "下一板块";

    return `
      <nav class="detail-pager" aria-label="${isLesson ? "课程翻页" : "板块翻页"}">
        ${
          previous
            ? `<a class="pager-card" href="${pageHref(previous)}"><span>← ${previousLabel}</span><b>${esc(
                previous.title
              )}</b></a>`
            : `<span class="pager-card is-disabled"><span>← ${previousLabel}</span><b>已经是第一${isLesson ? "课" : "个板块"}</b></span>`
        }
        ${
          next
            ? `<a class="pager-card pager-card--next" href="${pageHref(next)}"><span>${nextLabel} →</span><b>${esc(
                next.title
              )}</b></a>`
            : `<span class="pager-card pager-card--next is-disabled"><span>${nextLabel} →</span><b>已经是最后一${isLesson ? "课" : "个板块"}</b></span>`
        }
      </nav>
    `;
  }

  function pageMarkup() {
    return `
      ${crumbsMarkup()}
      ${heroMarkup()}
      <div class="detail-shell">
        ${sideMarkup()}
        <article class="detail-main">
          ${mobileNavMarkup()}
          ${isLesson ? lessonContent() : boardContent()}
          ${emptyNoteMarkup()}
          ${relatedMarkup()}
          ${pagerMarkup()}
          <a class="detail-back" href="${backHref}">${icon("arrowLeft")}返回${pageLabel}</a>
        </article>
      </div>
    `;
  }

  function notFoundMarkup() {
    return `
      <div class="detail-error">
        <p class="detail-kicker">404 / NOT FOUND</p>
        <h1>没有找到这一页</h1>
        <p>这个地址对应的课程或板块不存在。回到目录重新选一个吧。</p>
        <a class="btn btn--primary" href="${root}/index.html">返回首页</a>
      </div>
    `;
  }

  function injectLightbox() {
    if (qs("#lightbox")) return;

    document.body.insertAdjacentHTML(
      "beforeend",
      `
        <div class="lightbox" id="lightbox" hidden role="dialog" aria-modal="true" aria-label="图片预览">
          <button class="lightbox__close" type="button" data-lightbox-close aria-label="关闭图片预览">
            <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" aria-hidden="true"><path d="M6 6l12 12M18 6 6 18"/></svg>
          </button>
          <figure>
            <img id="lightboxImg" alt="">
            <figcaption id="lightboxCaption"></figcaption>
          </figure>
        </div>
      `
    );
  }

  function bindLightbox() {
    const lightbox = qs("#lightbox");
    const image = qs("#lightboxImg");
    const caption = qs("#lightboxCaption");
    let restoreFocus = null;

    function open(src, text) {
      restoreFocus = document.activeElement;
      image.src = src;
      image.alt = text || "课程图片";
      caption.textContent = text || "";
      lightbox.hidden = false;
      document.body.classList.add("is-locked");
      const closeButton = qs("[data-lightbox-close]", lightbox);
      if (closeButton) closeButton.focus();
    }

    function close() {
      if (lightbox.hidden) return;
      lightbox.hidden = true;
      image.removeAttribute("src");
      image.alt = "";
      caption.textContent = "";
      document.body.classList.remove("is-locked");
      if (restoreFocus && typeof restoreFocus.focus === "function") {
        restoreFocus.focus({ preventScroll: true });
      }
      restoreFocus = null;
    }

    document.addEventListener("click", (event) => {
      const trigger = event.target.closest("[data-lightbox]");
      if (trigger) {
        open(trigger.dataset.lightbox, trigger.dataset.caption || "");
        return;
      }

      if (event.target.closest("[data-lightbox-close]")) {
        close();
        return;
      }

      if (event.target === lightbox) close();
    });

    document.addEventListener("keydown", (event) => {
      if (!lightbox.hidden && event.key === "Escape") close();
    });
  }

  function bindMobileNav() {
    const nav = qs(".detail-mobile-nav");
    if (!nav) return;

    const hint = nav.querySelector("summary span:last-child");
    nav.addEventListener("toggle", () => {
      if (hint) hint.textContent = nav.open ? "收起" : "展开";
    });

    nav.addEventListener("click", (event) => {
      if (event.target.closest("a")) nav.open = false;
    });
  }

  function bindCodeToggles() {
    document.querySelectorAll("[data-code-toggle]").forEach((button) => {
      button.addEventListener("click", () => {
        const card = button.closest("[data-code-card]");
        if (!card) return;
        const open = card.classList.toggle("is-open");
        button.textContent = open ? "收起代码" : "展开完整代码";
        button.setAttribute("aria-expanded", String(open));
      });
    });
  }

  function render() {
    bindTheme();

    if (!item) {
      document.title = `没有找到这一页｜${baseTitle}`;
      mount.innerHTML = notFoundMarkup();
      return;
    }

    document.title = isLesson
      ? `第 ${pad(item.no)} 课 · ${item.title}｜${baseTitle}`
      : `${pad(item.no)} ${item.title}｜板块目录｜${baseTitle}`;

    const meta = document.querySelector('meta[name="description"]');
    if (meta) meta.content = isLesson ? item.summary : item.desc || item.lead;

    mount.innerHTML = pageMarkup();
    bindMobileNav();
    injectLightbox();
    bindLightbox();
    bindCodeToggles();
  }

  render();
})();
