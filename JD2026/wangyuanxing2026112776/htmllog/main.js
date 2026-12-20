/* HTMLLog · 交互脚本（无依赖）
   1) 深浅色切换  2) 移动端导航  3) 顶栏滚动态  4) 自动目录与高亮
   5) 滚动显现    6) 图片灯箱  7) 页脚年份 */
(function () {
  'use strict';
  var root = document.documentElement;

  /* ---------- 1. 主题切换 ---------- */
  var themeBtn = document.getElementById('themeBtn');
  function syncThemeBtn() {
    if (!themeBtn) return;
    var dark = root.getAttribute('data-theme') === 'dark';
    themeBtn.setAttribute('aria-label', dark ? '切换到浅色模式' : '切换到深色模式');
    themeBtn.setAttribute('title', dark ? '切换到浅色模式' : '切换到深色模式');
  }
  syncThemeBtn();
  if (themeBtn) {
    themeBtn.addEventListener('click', function () {
      var next = root.getAttribute('data-theme') === 'dark' ? 'light' : 'dark';
      root.setAttribute('data-theme', next);
      try { localStorage.setItem('htmllog-theme', next); } catch (e) {}
      syncThemeBtn();
    });
  }

  /* ---------- 2. 移动端导航 ---------- */
  var nav = document.getElementById('nav');
  var navToggle = document.getElementById('navToggle');
  function closeNav() {
    if (!nav || !navToggle) return;
    nav.classList.remove('is-open');
    navToggle.setAttribute('aria-expanded', 'false');
    document.body.classList.remove('no-scroll');
  }
  if (nav && navToggle) {
    navToggle.addEventListener('click', function () {
      var open = nav.classList.toggle('is-open');
      navToggle.setAttribute('aria-expanded', open ? 'true' : 'false');
      document.body.classList.toggle('no-scroll', open);
    });
    nav.addEventListener('click', function (e) {
      if (e.target.closest('a')) closeNav();
    });
  }

  /* ---------- 3. 顶栏滚动态 ---------- */
  var topbar = document.getElementById('topbar');
  function onScroll() {
    if (topbar) topbar.classList.toggle('is-scrolled', window.scrollY > 6);
  }
  onScroll();
  window.addEventListener('scroll', onScroll, { passive: true });

  /* ---------- 4. 自动目录 + 滚动高亮 ---------- */
  var toc = document.getElementById('toc');
  var heads = Array.prototype.slice.call(document.querySelectorAll('.prose h2'));
  if (toc && heads.length) {
    var title = document.createElement('h4');
    title.textContent = '本页目录';
    var list = document.createElement('div');
    var links = [];
    heads.forEach(function (h, i) {
      if (!h.id) h.id = 'sec-' + (i + 1);
      var a = document.createElement('a');
      a.href = '#' + h.id;
      a.textContent = h.textContent.trim();
      list.appendChild(a);
      links.push(a);
    });
    toc.appendChild(title);
    toc.appendChild(list);

    function setActive(id) {
      links.forEach(function (a) {
        a.classList.toggle('is-active', a.getAttribute('href') === '#' + id);
      });
    }
    if ('IntersectionObserver' in window) {
      var spy = new IntersectionObserver(function (entries) {
        entries.forEach(function (en) {
          if (en.isIntersecting) setActive(en.target.id);
        });
      }, { rootMargin: '-96px 0px -68% 0px', threshold: 0 });
      heads.forEach(function (h) { spy.observe(h); });
    }
    setActive(heads[0].id);
  }

  /* ---------- 5. 滚动显现 ---------- */
  var revealEls = Array.prototype.slice.call(document.querySelectorAll('.reveal, .stagger'));
  if (revealEls.length) {
    if ('IntersectionObserver' in window) {
      var ro = new IntersectionObserver(function (entries, ob) {
        entries.forEach(function (en) {
          if (en.isIntersecting) {
            en.target.classList.add('in');
            ob.unobserve(en.target);
          }
        });
      }, { rootMargin: '0px 0px -6% 0px', threshold: 0.04 });
      revealEls.forEach(function (el) { ro.observe(el); });
    } else {
      revealEls.forEach(function (el) { el.classList.add('in'); });
    }
    /* 兜底：无论观察器是否触发，1.2 秒后全部显示，绝不留下空白 */
    setTimeout(function () {
      revealEls.forEach(function (el) { el.classList.add('in'); });
    }, 1200);
  }

  /* ---------- 6. 图片灯箱 ---------- */
  var zoomables = Array.prototype.slice.call(document.querySelectorAll('figure.single img, figure.gallery img'));
  var lb = null;
  function captionOf(img) {
    var fig = img.closest('figure');
    var cap = fig ? fig.querySelector('figcaption') : null;
    return cap ? cap.textContent.trim() : (img.getAttribute('alt') || '');
  }
  function openLB(img) {
    if (!lb) {
      lb = document.createElement('div');
      lb.className = 'lightbox';
      lb.setAttribute('role', 'dialog');
      lb.setAttribute('aria-modal', 'true');
      lb.setAttribute('aria-label', '图片预览');
      lb.innerHTML =
        '<button class="lightbox__close" type="button" aria-label="关闭预览">&times;</button>' +
        '<figure><img alt=""><figcaption></figcaption></figure>';
      document.body.appendChild(lb);
      lb.addEventListener('click', function (e) {
        if (e.target === lb || e.target.closest('.lightbox__close')) closeLB();
      });
    }
    var big = lb.querySelector('img');
    big.src = img.currentSrc || img.src;
    big.alt = img.getAttribute('alt') || '';
    lb.querySelector('figcaption').textContent = captionOf(img);
    lb.classList.add('is-open');
    document.body.classList.add('no-scroll');
  }
  function closeLB() {
    if (!lb) return;
    lb.classList.remove('is-open');
    document.body.classList.remove('no-scroll');
  }
  document.addEventListener('keydown', function (e) {
    if (e.key === 'Escape') { closeLB(); closeNav(); }
  });
  zoomables.forEach(function (img) {
    img.setAttribute('tabindex', '0');
    img.setAttribute('role', 'button');
    img.setAttribute('aria-label', '点击放大查看：' + (img.getAttribute('alt') || '图片'));
    img.addEventListener('click', function () { openLB(img); });
    img.addEventListener('keydown', function (e) {
      if (e.key === 'Enter' || e.key === ' ') { e.preventDefault(); openLB(img); }
    });
  });

  /* ---------- 7. 页脚年份 ---------- */
  var yearEls = document.querySelectorAll('[data-year]');
  Array.prototype.forEach.call(yearEls, function (el) { el.textContent = String(new Date().getFullYear()); });
})();
