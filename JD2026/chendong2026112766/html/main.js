/* 陈东 · 个人日志 — 无依赖交互脚本 */
(function () {
  'use strict';

  var progress = document.getElementById('progress');
  var backTop = document.getElementById('backtop');
  var navLinks = Array.prototype.slice.call(document.querySelectorAll('.nav a[href^="#"]'));
  var sections = navLinks.map(function (link) {
    var id = link.getAttribute('href').slice(1);
    return document.getElementById(id);
  }).filter(Boolean);

  var ticking = false;
  function onScrollFrame() {
    var scrollY = window.scrollY || window.pageYOffset;
    var root = document.documentElement;
    var max = Math.max(1, root.scrollHeight - window.innerHeight);
    if (progress) progress.style.width = Math.min(100, (scrollY / max) * 100) + '%';

    if (backTop) backTop.classList.toggle('is-visible', scrollY > 640);

    var current = null;
    for (var i = 0; i < sections.length; i++) {
      var rect = sections[i].getBoundingClientRect();
      if (rect.top <= 150) current = sections[i].id;
    }
    if (!current && sections.length) current = sections[0].id;
    navLinks.forEach(function (link) {
      var active = link.getAttribute('href') === '#' + current;
      link.classList.toggle('is-active', active);
      if (active) link.setAttribute('aria-current', 'location');
      else link.removeAttribute('aria-current');
    });
    ticking = false;
  }
  function requestScrollFrame() {
    if (!ticking) {
      ticking = true;
      window.requestAnimationFrame(onScrollFrame);
    }
  }
  window.addEventListener('scroll', requestScrollFrame, { passive: true });
  window.addEventListener('resize', requestScrollFrame);
  onScrollFrame();

  if (backTop) {
    backTop.addEventListener('click', function () {
      window.scrollTo({ top: 0, behavior: 'smooth' });
    });
  }

  /* ---------- 图片灯箱 ---------- */
  var zoomButtons = Array.prototype.slice.call(document.querySelectorAll('.js-zoom'));
  var lightbox = document.getElementById('lightbox');
  var lbImg = document.getElementById('lb-img');
  var lbCaption = document.getElementById('lb-caption');
  var lbCount = document.getElementById('lb-count');
  var lbClose = document.getElementById('lb-close');
  var lbPrev = document.getElementById('lb-prev');
  var lbNext = document.getElementById('lb-next');
  var currentIndex = 0;
  var lastFocus = null;

  function captionOf(button) {
    return button.getAttribute('data-caption') ||
      (button.querySelector('img') ? button.querySelector('img').alt : '') || '';
  }
  function showImage(index) {
    if (!zoomButtons.length) return;
    currentIndex = (index + zoomButtons.length) % zoomButtons.length;
    var button = zoomButtons[currentIndex];
    var img = button.querySelector('img');
    if (!img) return;
    lbImg.src = button.getAttribute('data-full') || img.currentSrc || img.src;
    lbImg.alt = img.alt || captionOf(button);
    lbCaption.textContent = captionOf(button);
    lbCount.textContent = (currentIndex + 1) + ' / ' + zoomButtons.length + '　·　ESC 关闭，← → 切换';
  }
  function openLightbox(index, trigger) {
    if (!lightbox) return;
    lastFocus = trigger || document.activeElement;
    showImage(index);
    lightbox.hidden = false;
    document.body.style.overflow = 'hidden';
    if (lbClose) lbClose.focus();
  }
  function closeLightbox() {
    if (!lightbox || lightbox.hidden) return;
    lightbox.hidden = true;
    document.body.style.overflow = '';
    if (lastFocus && typeof lastFocus.focus === 'function') lastFocus.focus();
  }
  zoomButtons.forEach(function (button, index) {
    button.addEventListener('click', function () {
      openLightbox(index, button);
    });
  });
  if (lbClose) lbClose.addEventListener('click', closeLightbox);
  if (lbPrev) lbPrev.addEventListener('click', function () { showImage(currentIndex - 1); });
  if (lbNext) lbNext.addEventListener('click', function () { showImage(currentIndex + 1); });
  if (lightbox) {
    lightbox.addEventListener('click', function (event) {
      if (event.target === lightbox || event.target.classList.contains('lightbox-inner')) closeLightbox();
    });
  }
  document.addEventListener('keydown', function (event) {
    if (!lightbox || lightbox.hidden) return;
    if (event.key === 'Escape') {
      event.preventDefault();
      closeLightbox();
    } else if (event.key === 'ArrowLeft') {
      event.preventDefault();
      showImage(currentIndex - 1);
    } else if (event.key === 'ArrowRight') {
      event.preventDefault();
      showImage(currentIndex + 1);
    } else if (event.key === 'Tab') {
      var focusables = [lbClose, lbPrev, lbNext].filter(Boolean);
      var first = focusables[0];
      var last = focusables[focusables.length - 1];
      if (event.shiftKey && document.activeElement === first) {
        event.preventDefault();
        last.focus();
      } else if (!event.shiftKey && document.activeElement === last) {
        event.preventDefault();
        first.focus();
      }
    }
  });

  /* ---------- 代码复制 ---------- */
  function legacyCopy(text) {
    var area = document.createElement('textarea');
    area.value = text;
    area.setAttribute('readonly', '');
    area.style.position = 'fixed';
    area.style.left = '-9999px';
    document.body.appendChild(area);
    area.select();
    var ok = false;
    try { ok = document.execCommand('copy'); } catch (e) { ok = false; }
    document.body.removeChild(area);
    return ok;
  }
  document.querySelectorAll('.copy-btn').forEach(function (button) {
    button.addEventListener('click', function () {
      var block = button.closest('.code-block');
      if (!block) return;
      var code = block.querySelector('pre code');
      if (!code) return;
      var text = code.textContent;
      var done = function (ok) {
        var old = button.getAttribute('data-label') || button.textContent;
        button.setAttribute('data-label', old);
        button.textContent = ok ? '已复制' : '复制失败';
        button.classList.toggle('is-copied', ok);
        window.setTimeout(function () {
          button.textContent = old;
          button.classList.remove('is-copied');
        }, 1800);
      };
      if (navigator.clipboard && navigator.clipboard.writeText) {
        navigator.clipboard.writeText(text).then(function () { done(true); }, function () { done(legacyCopy(text)); });
      } else {
        done(legacyCopy(text));
      }
    });
  });
})();
