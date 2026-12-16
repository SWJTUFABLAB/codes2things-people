/* 从代码到实物：造你所想 — 个人日志
   1. 深浅色主题切换（记忆在 localStorage）
   2. 文章阅读进度条
   两个功能都是渐进增强：脚本不运行，页面照常可读。 */
(function () {
  var root = document.documentElement;
  var btn = document.getElementById("themeToggle");
  var media = window.matchMedia ? window.matchMedia("(prefers-color-scheme: dark)") : null;

  function currentTheme() {
    if (root.dataset.theme) return root.dataset.theme;
    return media && media.matches ? "dark" : "light";
  }

  var ICON_MOON =
    '<svg viewBox="0 0 24 24" aria-hidden="true" focusable="false">' +
    '<path d="M20 14.5A8.5 8.5 0 0 1 9.5 4a8.5 8.5 0 1 0 10.5 10.5Z"/></svg>';
  var ICON_SUN =
    '<svg viewBox="0 0 24 24" aria-hidden="true" focusable="false">' +
    '<circle cx="12" cy="12" r="4"/>' +
    '<path d="M12 2v2M12 20v2M4.9 4.9l1.4 1.4M17.7 17.7l1.4 1.4M2 12h2M20 12h2M4.9 19.1l1.4-1.4M17.7 6.3l1.4-1.4"/></svg>';

  function paintButton() {
    if (!btn) return;
    var dark = currentTheme() === "dark";
    btn.innerHTML = dark ? ICON_SUN : ICON_MOON;
    var label = dark ? "切换到浅色主题" : "切换到深色主题";
    btn.setAttribute("aria-label", label);
    btn.title = label;
  }

  if (btn) {
    paintButton();
    btn.addEventListener("click", function () {
      var next = currentTheme() === "dark" ? "light" : "dark";
      root.dataset.theme = next;
      try {
        localStorage.setItem("theme", next);
      } catch (e) {}
      paintButton();
    });
    if (media) {
      if (media.addEventListener) media.addEventListener("change", paintButton);
      else if (media.addListener) media.addListener(paintButton);
    }
  }

  var bar = document.querySelector(".progress span");
  if (bar) {
    var tick = function () {
      var max = document.documentElement.scrollHeight - window.innerHeight;
      var pct = max > 0 ? (window.scrollY / max) * 100 : 0;
      bar.style.width = Math.min(100, Math.max(0, pct)).toFixed(1) + "%";
    };
    tick();
    window.addEventListener("scroll", tick, { passive: true });
    window.addEventListener("resize", tick);
  }
})();
