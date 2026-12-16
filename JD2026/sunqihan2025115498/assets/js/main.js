/* ============================================================
   HTMLLog 站点脚本 —— 主题切换 + 自动生成页内目录
   无任何外部依赖；禁用 JS 时页面内容依然完整可读。
   ============================================================ */
(function () {
  'use strict';

  /* ---------- 1. 深色 / 浅色主题 ---------- */
  var KEY = 'htmllog-theme';
  var root = document.documentElement;

  function apply(theme) {
    root.setAttribute('data-theme', theme);
    var btn = document.querySelector('.theme-toggle');
    if (btn) {
      var dark = theme === 'dark';
      btn.textContent = dark ? '☀' : '☾';
      btn.setAttribute('aria-label', dark ? '切换到浅色模式' : '切换到深色模式');
      btn.setAttribute('title', dark ? '切换到浅色模式' : '切换到深色模式');
    }
  }

  var saved = null;
  try { saved = localStorage.getItem(KEY); } catch (e) { /* 隐私模式下忽略 */ }

  if (!saved) {
    saved = window.matchMedia && window.matchMedia('(prefers-color-scheme: dark)').matches
      ? 'dark' : 'light';
  }
  apply(saved);

  document.addEventListener('click', function (ev) {
    var btn = ev.target.closest && ev.target.closest('.theme-toggle');
    if (!btn) return;
    var next = root.getAttribute('data-theme') === 'dark' ? 'light' : 'dark';
    apply(next);
    try { localStorage.setItem(KEY, next); } catch (e) { /* 忽略 */ }
  });

  /* ---------- 2. 自动页内目录 ---------- */
  var slot = document.querySelector('[data-toc]');
  if (slot) {
    var heads = Array.prototype.slice.call(
      document.querySelectorAll('.prose h2')
    ).filter(function (h) { return !h.hasAttribute('data-no-toc'); });

    if (heads.length >= 3) {
      var nav = document.createElement('nav');
      nav.className = 'toc';
      nav.setAttribute('aria-label', '本页目录');

      var label = document.createElement('p');
      label.className = 'toc-title';
      label.textContent = '本页目录';
      nav.appendChild(label);

      var ol = document.createElement('ol');
      heads.forEach(function (h, i) {
        if (!h.id) h.id = 'sec-' + (i + 1);
        var li = document.createElement('li');
        var a = document.createElement('a');
        a.href = '#' + h.id;
        a.textContent = h.textContent.replace(/^\s*\d+(\.\d+)*\s*/, '');
        li.appendChild(a);
        ol.appendChild(li);
      });
      nav.appendChild(ol);
      slot.appendChild(nav);
    } else {
      slot.remove();
    }
  }
})();
