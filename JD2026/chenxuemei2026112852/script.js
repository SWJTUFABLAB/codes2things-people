(function () {
  // 顶部阅读进度条
  var line = document.createElement('div');
  line.className = 'topline';
  document.body.appendChild(line);

  // 回到顶部
  var btn = document.createElement('button');
  btn.className = 'toTop';
  btn.type = 'button';
  btn.title = '回到顶部';
  btn.setAttribute('aria-label', '回到顶部');
  btn.textContent = '↑';
  document.body.appendChild(btn);

  function onScroll() {
    var h = document.documentElement;
    var max = h.scrollHeight - h.clientHeight;
    var y = h.scrollTop || document.body.scrollTop;
    line.style.width = (max > 0 ? (y / max) * 100 : 0) + '%';
    btn.classList.toggle('show', y > 400);
  }
  window.addEventListener('scroll', onScroll, { passive: true });
  window.addEventListener('resize', onScroll);
  onScroll();

  btn.addEventListener('click', function () {
    window.scrollTo({ top: 0, behavior: 'smooth' });
  });

  // 图片点击放大，点击空白处或按 Esc 关闭
  var box = null;
  function close() {
    if (box) { box.remove(); box = null; document.body.style.overflow = ''; }
  }
  Array.prototype.forEach.call(document.querySelectorAll('.card img'), function (img) {
    img.addEventListener('click', function () {
      box = document.createElement('div');
      box.className = 'lightbox';
      var big = new Image();
      big.src = img.src;
      big.alt = img.alt || '';
      box.appendChild(big);
      box.addEventListener('click', close);
      document.body.appendChild(box);
      document.body.style.overflow = 'hidden';
    });
  });
  document.addEventListener('keydown', function (e) {
    if (e.key === 'Escape') close();
  });
})();
