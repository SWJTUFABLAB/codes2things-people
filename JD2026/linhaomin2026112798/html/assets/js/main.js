/* ==========================================================================
   林昊旻 · HTMLLog — interactions
   无依赖，渐进增强：即使脚本失效，页面仍可正常阅读
   ========================================================================== */
(function () {
  "use strict";

  var doc = document;
  var root = doc.documentElement;

  function $(sel, ctx) { return (ctx || doc).querySelector(sel); }
  function $$(sel, ctx) { return Array.prototype.slice.call((ctx || doc).querySelectorAll(sel)); }

  /* ---------- theme ---------- */
  function setTheme(theme) {
    root.setAttribute("data-theme", theme);
    try { localStorage.setItem("theme", theme); } catch (e) { /* private mode */ }
    var meta = $('meta[name="theme-color"]');
    if (meta) meta.setAttribute("content", theme === "dark" ? "#101214" : "#f4f1e8");
    $$(".theme-toggle").forEach(function (btn) {
      var dark = theme === "dark";
      btn.setAttribute("aria-pressed", dark ? "true" : "false");
      btn.setAttribute("aria-label", dark ? "切换到浅色模式" : "切换到深色模式");
      btn.setAttribute("title", dark ? "切换到浅色模式" : "切换到深色模式");
    });
  }

  function initTheme() {
    var current = root.getAttribute("data-theme") || "light";
    setTheme(current);
    $$(".theme-toggle").forEach(function (btn) {
      btn.addEventListener("click", function () {
        var next = root.getAttribute("data-theme") === "dark" ? "light" : "dark";
        setTheme(next);
      });
    });
  }

  /* ---------- mobile menu ---------- */
  function initMenu() {
    var toggle = $("#menuToggle");
    var nav = $("#siteNav");
    if (!toggle || !nav) return;

    function close() {
      nav.classList.remove("is-open");
      toggle.setAttribute("aria-expanded", "false");
      toggle.setAttribute("aria-label", "打开导航菜单");
    }

    toggle.addEventListener("click", function () {
      var open = nav.classList.toggle("is-open");
      toggle.setAttribute("aria-expanded", open ? "true" : "false");
      toggle.setAttribute("aria-label", open ? "关闭导航菜单" : "打开导航菜单");
    });

    $$("a", nav).forEach(function (a) { a.addEventListener("click", close); });

    doc.addEventListener("keydown", function (e) {
      if (e.key === "Escape") close();
    });

    doc.addEventListener("click", function (e) {
      if (!nav.classList.contains("is-open")) return;
      if (!nav.contains(e.target) && !toggle.contains(e.target)) close();
    });

    window.addEventListener("resize", function () {
      if (window.innerWidth > 860) close();
    });
  }

  /* ---------- header + reading progress ---------- */
  function initScrollChrome() {
    var header = $(".site-header");
    var progress = $("#scrollProgress");

    function onScroll() {
      var y = window.scrollY || doc.documentElement.scrollTop;
      if (header) header.classList.toggle("is-scrolled", y > 8);

      if (progress) {
        var h = doc.documentElement.scrollHeight - window.innerHeight;
        var pct = h > 0 ? Math.min(1, Math.max(0, y / h)) : 0;
        progress.style.width = (pct * 100).toFixed(2) + "%";
      }
    }

    window.addEventListener("scroll", onScroll, { passive: true });
    window.addEventListener("resize", onScroll);
    onScroll();
  }

  /* ---------- table of contents scrollspy ---------- */
  function initToc() {
    var toc = $(".toc nav");
    if (!toc) return;

    var links = $$("a[href^='#']", toc);
    var targets = links
      .map(function (a) { return doc.getElementById(a.getAttribute("href").slice(1)); })
      .filter(Boolean);
    if (!targets.length) return;

    var ticking = false;

    function update() {
      ticking = false;
      var offset = (parseInt(getComputedStyle(root).getPropertyValue("--header-h"), 10) || 72) + 40;
      var current = targets[0];

      for (var i = 0; i < targets.length; i++) {
        if (targets[i].getBoundingClientRect().top <= offset) current = targets[i];
      }

      links.forEach(function (a) {
        var active = a.getAttribute("href") === "#" + current.id;
        a.classList.toggle("is-active", active);
        if (active) a.setAttribute("aria-current", "true");
        else a.removeAttribute("aria-current");
      });
    }

    function request() {
      if (ticking) return;
      ticking = true;
      window.requestAnimationFrame(update);
    }

    window.addEventListener("scroll", request, { passive: true });
    window.addEventListener("resize", request);
    update();
  }

  /* ---------- copy code ---------- */
  function initCopyButtons() {
    $$(".code").forEach(function (block) {
      var pre = $("pre", block);
      if (!pre) return;

      var head = $(".code-head", block);
      if (!head) return;

      var btn = doc.createElement("button");
      btn.type = "button";
      btn.className = "copy-btn";
      btn.textContent = "复制";
      btn.setAttribute("aria-label", "复制代码");

      btn.addEventListener("click", function () {
        var text = pre.innerText;
        function done() {
          btn.textContent = "已复制";
          btn.classList.add("is-copied");
          window.setTimeout(function () {
            btn.textContent = "复制";
            btn.classList.remove("is-copied");
          }, 1600);
        }

        if (navigator.clipboard && window.isSecureContext) {
          navigator.clipboard.writeText(text).then(done).catch(fallback);
        } else {
          fallback();
        }

        function fallback() {
          var ta = doc.createElement("textarea");
          ta.value = text;
          ta.setAttribute("readonly", "");
          ta.style.position = "fixed";
          ta.style.top = "-1000px";
          doc.body.appendChild(ta);
          ta.select();
          try { doc.execCommand("copy"); done(); } catch (e) { /* noop */ }
          doc.body.removeChild(ta);
        }
      });

      head.appendChild(btn);
    });
  }

  /* ---------- footer year ---------- */
  function initYear() {
    $$("[data-year]").forEach(function (el) {
      el.textContent = String(new Date().getFullYear());
    });
  }

  /* ---------- boot ---------- */
  function boot() {
    initTheme();
    initMenu();
    initScrollChrome();
    initToc();
    initCopyButtons();
    initYear();
  }

  if (doc.readyState === "loading") doc.addEventListener("DOMContentLoaded", boot);
  else boot();
})();
