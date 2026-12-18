/* HTMLLog · 交互脚本：进度条 / 主题 / 目录 / 代码复制 / 图片灯箱 */
(function () {
  'use strict';

  var root = document.documentElement;
  var reduce = window.matchMedia('(prefers-reduced-motion: reduce)').matches;

  /* ---------- 主题 ---------- */
  var toggle = document.querySelector('.theme-toggle');
  function applyTheme(mode) {
    root.setAttribute('data-theme', mode);
    try { localStorage.setItem('htmllog-theme', mode); } catch (e) {}
    if (toggle) {
      toggle.setAttribute('aria-label', mode === 'dark' ? '切换到浅色主题' : '切换到深色主题');
      toggle.setAttribute('title', mode === 'dark' ? '浅色' : '深色');
    }
  }
  if (toggle) {
    toggle.addEventListener('click', function () {
      applyTheme(root.getAttribute('data-theme') === 'dark' ? 'light' : 'dark');
    });
  }

  /* ---------- 滚动进度 ---------- */
  var bar = document.querySelector('.progress__bar');
  var ticking = false;
  function updateProgress() {
    var doc = document.documentElement;
    var max = doc.scrollHeight - window.innerHeight;
    var p = max > 0 ? (window.scrollY / max) * 100 : 0;
    if (bar) bar.style.width = Math.min(100, Math.max(0, p)) + '%';
    ticking = false;
  }
  window.addEventListener('scroll', function () {
    if (!ticking) { ticking = true; window.requestAnimationFrame(updateProgress); }
  }, { passive: true });
  updateProgress();

  /* ---------- 入场动画 ---------- */
  var items = [].slice.call(document.querySelectorAll('.reveal'));
  if (reduce || !('IntersectionObserver' in window)) {
    items.forEach(function (el) { el.classList.add('in'); });
  } else {
    var io = new IntersectionObserver(function (entries) {
      entries.forEach(function (en) {
        if (en.isIntersecting) { en.target.classList.add('in'); io.unobserve(en.target); }
      });
    }, { rootMargin: '0px 0px -8% 0px', threshold: 0.05 });
    items.forEach(function (el) { io.observe(el); });
  }

  /* ---------- 目录 + 滚动高亮 ---------- */
  var prose = document.querySelector('.prose');
  var tocBox = document.querySelector('.toc');
  if (prose && tocBox) {
    var heads = [].slice.call(prose.querySelectorAll('h2, h3'));
    var list = document.createElement('div');
    heads.forEach(function (h, i) {
      if (!h.id) h.id = 'sec-' + (i + 1);
      var a = document.createElement('a');
      a.href = '#' + h.id;
      a.textContent = h.textContent.replace(/\s+/g, ' ').trim();
      if (h.tagName === 'H3') a.className = 'lvl3';
      list.appendChild(a);
    });
    var title = tocBox.querySelector('.toc__title');
    tocBox.innerHTML = '';
    if (title) tocBox.appendChild(title);
    tocBox.appendChild(list);

    var links = [].slice.call(tocBox.querySelectorAll('a'));
    if ('IntersectionObserver' in window) {
      var spy = new IntersectionObserver(function (entries) {
        entries.forEach(function (en) {
          if (!en.isIntersecting) return;
          links.forEach(function (l) { l.classList.toggle('active', l.getAttribute('href') === '#' + en.target.id); });
        });
      }, { rootMargin: '-12% 0px -70% 0px' });
      heads.forEach(function (h) { spy.observe(h); });
    }
  }

  /* ---------- 代码复制 ---------- */
  [].slice.call(document.querySelectorAll('.codeblock')).forEach(function (block) {
    var barEl = block.querySelector('.codeblock__bar');
    var code = block.querySelector('pre code');
    if (!barEl || !code || barEl.querySelector('.copy-btn')) return;
    var btn = document.createElement('button');
    btn.className = 'copy-btn';
    btn.type = 'button';
    btn.textContent = '复制';
    btn.addEventListener('click', function () {
      var text = code.innerText;
      var done = function () {
        btn.textContent = '已复制 ✓';
        setTimeout(function () { btn.textContent = '复制'; }, 1600);
      };
      if (navigator.clipboard && navigator.clipboard.writeText) {
        navigator.clipboard.writeText(text).then(done, function () { fallback(text, done); });
      } else { fallback(text, done); }
    });
    barEl.appendChild(btn);
  });
  function fallback(text, done) {
    var ta = document.createElement('textarea');
    ta.value = text;
    ta.style.position = 'fixed';
    ta.style.opacity = '0';
    document.body.appendChild(ta);
    ta.select();
    try { document.execCommand('copy'); done(); } catch (e) {}
    document.body.removeChild(ta);
  }

  /* ---------- 图片灯箱 ---------- */
  var box = document.createElement('div');
  box.className = 'lightbox';
  box.setAttribute('role', 'dialog');
  box.setAttribute('aria-label', '图片预览');
  box.innerHTML = '<button class="lightbox__close" type="button" aria-label="关闭">×</button><img alt="">';
  document.body.appendChild(box);
  var boxImg = box.querySelector('img');

  function openLightbox(src, alt) {
    boxImg.src = src;
    boxImg.alt = alt || '';
    box.classList.add('on');
    document.body.style.overflow = 'hidden';
  }
  function closeLightbox() {
    box.classList.remove('on');
    boxImg.removeAttribute('src');
    document.body.style.overflow = '';
  }
  [].slice.call(document.querySelectorAll('.prose figure img, .prose .figure__frame img')).forEach(function (img) {
    img.addEventListener('click', function () { openLightbox(img.src, img.alt); });
  });
  box.addEventListener('click', function (e) {
    if (e.target === box || e.target.classList.contains('lightbox__close')) closeLightbox();
  });
  document.addEventListener('keydown', function (e) {
    if (e.key === 'Escape' && box.classList.contains('on')) closeLightbox();
  });

  /* ---------- 当前周高亮：给本年页面的目录项加 active ---------- */
  var here = location.pathname.split('/').pop() || 'index.html';
  [].slice.call(document.querySelectorAll('.site-nav a')).forEach(function (a) {
    if (a.getAttribute('href') === here) a.setAttribute('aria-current', 'page');
  });
})();
