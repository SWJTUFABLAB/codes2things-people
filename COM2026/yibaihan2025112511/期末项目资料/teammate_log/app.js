/* 课程日志公共交互：阅读进度、图片灯箱、标题锚点、回到顶部、滚动渐入 */
(function () {
  'use strict';

  var reduceMotion = window.matchMedia &&
    window.matchMedia('(prefers-reduced-motion: reduce)').matches;

  /* ---------- 阅读进度条 ---------- */
  var progress = document.createElement('div');
  progress.className = 'reading-progress';
  progress.setAttribute('aria-hidden', 'true');
  var progressBar = document.createElement('span');
  progress.appendChild(progressBar);
  document.body.insertBefore(progress, document.body.firstChild);

  function updateProgress() {
    var doc = document.documentElement;
    var max = doc.scrollHeight - window.innerHeight;
    var ratio = max > 0 ? Math.min(1, Math.max(0, window.scrollY / max)) : 0;
    progressBar.style.width = (ratio * 100).toFixed(2) + '%';
  }

  /* ---------- 回到顶部 ---------- */
  var toTop = document.createElement('button');
  toTop.type = 'button';
  toTop.className = 'to-top';
  toTop.setAttribute('aria-label', '回到页面顶部');
  toTop.textContent = '↑';
  document.body.appendChild(toTop);

  toTop.addEventListener('click', function () {
    window.scrollTo({ top: 0, behavior: reduceMotion ? 'auto' : 'smooth' });
  });

  function updateTopButton() {
    toTop.classList.toggle('show', window.scrollY > 420);
  }

  var ticking = false;
  function onScroll() {
    if (ticking) return;
    ticking = true;
    window.requestAnimationFrame(function () {
      updateProgress();
      updateTopButton();
      ticking = false;
    });
  }
  window.addEventListener('scroll', onScroll, { passive: true });
  window.addEventListener('resize', onScroll, { passive: true });
  updateProgress();
  updateTopButton();

  /* ---------- 二级标题锚点 ---------- */
  var headings = document.querySelectorAll('h2');
  var pageName = (location.pathname.split('/').pop() || 'page').replace(/\.html?$/, '');
  headings.forEach(function (heading, index) {
    if (heading.closest('.lightbox')) return;
    if (!heading.id) heading.id = pageName + '-section-' + (index + 1);
    heading.style.scrollMarginTop = '84px';

    var anchor = document.createElement('a');
    anchor.className = 'heading-anchor';
    anchor.href = '#' + heading.id;
    anchor.textContent = '#';
    anchor.setAttribute('aria-label', '复制并定位到本小节');
    heading.appendChild(anchor);
  });

  /* ---------- 图片灯箱（被链接包裹的图片不拦截） ---------- */
  var lightbox = document.createElement('div');
  lightbox.className = 'lightbox';
  lightbox.setAttribute('role', 'dialog');
  lightbox.setAttribute('aria-modal', 'true');
  lightbox.innerHTML =
    '<button type="button" class="lightbox-close" aria-label="关闭大图">×</button>' +
    '<img alt="">' +
    '<div class="lightbox-caption"></div>';
  document.body.appendChild(lightbox);

  var lightboxImg = lightbox.querySelector('img');
  var lightboxCaption = lightbox.querySelector('.lightbox-caption');
  var closeButton = lightbox.querySelector('.lightbox-close');
  var lastFocused = null;
  var previousOverflow = '';

  function openLightbox(img) {
    lastFocused = document.activeElement;
    lightboxImg.src = img.currentSrc || img.src;
    lightboxImg.alt = img.alt || '';

    var figure = img.closest('figure');
    var captionNode = figure ? figure.querySelector('figcaption') : null;
    lightboxCaption.textContent = captionNode ? captionNode.textContent.trim() : (img.alt || '');

    previousOverflow = document.body.style.overflow;
    document.body.style.overflow = 'hidden';
    lightbox.classList.add('open');
    closeButton.focus();
  }

  function closeLightbox() {
    lightbox.classList.remove('open');
    document.body.style.overflow = previousOverflow;
    if (lastFocused && typeof lastFocused.focus === 'function') lastFocused.focus();
  }

  document.addEventListener('click', function (event) {
    var img = event.target.closest ? event.target.closest('img') : null;
    if (!img || !document.body.contains(img)) return;
    if (img.closest('.lightbox') || img.closest('a[href]') || img.closest('video')) return;
    if (!img.complete || img.naturalWidth === 0) return;
    event.preventDefault();
    openLightbox(img);
  });

  closeButton.addEventListener('click', closeLightbox);
  lightbox.addEventListener('click', function (event) {
    if (event.target === lightbox) closeLightbox();
  });
  document.addEventListener('keydown', function (event) {
    if (event.key === 'Escape' && lightbox.classList.contains('open')) closeLightbox();
  });

  /* ---------- 滚动渐入 ---------- */
  var revealSelector = 'h2, .facts, table, figure, .callout, .video-frame, pre';
  var revealNodes = Array.prototype.slice.call(document.querySelectorAll(revealSelector));

  if (reduceMotion || !('IntersectionObserver' in window)) {
    revealNodes.forEach(function (node) { node.classList.add('in-view'); });
  } else {
    revealNodes.forEach(function (node) { node.classList.add('reveal'); });

    var observer = new IntersectionObserver(function (entries) {
      entries.forEach(function (entry) {
        if (entry.isIntersecting) {
          entry.target.classList.add('in-view');
          observer.unobserve(entry.target);
        }
      });
    }, { threshold: 0.06, rootMargin: '0px 0px -24px 0px' });

    revealNodes.forEach(function (node) { observer.observe(node); });

    // 兜底：300ms 后若浏览器未触发观察，也保证内容可见。
    window.setTimeout(function () {
      revealNodes.forEach(function (node) { node.classList.add('in-view'); });
    }, 1200);
  }
})();
