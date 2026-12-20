/* ============================================================
   造物日志 · 渲染逻辑
   两个页面共用：index.html（目录）和 entry.html（单篇）
   这个文件一般不用改。想改文字请去 entries.js。
   ============================================================ */
(function () {
  "use strict";

  var $  = function (sel, ctx) { return (ctx || document).querySelector(sel); };
  var $$ = function (sel, ctx) { return Array.prototype.slice.call((ctx || document).querySelectorAll(sel)); };

  var SITE = window.SITE || {};
  var ENTRIES = Array.isArray(window.ENTRIES) ? window.ENTRIES : null;
  var SINGLE = !!window.SINGLE_FILE;
  var PAGE = document.body.getAttribute("data-page") || "index";

  /* ---------- 小工具 ---------- */
  var ESC_MAP = { "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" };
  function esc(s) {
    return String(s == null ? "" : s).replace(/[&<>"']/g, function (m) { return ESC_MAP[m]; });
  }
  function inline(s) {
    return esc(s).replace(/\*\*([^*]+)\*\*/g, "<strong>$1</strong>");
  }
  function pad(n) {
    return String(n).length < 2 ? "0" + n : String(n);
  }

  /* 去掉代码里统一的缩进，保留你额外缩进的 4 格（当作代码块） */
  function dedent(text) {
    var lines = String(text).replace(/\r\n?/g, "\n").split("\n");
    var min = Infinity;
    lines.forEach(function (l) {
      if (!l.trim()) return;
      var n = l.match(/^[ \t]*/)[0].length;
      if (n < min) min = n;
    });
    if (!isFinite(min) || min === 0) return lines.join("\n");
    return lines.map(function (l) {
      return l.slice(Math.min(min, l.match(/^[ \t]*/)[0].length));
    }).join("\n");
  }

  function renderBody(raw) {
    var src = dedent(String(raw == null ? "" : raw)).trim();
    return renderBlocks(src);
  }

  /* 已经去掉缩进的文本，按空行切成块 */
  function renderBlocks(src) {
    if (!src) return "";

    return src.split(/\n[ \t]*\n+/).map(function (block) {
      var lines = block.split("\n").map(function (l) { return l.replace(/[ \t]+$/, ""); });
      var first = lines[0].trim();
      var m;

      // ## 小标题
      if ((m = first.match(/^##\s+(.*)$/))) {
        // 注意：不能直接 trim，否则下面第一行代码的缩进会被吃掉
        var rest = lines.slice(1).join("\n").replace(/^\s*\n/, "").replace(/\s+$/, "");
        return "<h3>" + inline(m[1]) + "</h3>" + (rest.trim() ? renderBlocks(rest) : "");
      }

      // > 引用
      if (/^>\s?/.test(first)) {
        var quoted = lines.filter(function (l) { return l.trim(); })
          .map(function (l) { return l.replace(/^>\s?/, ""); });
        return "<blockquote>" + quoted.map(inline).join("<br>") + "</blockquote>";
      }

      // [文档] docs/xxx.pdf | 说明   ← 插入一份文档（PDF 可直接在线看）
      if ((m = first.match(/^\[文档\]\s*(.+)$/))) {
        return renderDoc(m[1]);
      }

      var nonEmpty = lines.filter(function (l) { return l.trim(); });

      // - 列表
      if (nonEmpty.length && nonEmpty.every(function (l) { return /^[-*]\s+/.test(l.trim()); })) {
        return "<ul>" + nonEmpty.map(function (l) {
          return "<li>" + inline(l.trim().replace(/^[-*]\s+/, "")) + "</li>";
        }).join("") + "</ul>";
      }

      // 缩进 4 格 = 代码块
      if (nonEmpty.length && nonEmpty.every(function (l) { return /^( {4}|\t)/.test(l); })) {
        return "<pre><code>" + esc(nonEmpty.map(function (l) {
          return l.replace(/^( {4}|\t)/, "");
        }).join("\n")) + "</code></pre>";
      }

      // 普通段落（换行保留）
      return "<p>" + nonEmpty.map(function (l) { return inline(l.trim()); }).join("<br>") + "</p>";
    }).join("");
  }

  function renderDoc(raw) {
    var parts = String(raw).split("|");
    var src = (parts[0] || "").trim();
    var cap = (parts[1] || "").trim();
    if (!src) return "";

    var ext = (src.split(".").pop() || "").toLowerCase();
    var name = cap || src.split("/").pop();

    // PDF：直接嵌在页面里看，同时给「新窗口打开 / 下载」
    if (ext === "pdf") {
      return '<figure class="doc doc-pdf">' +
        '<div class="doc-frame"><iframe src="' + esc(src) + '" title="' + esc(name) + '" loading="lazy"></iframe></div>' +
        "<figcaption>" +
          '<span class="doc-name">' + esc(name) + "</span>" +
          '<a class="doc-btn" href="' + esc(src) + '" target="_blank" rel="noopener noreferrer">新窗口打开 ↗</a>' +
          '<a class="doc-btn" href="' + esc(src) + '" download>下载</a>' +
        "</figcaption>" +
      "</figure>";
    }

    // 图片：当普通照片显示
    if (/^(png|jpe?g|webp|gif)$/.test(ext)) {
      var attrs = /^data:/i.test(src) ? "" : ' loading="lazy" decoding="async"';
      return '<figure class="shot">' +
        '<img src="' + esc(src) + '" alt="' + esc(name) + '"' + attrs + ">" +
        (cap ? "<figcaption>" + esc(cap) + "</figcaption>" : "") +
        "</figure>";
    }

    // 其他类型（Word / PPT / Excel…）：给一张下载卡片
    return '<figure class="doc doc-file">' +
      '<a class="doc-file-link" href="' + esc(src) + '" target="_blank" rel="noopener noreferrer" download>' +
        '<span class="doc-icon" aria-hidden="true">📄</span>' +
        '<span class="doc-file-text"><b>' + esc(name) + "</b>" +
          "<small>" + esc(ext ? ext.toUpperCase() + " 文件 · 点击下载" : "点击查看") + "</small>" +
        "</span>" +
      "</a>" +
    "</figure>";
  }

  function renderShots(images) {
    if (!Array.isArray(images) || !images.length) return "";
    var items = images.map(function (raw) {
      var parts = String(raw).split("|");
      var src = (parts[0] || "").trim();
      var cap = (parts[1] || "").trim();
      if (!src) return "";
      // 单文件版里的图片是 data: 开头，直接同步加载；普通图片才懒加载
      var attrs = /^data:/i.test(src) ? "" : ' loading="lazy" decoding="async"';
      return '<figure class="shot">' +
        '<img src="' + esc(src) + '" alt="' + esc(cap) + '"' + attrs + ">" +
        (cap ? "<figcaption>" + esc(cap) + "</figcaption>" : "") +
        "</figure>";
    }).join("");
    return items ? '<div class="shots">' + items + "</div>" : "";
  }

  function renderVideos(videos) {
    if (!Array.isArray(videos) || !videos.length) return "";
    var items = videos.map(function (raw) {
      var parts = String(raw).split("|");
      var src = (parts[0] || "").trim();
      var cap = (parts[1] || "").trim();
      if (!src) return "";
      return '<figure class="video">' +
        '<video controls playsinline preload="metadata" src="' + esc(src) + '"></video>' +
        (cap ? "<figcaption>" + esc(cap) + "</figcaption>" : "") +
        "</figure>";
    }).join("");
    return items ? '<div class="videos">' + items + "</div>" : "";
  }

  /* 摘要：取正文里第一段「普通文字」，跳过小标题 / 引用 / 代码块 */
  function excerpt(raw) {
    var lines = dedent(String(raw || "")).replace(/\r\n?/g, "\n").split("\n");
    var parts = [];
    for (var i = 0; i < lines.length; i++) {
      var line = lines[i];
      if (/^( {4}|\t)\S/.test(line)) continue; // 代码行
      var t = line.trim();
      if (!t) continue;
      if (/^##/.test(t)) continue;             // 小标题
      if (/^>/.test(t)) continue;              // 引用
      parts.push(t.replace(/^[-*]\s+/, ""));   // 列表去掉符号，保留文字
    }
    var clean = parts.join(" ")
      .replace(/[#>*`]/g, " ")
      .replace(/【待填写】/g, "")
      .replace(/\s+/g, " ")
      .trim();
    return clean.length > 56 ? clean.slice(0, 56) + "…" : clean;
  }

  function tagsHTML(tags) {
    if (!Array.isArray(tags) || !tags.length) return "";
    return '<div class="tags">' + tags.map(function (t) { return "<span>" + esc(t) + "</span>"; }).join("") + "</div>";
  }

  function entryId(item, i) {
    return item.id || ("entry-" + pad(i + 1));
  }
  function entryUrl(id) {
    return "entry.html?id=" + encodeURIComponent(id);
  }
  function indexOfId(id) {
    for (var i = 0; i < ENTRIES.length; i++) {
      if (entryId(ENTRIES[i], i) === id) return i;
    }
    return -1;
  }

  /* ---------- 出错时的提示 ---------- */
  function showDataError() {
    var box = document.createElement("div");
    box.className = "data-error";
    box.innerHTML =
      "<h2>内容没有加载出来 🥲</h2>" +
      "<p>别慌，99% 是 entries.js 里有个小符号写错了。按顺序检查：</p>" +
      "<ol>" +
      "<li>正文里是不是出现了反引号 <b>`</b> 或 <b>${</b> 这两个符号？正文里不能有它们。</li>" +
      "<li>是不是少了一个逗号，或者两个引号只写了一个？</li>" +
      "<li>文件是不是没保存（VS Code 标签页上有个小圆点就是没保存）？</li>" +
      "</ol>" +
      "<p>改完保存，刷新页面就好。</p>";
    document.body.appendChild(box);
  }

  if (!ENTRIES) { showDataError(); return; }

  /* ---------- 填充个人资料 ---------- */
  function setText(sel, val) {
    var el = $(sel);
    if (el && val != null && val !== "") el.textContent = val;
  }

  setText("#heroKicker", SITE.kicker);
  setText("#heroTitle", SITE.title);
  setText("#heroSub", SITE.subtitle);
  setText("#heroIntro", SITE.intro);
  setText("#metaName", SITE.name);
  setText("#metaSchool", SITE.school);
  setText("#metaTerm", SITE.term);
  setText("#footName", SITE.name);
  setText("#footYear", new Date().getFullYear());

  if (SITE.gitee) {
    $$(".js-gitee").forEach(function (a) { a.href = SITE.gitee; });
  }

  /* ---------- 详情页 HTML（目录页不生成，点进去才有） ---------- */
  function detailHTML(item, i) {
    var no = item.no || pad(i + 1);
    var id = entryId(item, i);
    var pending = String(item.body || "").indexOf("【待填写】") !== -1;

    var prev = i > 0 ? ENTRIES[i - 1] : null;
    var next = i < ENTRIES.length - 1 ? ENTRIES[i + 1] : null;

    var prevHTML = prev
      ? '<a class="prev" href="' + entryUrl(entryId(prev, i - 1)) + '">' +
          '<span class="lbl">← PREV</span>' +
          esc(prev.no || pad(i)) + " · " + esc(prev.title || "") +
        "</a>"
      : '<span class="prev disabled"><span class="lbl">← PREV</span>已经是第一篇</span>';

    var nextHTML = next
      ? '<a class="next" href="' + entryUrl(entryId(next, i + 1)) + '">' +
          '<span class="lbl">NEXT →</span>' +
          esc(next.no || pad(i + 2)) + " · " + esc(next.title || "") +
        "</a>"
      : '<span class="next disabled"><span class="lbl">NEXT →</span>已经是最后一篇</span>';

    return '' +
      '<nav class="crumbs" aria-label="位置">' +
        '<a class="crumb-back" href="index.html">← 返回目录</a>' +
        '<span class="crumb-count">LOG ' + esc(no) + " / " + pad(ENTRIES.length) + "</span>" +
      "</nav>" +
      '<article class="entry c' + ((i % 5) + 1) + '" id="' + esc(id) + '">' +
        '<div class="detail-card">' +
          '<header class="detail-head">' +
            '<div class="detail-no" aria-hidden="true">' + esc(no) + "</div>" +
            '<div class="detail-text">' +
              '<div class="card-meta">' +
                (item.date ? '<span class="chip">' + esc(item.date) + "</span>" : "") +
                '<span class="chip">' + (pending ? "还在写 🖍" : "写完了 ✓") + "</span>" +
              "</div>" +
              "<h1>" + esc(item.title || "") + "</h1>" +
              tagsHTML(item.tags) +
            "</div>" +
          "</header>" +
          '<div class="prose">' + renderBody(item.body) + "</div>" +
          renderShots(item.images) +
          renderVideos(item.videos) +
        "</div>" +
        '<nav class="pager" aria-label="上一篇和下一篇">' + prevHTML + nextHTML + "</nav>" +
      "</article>";
  }

  /* ---------- 目录页 ---------- */
  function renderIndex() {
    var nav = $("#railNav");
    var grid = $("#entriesGrid");
    var navFrag = document.createDocumentFragment();
    var gridFrag = document.createDocumentFragment();

    ENTRIES.forEach(function (item, i) {
      var no = item.no || pad(i + 1);
      var id = entryId(item, i);
      var pending = String(item.body || "").indexOf("【待填写】") !== -1;
      var title = item.title || "未命名";

      if (nav) {
        var a = document.createElement("a");
        a.href = entryUrl(id);
        a.dataset.target = id;
        a.innerHTML = '<span class="n">' + esc(no) + '</span><span class="t">' + esc(title) + "</span>";
        navFrag.appendChild(a);
      }

      if (grid) {
        var card = document.createElement("a");
        card.className = "card-link c" + ((i % 5) + 1);
        card.href = entryUrl(id);
        card.innerHTML =
          '<div class="card-top">' +
            '<span class="no" aria-hidden="true">' + esc(no) + "</span>" +
            (item.date ? '<span class="chip">' + esc(item.date) + "</span>" : "") +
            (pending ? '<span class="chip">待完善</span>' : "") +
            '<span class="arrow" aria-hidden="true">↗</span>' +
          "</div>" +
          '<h3 class="card-title">' + esc(title) + "</h3>" +
          '<p class="excerpt">' + esc(excerpt(item.body)) + "</p>" +
          tagsHTML(item.tags) +
          '<span class="go">查看全文 →</span>';
        gridFrag.appendChild(card);
      }
    });

    if (nav) nav.appendChild(navFrag);
    if (grid) grid.appendChild(gridFrag);

    var total = ENTRIES.length;
    var done = ENTRIES.filter(function (e) {
      return String(e.body || "").indexOf("【待填写】") === -1 && String(e.body || "").trim() !== "";
    }).length;
    var percent = total ? Math.round((done / total) * 100) : 0;

    $$(".js-total").forEach(function (el) { el.textContent = total; });
    $$(".js-done").forEach(function (el) { el.textContent = done; });
    requestAnimationFrame(function () {
      $$(".js-meter").forEach(function (el) { el.style.width = percent + "%"; });
    });

    document.title = SITE.name
      ? (SITE.title || "造物日志") + " · " + SITE.name
      : (SITE.title || document.title);
  }

  /* ---------- 单篇页面 ---------- */
  function renderEntryPage() {
    var root = $("#entryRoot");
    if (!root) return;

    var id = null;
    try { id = new URLSearchParams(location.search).get("id"); } catch (err) { id = null; }

    var i = id ? indexOfId(id) : -1;
    if (i < 0) i = 0;

    var item = ENTRIES[i];
    root.innerHTML = detailHTML(item, i);

    var siteTitle = SITE.title || "造物日志";
    document.title = (item.title || "日志") + " · " + siteTitle;
  }

  /* ---------- 单文件版：同一个页面里切换目录 / 详情 ---------- */
  function showDetail(id) {
    var view = $("#detailView");
    var iv = $("#indexView");
    if (!view) return;

    var i = indexOfId(id);
    if (i < 0) i = 0;
    var item = ENTRIES[i];

    view.innerHTML = detailHTML(item, i);
    view.hidden = false;
    if (iv) iv.hidden = true;
    document.title = (item.title || "日志") + " · " + (SITE.title || "造物日志");

    var newHash = "#/" + encodeURIComponent(entryId(item, i));
    if (location.hash !== newHash) {
      try { history.replaceState(null, "", newHash); } catch (err) { location.hash = newHash; }
    }
    window.scrollTo({ top: 0, behavior: "auto" });
  }

  function showIndex() {
    var iv = $("#indexView");
    var view = $("#detailView");
    if (iv) iv.hidden = false;
    if (view) { view.hidden = true; view.innerHTML = ""; }
    document.title = SITE.name
      ? (SITE.title || "造物日志") + " · " + SITE.name
      : (SITE.title || document.title);
    try { history.replaceState(null, "", location.pathname + location.search); } catch (err) {}
    window.scrollTo({ top: 0, behavior: "auto" });
  }

  if (PAGE === "index") {
    renderIndex();

    if (SINGLE) {
      document.addEventListener("click", function (e) {
        var a = e.target.closest ? e.target.closest("a") : null;
        if (!a) return;
        var href = a.getAttribute("href") || "";
        if (href.indexOf("entry.html?id=") === 0) {
          e.preventDefault();
          showDetail(decodeURIComponent(href.split("id=")[1]));
        } else if (href === "index.html") {
          e.preventDefault();
          showIndex();
        }
      });

      window.addEventListener("hashchange", function () {
        var m = location.hash.match(/^#\/(.+)$/);
        if (m) showDetail(decodeURIComponent(m[1]));
        else showIndex();
      });

      if (/^#\//.test(location.hash)) {
        showDetail(decodeURIComponent(location.hash.slice(2)));
      }
    }
  } else {
    renderEntryPage();
  }

  /* ---------- 滚动进度 + 回到顶部 ---------- */
  var bar = $("#progressBar");
  var toTop = $("#toTop");
  var ticking = false;

  function onScroll() {
    var doc = document.documentElement;
    var max = doc.scrollHeight - doc.clientHeight;
    var p = max > 0 ? doc.scrollTop / max : 0;
    if (bar) bar.style.width = (p * 100).toFixed(2) + "%";
    if (toTop) toTop.classList.toggle("show", doc.scrollTop > 600);
    ticking = false;
  }

  window.addEventListener("scroll", function () {
    if (!ticking) { ticking = true; requestAnimationFrame(onScroll); }
  }, { passive: true });
  onScroll();

  if (toTop) {
    toTop.addEventListener("click", function () {
      window.scrollTo({ top: 0, behavior: "smooth" });
    });
  }

  /* ---------- 图片放大 ---------- */
  var lb = $("#lightbox");
  var lbImg = $("#lbImg");
  var lbCap = $("#lbCap");
  var lbClose = $("#lbClose");

  function openLB(src, cap) {
    if (!lb) return;
    lbImg.src = src;
    lbImg.alt = cap || "";
    lbCap.textContent = cap || "";
    lb.classList.add("open");
    document.body.style.overflow = "hidden";
  }
  function closeLB() {
    if (!lb) return;
    lb.classList.remove("open");
    document.body.style.overflow = "";
  }

  document.addEventListener("click", function (e) {
    var fig = e.target.closest ? e.target.closest(".shot") : null;
    if (!fig) return;
    var img = fig.querySelector("img");
    var cap = fig.querySelector("figcaption");
    if (img) openLB(img.getAttribute("src"), cap ? cap.textContent : "");
  });

  if (lb) {
    lbClose.addEventListener("click", closeLB);
    lb.addEventListener("click", function (e) { if (e.target === lb) closeLB(); });
    document.addEventListener("keydown", function (e) {
      if (e.key === "Escape") closeLB();
    });
  }

  /* ---------- 黄团子：追鼠标 + 戳一戳 ---------- */
  var mascot = $("#mascot");
  var bubble = $("#bubble");
  var pupils = $$(".eye i");
  var bubbleTimer = null;
  var phrases = [
    "在焊了在焊了",
    "别戳了！",
    "这里还在施工",
    "打印机又堵了",
    "先做出来再说",
    "手抖是正常的",
    "老师我尽力了",
    "再戳就冒烟了"
  ];

  if (mascot) {
    mascot.addEventListener("click", function () {
      mascot.classList.remove("poke");
      void mascot.offsetWidth;
      mascot.classList.add("poke");
      setTimeout(function () { mascot.classList.remove("poke"); }, 620);

      if (bubble) {
        bubble.textContent = phrases[Math.floor(Math.random() * phrases.length)];
        bubble.classList.add("show");
        clearTimeout(bubbleTimer);
        bubbleTimer = setTimeout(function () { bubble.classList.remove("show"); }, 1900);
      }
    });
  }

  if (mascot && pupils.length && window.matchMedia("(hover: hover)").matches) {
    document.addEventListener("pointermove", function (e) {
      var r = mascot.getBoundingClientRect();
      if (!r.width) return;
      if (e.clientY < r.top - 200 || e.clientY > r.bottom + 200) return;
      var dx = Math.max(-4, Math.min(4, (e.clientX - (r.left + r.width / 2)) / 45));
      var dy = Math.max(-3, Math.min(3, (e.clientY - (r.top + r.height / 2)) / 45));
      pupils.forEach(function (p) {
        p.style.transform = "translate(" + dx + "px," + dy + "px)";
      });
    }, { passive: true });
  }
})();
