/* =========================================================
   从代码到实物 · HTMLLog — 首页
   Cards and the table of contents link to real subpages.
   ========================================================= */
(function () {
  "use strict";

  const {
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
    bindTheme,
    setupReveal
  } = window.HTML_LOG || {};

  if (!window.HTML_LOG) {
    console.error("[HTMLLog] js/shared.js 没有正确加载。");
    return;
  }

  const state = { query: "", filter: "all" };

  /* ---------- Table of contents ---------- */

  function lessonTocLink(lesson) {
    const shortDate = lesson.date ? lesson.date.slice(5) : "";
    return `<a class="toc__link" href="${lesson.id}.html"><i>${pad(lesson.no)}</i><span>${esc(
      lesson.title
    )}</span>${shortDate ? `<em class="toc__date">${shortDate}</em>` : ""}</a>`;
  }

  function sectionTocLink(section) {
    return `<a class="toc__link" href="${section.id}.html"><i>${pad(section.no)}</i><span>${esc(
      section.title
    )}</span></a>`;
  }

  function renderToc() {
    const desktop = qs("#tocDesktop");
    if (desktop) {
      desktop.innerHTML = `
        <div class="toc__head"><b>目录</b><span>CONTENTS</span></div>
        <a class="toc__part" href="#log"><i>01</i>课程日志</a>
        <div class="toc__list">${lessons.map(lessonTocLink).join("")}</div>
        <a class="toc__part" href="#boards"><i>02</i>板块目录</a>
        <div class="toc__list">${sections.map(sectionTocLink).join("")}</div>
        <div class="toc__foot"><span class="live-dot" aria-hidden="true"></span>本地预览 · 无需部署</div>
      `;
    }

    const mobile = qs("#tocMobile");
    if (mobile) {
      mobile.innerHTML = `
        <summary>
          <span>目录 <b>${lessons.length + sections.length}</b></span>
          <span class="toc-mobile__hint">展开目录</span>
        </summary>
        <div class="toc-mobile__body">
          <div class="toc-mobile__group">01 / 课程日志</div>
          ${lessons.map(lessonTocLink).join("")}
          <div class="toc-mobile__group">02 / 板块目录</div>
          ${sections.map(sectionTocLink).join("")}
        </div>
      `;
    }
  }

  /* ---------- Course log cards ---------- */

  function lessonMarkup(lesson, index) {
    const status = STATUS[lesson.status] || STATUS.todo;
    const href = `${lesson.id}.html`;

    return `
      <a class="lesson reveal${lesson.milestone ? " lesson--milestone" : ""}" id="${lesson.id}" href="${href}"
         data-status="${esc(lesson.status)}" data-search="${esc(searchText(lesson))}" style="--i:${index}"
         aria-label="打开第 ${pad(lesson.no)} 课：${esc(lesson.title)}">
        <div class="lesson__rail" aria-hidden="true"><span class="lesson__num">${pad(lesson.no)}</span></div>

        <div class="lesson__card">
          <div class="lesson__top">
            <span class="lesson__class">CLASS ${pad(lesson.no)}</span>
            <span class="lesson__date">${lesson.date ? esc(lesson.date) : "日期待补充"}</span>
            ${lesson.milestone ? '<span class="badge badge--flag">里程碑</span>' : ""}
            <span class="badge badge--${status.className}">${status.label}</span>
          </div>

          <h3 class="lesson__title">第 ${lesson.no} 课 · ${esc(lesson.title)}</h3>
          <p class="lesson__summary">${esc(lesson.summary)}</p>

          <div class="lesson__bottom">
            <div class="tags">${(lesson.tags || [])
              .map((tag) => `<span class="tag">${esc(tag)}</span>`)
              .join("")}</div>
            <span class="lesson__go">查看记录 ${icon("arrow")}</span>
          </div>
        </div>
      </a>
    `;
  }

  function renderLessons() {
    qs("#lessonList").innerHTML = lessons.map(lessonMarkup).join("");
  }

  /* ---------- Board cards ---------- */

  function boardMarkup(section, index) {
    const href = `${section.id}.html`;
    const noteCount = Array.isArray(section.notes) ? section.notes.length : 0;
    const recordLabel = noteCount ? `${noteCount} 段内容` : "0 条记录";

    return `
      <a class="board reveal${section.milestone ? " board--milestone" : ""}" href="${href}"
         data-search="${esc(searchText(section))}" style="--i:${index}"
         aria-label="打开板块：${esc(section.title)}">
        <span class="board__top">
          <span class="board__icon">${icon(section.icon)}</span>
          <span class="board__no">${pad(section.no)}</span>
        </span>
        <span class="board__title">${esc(section.title)}</span>
        <span class="board__desc">${esc(section.lead)}</span>
        <span class="board__foot">
          <span>${recordLabel} · ${section.slots.length} 个内容位</span>
          <span class="board__arrow">${icon("arrow")}</span>
        </span>
      </a>
    `;
  }

  function renderBoards() {
    qs("#boardGrid").innerHTML = sections.map(boardMarkup).join("");
  }

  /* ---------- Stats and profile ---------- */

  function renderMeta() {
    const done = lessons.filter((lesson) => lesson.status === "done").length;

    qsa("[data-stat]").forEach((element) => {
      const key = element.dataset.stat;
      if (key === "lessons") element.textContent = lessons.length;
      if (key === "sections") element.textContent = sections.length;
      if (key === "done") element.textContent = done;
    });

    qsa("[data-count]").forEach((element) => {
      const key = element.dataset.count;
      if (key === "all") element.textContent = lessons.length;
      else element.textContent = lessons.filter((lesson) => lesson.status === key).length;
    });

    const heroMeta = qs("#heroMeta");
    if (heroMeta) {
      heroMeta.textContent = `HTMLLOG · ${course.term || "2026 秋"} · ${course.cohort || ""}`;
    }

    qsa("[data-cohort]").forEach((element) => {
      element.textContent = course.cohort || "待填写";
    });

    qsa("[data-term]").forEach((element) => {
      element.textContent = course.term || "2026 秋";
    });

    qsa("[data-schedule]").forEach((element) => {
      element.textContent = course.schedule || "每周三下午";
    });

    const name = qs("#studentName");
    const id = qs("#studentId");

    if (name) {
      const value = course.studentName || "待填写";
      name.textContent = value;
      name.classList.toggle("is-pending", value.includes("待填写") || !course.studentName);
    }

    if (id) {
      const value = course.studentId || "待填写";
      id.textContent = value;
      id.classList.toggle("is-pending", value.includes("待填写") || !course.studentId);
    }

    const repo = qs("#repoLink");
    if (repo) {
      if (course.repo) {
        repo.innerHTML = `<a href="${esc(course.repo)}" target="_blank" rel="noopener">${esc(
          course.repo.replace(/^https?:\/\//, "")
        )}</a>`;
        repo.classList.remove("is-pending");
      } else {
        repo.textContent = "待补充";
        repo.classList.add("is-pending");
      }
    }
  }

  /* ---------- Search and status filter ---------- */

  function visibleCounts() {
    const lessonNodes = qsa(".lesson");
    const boardNodes = qsa(".board");

    return {
      visibleLessons: lessonNodes.filter((node) => !node.classList.contains("is-hidden")).length,
      visibleBoards: boardNodes.filter((node) => !node.classList.contains("is-hidden")).length,
      totalLessons: lessonNodes.length,
      totalBoards: boardNodes.length
    };
  }

  function applyFilters() {
    const query = state.query;

    qsa(".lesson").forEach((node) => {
      const matchesStatus = state.filter === "all" || node.dataset.status === state.filter;
      const matchesQuery = !query || node.dataset.search.includes(query);
      node.classList.toggle("is-hidden", !(matchesStatus && matchesQuery));
    });

    qsa(".board").forEach((node) => {
      const matchesQuery = !query || node.dataset.search.includes(query);
      node.classList.toggle("is-hidden", !matchesQuery);
    });

    const counts = visibleCounts();

    qs("#lessonEmpty").hidden = counts.visibleLessons !== 0;
    qs("#boardEmpty").hidden = counts.visibleBoards !== 0;

    const meta = qs("#searchMeta");
    if (query) {
      const total = counts.visibleLessons + counts.visibleBoards;
      meta.textContent = `找到 ${total} 个结果 · 课程 ${counts.visibleLessons} / 板块 ${counts.visibleBoards}`;
    } else {
      meta.textContent = `${counts.totalLessons} 节课 · ${counts.totalBoards} 个板块`;
    }

    if (state.filter !== "all" && counts.visibleLessons === 0 && !query) {
      qs("#lessonEmpty").querySelector("p").textContent = "这个状态下还没有记录。";
    } else {
      qs("#lessonEmpty").querySelector("p").textContent = "这个条件下还没有课程记录。";
    }
  }

  function setFilter(filter) {
    state.filter = filter;
    qsa("#statusFilters [data-filter]").forEach((button) => {
      const active = button.dataset.filter === filter;
      button.classList.toggle("is-active", active);
      button.setAttribute("aria-pressed", String(active));
    });
    applyFilters();
  }

  function clearAll() {
    state.query = "";
    const input = qs("#searchInput");
    if (input) input.value = "";
    setFilter("all");
  }

  function bindSearch() {
    const input = qs("#searchInput");

    input.addEventListener("input", () => {
      state.query = input.value.trim().toLowerCase();
      applyFilters();
    });

    input.addEventListener("keydown", (event) => {
      if (event.key === "Escape") {
        input.value = "";
        state.query = "";
        applyFilters();
        input.blur();
      }
    });

    document.addEventListener("keydown", (event) => {
      const tag = (document.activeElement && document.activeElement.tagName) || "";
      const typing = /INPUT|TEXTAREA|SELECT/.test(tag);

      if (event.key === "/" && !typing && !event.metaKey && !event.ctrlKey) {
        event.preventDefault();
        input.focus();
        input.select();
      }
    });

    qs("#statusFilters").addEventListener("click", (event) => {
      const button = event.target.closest("[data-filter]");
      if (button) setFilter(button.dataset.filter);
    });

    document.addEventListener("click", (event) => {
      const clearButton = event.target.closest("[data-clear-search]");
      if (clearButton) {
        clearAll();
        input.focus();
      }
    });
  }

  /* ---------- Mobile contents ---------- */

  function bindMobileToc() {
    const mobileToc = qs("#tocMobile");
    const hint = qs(".toc-mobile__hint", mobileToc);

    mobileToc.addEventListener("toggle", () => {
      if (hint) hint.textContent = mobileToc.open ? "收起目录" : "展开目录";
    });

    mobileToc.addEventListener("click", (event) => {
      if (event.target.closest("a")) mobileToc.open = false;
    });
  }

  function init() {
    document.documentElement.classList.add("js");

    renderToc();
    renderLessons();
    renderBoards();
    renderMeta();

    bindTheme();
    bindSearch();
    bindMobileToc();

    applyFilters();
    setupReveal();
  }

  init();
})();
