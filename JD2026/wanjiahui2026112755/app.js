/* =========================================================
   课程个人日志 · 交互脚本
   ========================================================= */
(function () {
  "use strict";

  var S = window.HTMLLOG || {};

  /* 1. 全站身份信息同步：任何带 data-site 的元素都会被替换 */
  Array.prototype.forEach.call(document.querySelectorAll("[data-site]"), function (el) {
    var key = el.getAttribute("data-site");
    if (Object.prototype.hasOwnProperty.call(S, key) && S[key] !== "" && S[key] != null) {
      el.textContent = S[key];
    }
  });

  /* 页脚补充班级信息（所有页面共用） */
  if (S.cls) {
    var footNameLine = document.querySelector(".foot-inner > span:first-child");
    if (footNameLine && !footNameLine.querySelector(".cls")) {
      var clsEl = document.createElement("span");
      clsEl.className = "cls";
      clsEl.textContent = " · " + S.cls;
      footNameLine.appendChild(clsEl);
    }
  }

  /* 页面标题模板：<body data-title="课程个人日志 · {name} · {badge}"> */
  if (document.body && document.body.getAttribute("data-title")) {
    document.title = document.body.getAttribute("data-title").replace(/\{(\w+)\}/g, function (m, k) {
      return Object.prototype.hasOwnProperty.call(S, k) ? S[k] : m;
    });
  }

  /* 页脚显示最后更新时间：写入 config.js 的 updated 即可 */
  if (S.updated) {
    var footInner = document.querySelector(".foot-inner");
    if (footInner && !footInner.querySelector(".updated")) {
      var updatedEl = document.createElement("span");
      updatedEl.className = "updated";
      updatedEl.textContent = "更新于 " + S.updated;
      footInner.appendChild(updatedEl);
    }
  }

  /* 2. 首页进度条：根据日志卡片 data-status 自动计算
        done = 已完成；collected = 已收录；todo = 待补充 */
  var logList = document.querySelector(".logs");
  if (logList) {
    var cards = Array.prototype.slice.call(logList.querySelectorAll(".log-card[data-status]"));
    var statusLabels = { done: "已完成 →", collected: "已收录", blank: "待填写", todo: "待补充", progress: "进行中" };

    cards.forEach(function (card) {
      var key = card.getAttribute("data-status");
      var badge = card.querySelector(".status");
      if (badge && statusLabels[key]) {
        badge.textContent = statusLabels[key];
      }
    });

    var done = cards.filter(function (c) { return c.getAttribute("data-status") === "done"; }).length;
    var total = cards.length;
    var fill = document.querySelector(".bar i");
    var text = document.querySelector(".progress .num");
    var bar = document.querySelector(".bar");

    if (fill) {
      fill.style.width = total ? (done / total * 100).toFixed(1) + "%" : "0%";
    }
    if (text) {
      text.textContent = done + " / " + total + " 已完成";
    }
    if (bar) {
      bar.setAttribute("role", "progressbar");
      bar.setAttribute("aria-label", "课程日志完成进度");
      bar.setAttribute("aria-valuemin", "0");
      bar.setAttribute("aria-valuemax", String(total));
      bar.setAttribute("aria-valuenow", String(done));
    }
  }

  /* 3. 进入视口时淡入 */
  var revealEls = Array.prototype.slice.call(document.querySelectorAll(".reveal"));
  var reduceMotion = window.matchMedia && window.matchMedia("(prefers-reduced-motion: reduce)").matches;

  if (!("IntersectionObserver" in window) || reduceMotion) {
    revealEls.forEach(function (el) { el.classList.add("in"); });
    return;
  }

  var io = new IntersectionObserver(function (entries) {
    entries.forEach(function (entry) {
      if (entry.isIntersecting) {
        entry.target.classList.add("in");
        io.unobserve(entry.target);
      }
    });
  }, { threshold: 0.08, rootMargin: "0px 0px -36px 0px" });

  revealEls.forEach(function (el) { io.observe(el); });
})();
