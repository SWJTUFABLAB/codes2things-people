/* 阅读进度条 + 移动端目录收起 */
(function () {
  var bar = document.getElementById('progress');

  if (bar) {
    var update = function () {
      var doc = document.documentElement;
      var max = doc.scrollHeight - window.innerHeight;
      var y = window.scrollY || doc.scrollTop || 0;
      bar.style.transform = 'scaleX(' + (max > 0 ? Math.min(1, y / max) : 0) + ')';
    };

    update();
    window.addEventListener('scroll', update, { passive: true });
    window.addEventListener('resize', update);
  }

  var mobileToc = document.querySelector('.toc-mobile');

  if (mobileToc) {
    mobileToc.addEventListener('click', function (event) {
      if (event.target.closest('a')) {
        mobileToc.open = false;
      }
    });
  }
})();
