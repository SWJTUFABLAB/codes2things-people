/* 从代码到实物 · HTMLLog
   轻量交互：主题切换、阅读进度、回到顶部。无外部依赖，可直接从 file:// 打开。 */

(function () {
  'use strict';

  var root = document.documentElement;
  var themeBtn = document.querySelector('[data-theme-toggle]');

  function syncThemeButton() {
    if (!themeBtn) return;
    var isDark = root.dataset.theme === 'dark';
    themeBtn.setAttribute('aria-pressed', String(isDark));
    themeBtn.setAttribute('aria-label', isDark ? '切换为浅色' : '切换为深色');
    themeBtn.setAttribute('title', isDark ? '切换为浅色' : '切换为深色');
  }

  syncThemeButton();

  if (themeBtn) {
    themeBtn.addEventListener('click', function () {
      var next = root.dataset.theme === 'dark' ? 'light' : 'dark';
      if (next === 'dark') {
        root.dataset.theme = 'dark';
      } else {
        delete root.dataset.theme;
      }
      try { localStorage.setItem('c2t-theme', next); } catch (e) {}
      syncThemeButton();
    });
  }

  /* ---------- 阅读进度 ---------- */
  var bar = document.querySelector('.progress');
  if (bar) {
    var updateBar = function () {
      var doc = document.documentElement;
      var max = doc.scrollHeight - doc.clientHeight;
      var pct = max > 0 ? (doc.scrollTop / max) * 100 : 0;
      bar.style.width = pct.toFixed(1) + '%';
    };
    updateBar();
    window.addEventListener('scroll', updateBar, { passive: true });
    window.addEventListener('resize', updateBar);
  }

  /* ---------- 回到顶部 ---------- */
  var toTop = document.querySelector('.totop');
  if (toTop) {
    var toggleTop = function () {
      var show = window.scrollY > 520;
      toTop.classList.toggle('is-on', show);
      toTop.setAttribute('aria-hidden', String(!show));
      toTop.tabIndex = show ? 0 : -1;
    };
    toggleTop();
    window.addEventListener('scroll', toggleTop, { passive: true });
    toTop.addEventListener('click', function () {
      window.scrollTo({ top: 0, behavior: 'smooth' });
    });
  }
})();
