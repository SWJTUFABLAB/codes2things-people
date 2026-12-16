/* HTMLLog · 叶荣添 / 2026112807
   只做三件小事：图片放大、阅读进度、旧浏览器兜底。不依赖任何库。 */
(function () {
  'use strict';

  /* ---------- 阅读进度条 ---------- */
  var bar = document.createElement('div');
  bar.className = 'progress';
  document.body.appendChild(bar);

  function onScroll() {
    var h = document.documentElement;
    var max = h.scrollHeight - h.clientHeight;
    var p = max > 0 ? (h.scrollTop || document.body.scrollTop) / max : 0;
    bar.style.width = (p * 100).toFixed(1) + '%';
  }
  window.addEventListener('scroll', onScroll, { passive: true });
  onScroll();

  /* ---------- 图片放大 ---------- */
  var imgs = document.querySelectorAll('.prose figure img, .figure-card img');
  if (!imgs.length) return;

  var box = document.createElement('div');
  box.className = 'lightbox';
  box.setAttribute('role', 'dialog');
  box.setAttribute('aria-label', '放大查看图片');
  box.innerHTML = '<img alt=""><figcaption></figcaption>';
  document.body.appendChild(box);

  var big = box.querySelector('img');
  var cap = box.querySelector('figcaption');

  function close() {
    box.classList.remove('on');
    big.removeAttribute('src');
    document.body.style.overflow = '';
  }

  Array.prototype.forEach.call(imgs, function (img) {
    img.addEventListener('click', function () {
      var fig = img.closest('figure');
      var text = fig ? (fig.querySelector('figcaption') || {}).innerHTML || '' : '';
      big.src = img.currentSrc || img.src;
      big.alt = img.alt || '';
      cap.innerHTML = text;
      box.classList.add('on');
      document.body.style.overflow = 'hidden';
    });
  });

  box.addEventListener('click', close);
  document.addEventListener('keydown', function (e) {
    if (e.key === 'Escape') close();
  });
})();
