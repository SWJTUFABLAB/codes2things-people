/* =========================================================
   交互逻辑：图集 / 灯箱 / 代码块 / 吸顶进度 / 滚动动效
   ========================================================= */
(function () {
  "use strict";

  var CONTENT = window.SITE_CONTENT || { categories: [], photos: [], videos: [] };

  /* ---------------- 图集 ---------------- */
  var bar = document.getElementById("galleryBar");
  var grid = document.getElementById("galleryGrid");
  var visibleItems = [];
  var currentFilter = "全部";

  function buildToolbar() {
    if (!bar) return;
    var all = ["全部"].concat(CONTENT.categories || []);
    all.forEach(function (name) {
      var btn = document.createElement("button");
      btn.type = "button";
      btn.className = "chip";
      btn.textContent = name;
      btn.setAttribute("aria-pressed", name === currentFilter ? "true" : "false");
      btn.addEventListener("click", function () {
        currentFilter = name;
        bar.querySelectorAll(".chip").forEach(function (c) {
          c.setAttribute("aria-pressed", c === btn ? "true" : "false");
        });
        renderGrid();
      });
      bar.appendChild(btn);
    });
  }

  function renderGrid() {
    if (!grid) return;
    grid.innerHTML = "";
    visibleItems = [];

    var list = (CONTENT.photos || []).filter(function (p) {
      return currentFilter === "全部" || p.cat === currentFilter;
    });

    list.forEach(function (item, i) {
      visibleItems.push(item);

      var card = document.createElement("button");
      card.type = "button";
      card.className = "photo";
      card.style.animationDelay = Math.min(i * 40, 320) + "ms";
      card.setAttribute("aria-label", "查看大图：" + item.caption);

      var media = document.createElement("span");
      media.className = "photo-media";
      var img = document.createElement("img");
      img.src = item.thumb || item.src;
      img.alt = item.caption;
      img.loading = "lazy";
      img.decoding = "async";
      media.appendChild(img);

      var cap = document.createElement("span");
      cap.className = "photo-cap";
      var text = document.createElement("span");
      text.textContent = item.caption;
      var tag = document.createElement("span");
      tag.className = "tag";
      tag.textContent = item.cat;
      cap.appendChild(text);
      cap.appendChild(tag);

      card.appendChild(media);
      card.appendChild(cap);
      card.addEventListener("click", function () {
        openLightbox(i);
      });
      grid.appendChild(card);
    });
  }

  /* ---------------- 灯箱 ---------------- */
  var dialog = document.getElementById("dialog");
  var dImg = document.getElementById("dialogImg");
  var dCap = document.getElementById("dialogCap");
  var dBtnClose = document.getElementById("dialogClose");
  var dBtnPrev = document.getElementById("dialogPrev");
  var dBtnNext = document.getElementById("dialogNext");
  var activeIndex = 0;
  var lastFocus = null;

  function openLightbox(index) {
    if (!dialog || !visibleItems.length) return;
    activeIndex = index;
    lastFocus = document.activeElement;
    paintLightbox();
    dialog.hidden = false;
    document.body.style.overflow = "hidden";
    if (dBtnClose) dBtnClose.focus();
  }

  function paintLightbox() {
    var item = visibleItems[activeIndex];
    if (!item) return;
    dImg.src = item.src;
    dImg.alt = item.caption;
    dCap.textContent = item.caption + "（" + (activeIndex + 1) + "/" + visibleItems.length + "）";
  }

  function closeLightbox() {
    if (!dialog) return;
    dialog.hidden = true;
    document.body.style.overflow = "";
    dImg.src = "";
    if (lastFocus && lastFocus.focus) lastFocus.focus();
  }

  function step(delta) {
    if (!visibleItems.length) return;
    activeIndex = (activeIndex + delta + visibleItems.length) % visibleItems.length;
    paintLightbox();
  }

  if (dialog) {
    dBtnClose.addEventListener("click", closeLightbox);
    dBtnPrev.addEventListener("click", function () { step(-1); });
    dBtnNext.addEventListener("click", function () { step(1); });
    dialog.addEventListener("click", function (e) {
      if (e.target === dialog) closeLightbox();
    });
    document.addEventListener("keydown", function (e) {
      if (dialog.hidden) return;
      if (e.key === "Escape") closeLightbox();
      if (e.key === "ArrowLeft") step(-1);
      if (e.key === "ArrowRight") step(1);
    });
  }

  /* ---------------- 代码块 ---------------- */
  var codePre = document.getElementById("codePre");
  var codeBody = document.getElementById("codeBody");
  var btnCopy = document.getElementById("btnCopy");
  var btnExpand = document.getElementById("btnExpand");
  var rawCode = "";

  function escapeHtml(str) {
    return str
      .replace(/&/g, "&amp;")
      .replace(/</g, "&lt;")
      .replace(/>/g, "&gt;");
  }

  function highlightLine(line) {
    var hash = line.indexOf("#");
    if (hash === 0) {
      return '<span class="line-c">' + escapeHtml(line) + "</span>";
    }
    if (hash > 0 && line.charAt(hash - 1) === " ") {
      return (
        escapeHtml(line.slice(0, hash)) +
        '<span class="line-c">' + escapeHtml(line.slice(hash)) + "</span>"
      );
    }
    return escapeHtml(line);
  }

  function renderCode() {
    if (!codePre) return;
    var codeEl = codePre.querySelector("code");
    if (!codeEl) return;
    rawCode = codeEl.textContent.replace(/\s+$/, "");
    var lines = rawCode.split("\n");
    var html = "";
    for (var i = 0; i < lines.length; i++) {
      html +=
        '<div class="line" data-n="' + (i + 1) + '"><span class="line-b">' +
        highlightLine(lines[i]) +
        "</span></div>";
    }
    codePre.innerHTML = html;
  }

  function copyCode() {
    if (!rawCode) return;
    var done = function () {
      btnCopy.textContent = "已复制";
      setTimeout(function () { btnCopy.textContent = "复制"; }, 1600);
    };
    if (navigator.clipboard && navigator.clipboard.writeText) {
      navigator.clipboard.writeText(rawCode).then(done, fallback);
    } else {
      fallback();
    }
    function fallback() {
      var ta = document.createElement("textarea");
      ta.value = rawCode;
      ta.style.position = "fixed";
      ta.style.opacity = "0";
      document.body.appendChild(ta);
      ta.select();
      try { document.execCommand("copy"); done(); } catch (err) { /* ignore */ }
      document.body.removeChild(ta);
    }
  }

  if (btnCopy) btnCopy.addEventListener("click", copyCode);
  if (btnExpand) {
    btnExpand.addEventListener("click", function () {
      var open = codeBody.classList.toggle("is-open");
      btnExpand.textContent = open ? "收起" : "展开全部";
      btnExpand.setAttribute("aria-expanded", open ? "true" : "false");
      if (!open) {
        codeBody.scrollIntoView({ block: "nearest", behavior: "smooth" });
      }
    });
  }

  /* ---------------- 吸顶状态 + 阅读进度 ---------------- */
  var head = document.getElementById("siteHead");
  var progress = document.getElementById("headProgress");
  var ticking = false;

  function onScroll() {
    if (ticking) return;
    ticking = true;
    window.requestAnimationFrame(function () {
      var y = window.pageYOffset || document.documentElement.scrollTop;
      if (head) head.classList.toggle("is-scrolled", y > 8);
      if (progress) {
        var max = document.documentElement.scrollHeight - window.innerHeight;
        var ratio = max > 0 ? Math.min(1, Math.max(0, y / max)) : 0;
        progress.style.width = (ratio * 100).toFixed(2) + "%";
      }
      ticking = false;
    });
  }

  /* ---------------- 导航高亮 ---------------- */
  var navLinks = Array.prototype.slice.call(document.querySelectorAll(".nav a"));
  var sections = navLinks
    .map(function (a) {
      var id = a.getAttribute("href").slice(1);
      return document.getElementById(id);
    })
    .filter(Boolean);

  function syncNav() {
    var y = (window.pageYOffset || 0) + 120;
    var activeId = "";
    sections.forEach(function (sec) {
      if (sec.offsetTop <= y) activeId = sec.id;
    });
    navLinks.forEach(function (a) {
      a.classList.toggle("is-active", a.getAttribute("href") === "#" + activeId);
    });
  }

  /* ---------------- 滚动进场 ---------------- */
  function setupReveal() {
    var items = document.querySelectorAll(".reveal");
    if (!("IntersectionObserver" in window)) {
      items.forEach(function (el) { el.classList.add("is-in"); });
      return;
    }
    var io = new IntersectionObserver(function (entries) {
      entries.forEach(function (entry) {
        if (entry.isIntersecting) {
          entry.target.classList.add("is-in");
          io.unobserve(entry.target);
        }
      });
    }, { rootMargin: "0px 0px -8% 0px", threshold: 0.06 });
    items.forEach(function (el) { io.observe(el); });
  }

  /* ---------------- 视频 ---------------- */
  function renderVideos() {
    var host = document.getElementById("videoGrid");
    if (!host) return;
    (CONTENT.videos || []).forEach(function (v, i) {
      var slot = document.createElement("div");
      slot.className = "video-slot";

      if (v.embed) {
        var frame = document.createElement("div");
        frame.style.position = "relative";
        frame.style.aspectRatio = "16 / 9";
        var iframe = document.createElement("iframe");
        iframe.src = v.embed;
        iframe.setAttribute("allowfullscreen", "true");
        iframe.setAttribute("title", v.title);
        iframe.style.position = "absolute";
        iframe.style.inset = "0";
        iframe.style.width = "100%";
        iframe.style.height = "100%";
        iframe.style.border = "0";
        frame.appendChild(iframe);
        slot.appendChild(frame);
      } else {
        var blank = document.createElement("div");
        blank.className = "video-blank";
        var icon = document.createElement("span");
        icon.className = "play-icon";
        icon.textContent = "▶";
        var hint = document.createElement("span");
        hint.className = "video-hint";
        hint.textContent = "视频待补充";
        blank.appendChild(icon);
        blank.appendChild(hint);
        slot.appendChild(blank);
      }

      var label = document.createElement("div");
      label.className = "video-slot-label";
      var t = document.createElement("span");
      t.textContent = v.title;
      var n = document.createElement("span");
      n.textContent = v.note || "";
      label.appendChild(t);
      label.appendChild(n);
      slot.appendChild(label);

      host.appendChild(slot);
    });
  }

  /* ---------------- init ---------------- */
  function init() {
    buildToolbar();
    renderGrid();
    renderVideos();
    renderCode();
    setupReveal();
    onScroll();
    syncNav();
    window.addEventListener("scroll", function () {
      onScroll();
      syncNav();
    }, { passive: true });
    window.addEventListener("resize", onScroll, { passive: true });
  }

  if (document.readyState === "loading") {
    document.addEventListener("DOMContentLoaded", init);
  } else {
    init();
  }
})();