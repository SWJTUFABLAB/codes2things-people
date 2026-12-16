/* 课件模式：目录树 + 单页幻灯片 + 键盘翻页 */
(function () {
  "use strict";

  var D = window.HTMLOG_DATA;
  if (!D) return;

  var seq = [];
  D.chapters.forEach(function (ch, ci) {
    ch.slides.forEach(function (s, si) { seq.push({ ci: ci, si: si }); });
  });
  var total = seq.length;

  var tree = document.getElementById("tree");
  var slideEl = document.getElementById("slide");
  var curNo = document.getElementById("curNo");
  var totalNo = document.getElementById("totalNo");
  var prevBtn = document.getElementById("prevBtn");
  var nextBtn = document.getElementById("nextBtn");
  var bar = document.getElementById("bar");
  var chapterLink = document.getElementById("chapterLink");
  var menuBtn = document.getElementById("menuBtn");
  var scrim = document.getElementById("scrim");
  var sideCount = document.getElementById("sideCount");

  if (sideCount) sideCount.textContent = total + " 页";

  function esc(s) {
    return String(s).replace(/[&<>"]/g, function (c) {
      return { "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;" }[c];
    });
  }

  /* ---------- 生成目录树 ---------- */
  var chapEls = [], linkEls = [];
  D.chapters.forEach(function (ch, ci) {
    var wrap = document.createElement("div");
    wrap.className = "chap";

    var btn = document.createElement("button");
    btn.className = "chap-btn";
    btn.type = "button";
    btn.innerHTML = '<span class="num">' + esc(ch.no) + '</span>' +
                    '<span class="t">' + esc(ch.title) + '</span>' +
                    '<span class="caret">▶</span>';
    btn.addEventListener("click", function (e) {
      if (e.target.classList.contains("caret")) {
        wrap.classList.toggle("open");
        return;
      }
      goTo(findSeq(ci, 0));
    });

    var list = document.createElement("div");
    list.className = "slides";
    var links = ch.slides.map(function (s, si) {
      var a = document.createElement("a");
      a.href = "#" + ch.id + "/" + (si + 1);
      a.textContent = s.t;
      a.addEventListener("click", function () { closeDrawer(); });
      list.appendChild(a);
      return a;
    });

    wrap.appendChild(btn);
    wrap.appendChild(list);
    tree.appendChild(wrap);
    chapEls.push(wrap);
    linkEls.push(links);
  });

  function findSeq(ci, si) {
    for (var i = 0; i < seq.length; i++) {
      if (seq[i].ci === ci && seq[i].si === si) return i;
    }
    return 0;
  }

  /* ---------- 代码块复制按钮 ---------- */
  function bindCopy() {
    slideEl.querySelectorAll(".code").forEach(function (block) {
      var btn = document.createElement("button");
      btn.textContent = "复制";
      btn.style.cssText = "position:absolute;right:10px;top:8px;font:12px/1.6 var(--mono);" +
        "padding:2px 9px;border-radius:6px;border:1px solid #2b3f55;background:#17222f;" +
        "color:#9fb4c9;cursor:pointer;";
      block.style.position = "relative";
      block.appendChild(btn);
      btn.addEventListener("click", function () {
        var text = block.innerText.replace(/复制\s*$/, "").trim();
        if (navigator.clipboard) navigator.clipboard.writeText(text);
        btn.textContent = "已复制";
        setTimeout(function () { btn.textContent = "复制"; }, 1400);
      });
    });
  }

  /* ---------- 渲染 ---------- */
  var current = 0;

  function render(i) {
    current = i;
    var loc = seq[i];
    var ch = D.chapters[loc.ci];
    var s = ch.slides[loc.si];

    var html = "";
    /* 章节首页自带 eyebrow + h1，直接用原文，避免标题重复 */
    var selfTitled = /^\s*<(p class="eyebrow"|h1)/i.test(s.h);
    if (ch.id === "cover" || selfTitled) {
      html = '<div class="s-body">' + s.h + "</div>";
    } else {
      html = '<p class="s-kicker">Chapter ' + esc(ch.no) + " · " + esc(ch.title) + "</p>" +
             '<h1 class="s-title">' + esc(s.t) + "</h1>" +
             '<div class="s-body">' + s.h + "</div>";
    }
    slideEl.innerHTML = html;
    slideEl.classList.remove("in");
    void slideEl.offsetWidth;
    slideEl.classList.add("in");
    slideEl.scrollTop = 0;

    /* 目录状态 */
    chapEls.forEach(function (wrap, ci) {
      wrap.classList.toggle("active", ci === loc.ci);
      if (ci === loc.ci) wrap.classList.add("open");
      linkEls[ci].forEach(function (a, si) {
        if (ci === loc.ci && si === loc.si) a.setAttribute("aria-current", "true");
        else a.removeAttribute("aria-current");
      });
    });
    var active = linkEls[loc.ci][loc.si];
    if (active && active.scrollIntoView) {
      active.scrollIntoView({ block: "nearest" });
    }

    /* 控制条 */
    curNo.textContent = i + 1;
    totalNo.textContent = total;
    prevBtn.disabled = i === 0;
    nextBtn.disabled = i === total - 1;
    bar.style.width = ((i + 1) / total * 100).toFixed(1) + "%";

    if (ch.src) {
      chapterLink.href = ch.src;
      chapterLink.classList.remove("hide");
    } else {
      chapterLink.classList.add("hide");
    }

    bindCopy();
  }

  /* ---------- 路由 ---------- */
  function parseHash() {
    var h = decodeURIComponent(location.hash.replace(/^#/, ""));
    if (!h) return 0;
    var p = h.split("/");
    for (var ci = 0; ci < D.chapters.length; ci++) {
      if (D.chapters[ci].id === p[0]) {
        var si = parseInt(p[1] || "1", 10) - 1;
        if (isNaN(si) || si < 0 || si >= D.chapters[ci].slides.length) si = 0;
        return findSeq(ci, si);
      }
    }
    return 0;
  }

  function goTo(i) {
    if (i < 0 || i >= total) return;
    var loc = seq[i];
    var ch = D.chapters[loc.ci];
    var target = "#" + ch.id + "/" + (loc.si + 1);
    if (location.hash === target) render(i);
    else location.hash = target;
  }

  window.addEventListener("hashchange", function () { render(parseHash()); });

  prevBtn.addEventListener("click", function () { goTo(current - 1); });
  nextBtn.addEventListener("click", function () { goTo(current + 1); });

  /* 幻灯片内的章节链接：跳到对应章节，而不是离开课件 */
  slideEl.addEventListener("click", function (e) {
    var a = e.target.closest ? e.target.closest("a") : null;
    if (!a) return;
    var href = a.getAttribute("href") || "";
    if (a.target === "_blank" || /^https?:/i.test(href)) return;
    var m = href.match(/^([\w-]+)\.html$/);
    if (!m) return;
    for (var ci = 0; ci < D.chapters.length; ci++) {
      if (D.chapters[ci].src === href) {
        e.preventDefault();
        goTo(findSeq(ci, 0));
        return;
      }
    }
  });

  /* 键盘翻页 */
  document.addEventListener("keydown", function (e) {
    var t = e.target;
    if (t && (t.tagName === "INPUT" || t.tagName === "TEXTAREA" || t.isContentEditable)) return;
    if (e.key === "ArrowRight" || e.key === "PageDown") { e.preventDefault(); goTo(current + 1); }
    else if (e.key === "ArrowLeft" || e.key === "PageUp") { e.preventDefault(); goTo(current - 1); }
    else if (e.key === "Home") { e.preventDefault(); goTo(0); }
    else if (e.key === "End") { e.preventDefault(); goTo(total - 1); }
    else if (e.key === "Escape") { closeDrawer(); }
  });

  /* 移动端抽屉 */
  function closeDrawer() { document.body.classList.remove("drawer"); }
  if (menuBtn) {
    menuBtn.addEventListener("click", function () {
      document.body.classList.toggle("drawer");
    });
  }
  if (scrim) scrim.addEventListener("click", closeDrawer);

  /* 启动 */
  if (!location.hash) history.replaceState(null, "", "#cover/1");
  render(parseHash());
})();
