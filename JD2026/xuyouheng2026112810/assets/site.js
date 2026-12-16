/* 徐有恒 · HTMLLog — progressive enhancement */
(function () {
  "use strict";

  const root = document.documentElement;
  const storageKey = "xyh-htmllog-theme";

  /* ---------- theme ---------- */
  const themeBtn = document.querySelector("[data-theme-toggle]");
  function readTheme() {
    try {
      const queryTheme = new URLSearchParams(window.location.search).get("theme");
      if (queryTheme === "light" || queryTheme === "dark") return queryTheme;
      return localStorage.getItem(storageKey);
    } catch (e) {
      return null;
    }
  }
  function applyTheme(theme) {
    if (theme === "dark" || theme === "light") {
      root.setAttribute("data-theme", theme);
    } else {
      root.removeAttribute("data-theme");
    }
    if (themeBtn) {
      const isDark = root.getAttribute("data-theme") === "dark" ||
        (!root.hasAttribute("data-theme") && window.matchMedia("(prefers-color-scheme: dark)").matches);
      themeBtn.setAttribute("aria-label", isDark ? "切换到浅色模式" : "切换到深色模式");
      themeBtn.setAttribute("title", isDark ? "切换到浅色模式" : "切换到深色模式");
    }
  }
  applyTheme(readTheme());
  if (themeBtn) {
    themeBtn.addEventListener("click", function () {
      const current = root.getAttribute("data-theme") ||
        (window.matchMedia("(prefers-color-scheme: dark)").matches ? "dark" : "light");
      const next = current === "dark" ? "light" : "dark";
      applyTheme(next);
      try {
        localStorage.setItem(storageKey, next);
      } catch (e) {
        /* ignore */
      }
    });
  }

  /* ---------- mobile nav ---------- */
  const navToggle = document.querySelector("[data-nav-toggle]");
  const nav = document.getElementById("site-nav");
  if (navToggle && nav) {
    navToggle.addEventListener("click", function () {
      const open = nav.classList.toggle("is-open");
      navToggle.setAttribute("aria-expanded", String(open));
    });
    nav.addEventListener("click", function (event) {
      if (event.target.closest("a")) {
        nav.classList.remove("is-open");
        navToggle.setAttribute("aria-expanded", "false");
      }
    });
    document.addEventListener("keydown", function (event) {
      if (event.key === "Escape" && nav.classList.contains("is-open")) {
        nav.classList.remove("is-open");
        navToggle.setAttribute("aria-expanded", "false");
        navToggle.focus();
      }
    });
  }

  /* ---------- reading progress ---------- */
  const progress = document.getElementById("progress-bar");
  if (progress) {
    let ticking = false;
    function updateProgress() {
      const doc = document.documentElement;
      const max = doc.scrollHeight - window.innerHeight;
      const pct = max > 0 ? Math.min(100, Math.max(0, (window.scrollY / max) * 100)) : 0;
      progress.style.width = pct + "%";
      ticking = false;
    }
    window.addEventListener("scroll", function () {
      if (!ticking) {
        ticking = true;
        window.requestAnimationFrame(updateProgress);
      }
    }, { passive: true });
    window.addEventListener("resize", updateProgress);
    updateProgress();
  }

  /* ---------- copy code ---------- */
  function copyText(text) {
    if (navigator.clipboard && window.isSecureContext) {
      return navigator.clipboard.writeText(text);
    }
    return new Promise(function (resolve, reject) {
      const area = document.createElement("textarea");
      area.value = text;
      area.setAttribute("readonly", "");
      area.style.position = "fixed";
      area.style.top = "-999px";
      document.body.appendChild(area);
      area.select();
      try {
        document.execCommand("copy") ? resolve() : reject(new Error("copy failed"));
      } catch (e) {
        reject(e);
      } finally {
        document.body.removeChild(area);
      }
    });
  }
  document.querySelectorAll(".copy-btn").forEach(function (btn) {
    btn.addEventListener("click", function () {
      const block = btn.closest(".code-block, .led-demo");
      const code = block ? block.querySelector("pre, code") : null;
      if (!code) return;
      const original = btn.textContent;
      copyText(code.innerText).then(function () {
        btn.textContent = "已复制";
      }).catch(function () {
        btn.textContent = "复制失败";
      }).finally(function () {
        window.setTimeout(function () {
          btn.textContent = original;
        }, 1600);
      });
    });
  });

  /* ---------- table of contents scrollspy ---------- */
  const tocLinks = Array.from(document.querySelectorAll(".toc a"));
  if (tocLinks.length && "IntersectionObserver" in window) {
    const map = new Map();
    tocLinks.forEach(function (link) {
      const id = link.getAttribute("href");
      if (id && id.charAt(0) === "#") {
        const heading = document.getElementById(id.slice(1));
        if (heading) map.set(heading, link);
      }
    });
    const visible = new Set();
    const observer = new IntersectionObserver(function (entries) {
      entries.forEach(function (entry) {
        if (entry.isIntersecting) visible.add(entry.target);
        else visible.delete(entry.target);
      });
      tocLinks.forEach(function (link) { link.classList.remove("is-active"); });
      const first = Array.from(map.keys()).filter(function (heading) {
        return visible.has(heading);
      })[0];
      if (first) {
        const link = map.get(first);
        if (link) link.classList.add("is-active");
      }
    }, { rootMargin: "-15% 0px -70% 0px", threshold: 0 });
    map.forEach(function (link, heading) { observer.observe(heading); });
  }

  /* ---------- image lightbox ---------- */
  const zoomables = Array.from(document.querySelectorAll(".zoomable"));
  if (zoomables.length) {
    const overlay = document.createElement("div");
    overlay.className = "lightbox";
    overlay.setAttribute("role", "dialog");
    overlay.setAttribute("aria-modal", "true");
    overlay.setAttribute("aria-label", "图片预览");
    overlay.innerHTML =
      '<button class="lightbox-close" type="button" aria-label="关闭预览">×</button>' +
      '<div class="lightbox-inner"><img alt=""><p class="lightbox-caption"></p></div>';
    document.body.appendChild(overlay);
    const overlayImg = overlay.querySelector("img");
    const overlayCaption = overlay.querySelector(".lightbox-caption");
    const closeBtn = overlay.querySelector(".lightbox-close");
    let lastFocus = null;

    function closeLightbox() {
      overlay.classList.remove("is-open");
      document.body.classList.remove("no-scroll");
      if (lastFocus && typeof lastFocus.focus === "function") lastFocus.focus();
    }
    function openLightbox(img) {
      lastFocus = img;
      overlayImg.src = img.currentSrc || img.src;
      overlayImg.alt = img.alt || "";
      const fig = img.closest("figure");
      const caption = fig ? fig.querySelector("figcaption") : null;
      overlayCaption.textContent = caption ? caption.innerText : (img.alt || "");
      overlay.classList.add("is-open");
      document.body.classList.add("no-scroll");
      closeBtn.focus();
    }
    zoomables.forEach(function (img) {
      img.classList.add("zoomable");
      img.setAttribute("role", "button");
      img.setAttribute("tabindex", "0");
      img.setAttribute("aria-label", "放大查看：" + (img.alt || "图片"));
      img.addEventListener("click", function () { openLightbox(img); });
      img.addEventListener("keydown", function (event) {
        if (event.key === "Enter" || event.key === " ") {
          event.preventDefault();
          openLightbox(img);
        }
      });
    });
    closeBtn.addEventListener("click", closeLightbox);
    overlay.addEventListener("click", function (event) {
      if (event.target === overlay) closeLightbox();
    });
    document.addEventListener("keydown", function (event) {
      if (event.key === "Escape" && overlay.classList.contains("is-open")) closeLightbox();
    });
  }

  /* ---------- blink demo ---------- */
  const blinkDemo = document.querySelector("[data-led-demo]");
  const blinkToggle = document.querySelector("[data-blink-toggle]");
  if (blinkDemo && blinkToggle) {
    blinkDemo.classList.add("is-running");
    blinkToggle.addEventListener("click", function () {
      const running = blinkDemo.classList.toggle("is-running");
      blinkToggle.textContent = running ? "暂停演示" : "运行演示";
      blinkToggle.setAttribute("aria-pressed", String(running));
    });
  }

  /* ---------- sys theme change (when user hasn't picked) ---------- */
  if (window.matchMedia) {
    const media = window.matchMedia("(prefers-color-scheme: dark)");
    const onChange = function () {
      if (!readTheme()) applyTheme(null);
    };
    if (typeof media.addEventListener === "function") media.addEventListener("change", onChange);
  }
})();
