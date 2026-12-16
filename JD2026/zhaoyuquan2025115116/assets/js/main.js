/* 从代码到实物 · HTMLLog — small progressive-enhancement script.
   No dependencies, no network requests. Designed to work from file:// */

(function () {
  'use strict';

  var root = document.documentElement;

  /* ---------- theme toggle ---------- */
  var themeBtn = document.querySelector('[data-theme-toggle]');
  if (themeBtn) {
    themeBtn.addEventListener('click', function () {
      var next = root.dataset.theme === 'dark' ? 'light' : 'dark';
      root.dataset.theme = next;
      try { localStorage.setItem('c2t-theme', next); } catch (e) {}
      themeBtn.setAttribute('aria-pressed', String(next === 'dark'));
    });
  }

  /* ---------- reading progress ---------- */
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

  /* ---------- back to top ---------- */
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

  /* ---------- reveal on scroll ---------- */
  var reveals = document.querySelectorAll('.reveal');
  if (reveals.length) {
    if (!('IntersectionObserver' in window)) {
      Array.prototype.forEach.call(reveals, function (el) { el.classList.add('in'); });
    } else {
      var io = new IntersectionObserver(function (entries) {
        entries.forEach(function (entry) {
          if (entry.isIntersecting) {
            entry.target.classList.add('in');
            io.unobserve(entry.target);
          }
        });
      }, { rootMargin: '0px 0px -6% 0px', threshold: 0.04 });
      Array.prototype.forEach.call(reveals, function (el) { io.observe(el); });
    }
  }

  /* ---------- current year in footer ---------- */
  Array.prototype.forEach.call(document.querySelectorAll('[data-year]'), function (el) {
    el.textContent = String(new Date().getFullYear());
  });
})();
