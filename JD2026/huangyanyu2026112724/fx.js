/* 光标：浅蓝四芒星（只在有鼠标的设备上启用） */
(function () {
  if (!window.matchMedia('(pointer: fine)').matches) return;
  if (window.matchMedia('(prefers-reduced-motion: reduce)').matches) return;

  document.documentElement.classList.add('fx-on');

  var star = document.createElement('div');
  star.className = 'cur-star';
  star.innerHTML =
    '<svg viewBox="0 0 24 24" aria-hidden="true">' +
    '<path d="M12 0 C 13.1 7.2, 16.8 10.9, 24 12 C 16.8 13.1, 13.1 16.8, 12 24 C 10.9 16.8, 7.2 13.1, 0 12 C 7.2 10.9, 10.9 7.2, 12 0 Z"/>' +
    '</svg>';
  document.body.appendChild(star);

  var x = window.innerWidth / 2, y = window.innerHeight / 2;
  var dbg = /^#c=(\d+),(\d+)$/.exec(location.hash);
  if (dbg) { x = +dbg[1]; y = +dbg[2]; }

  function place() {
    star.style.transform = 'translate(' + x + 'px,' + y + 'px) translate(-50%,-50%)';
  }
  place();

  if (!dbg) {
    window.addEventListener('mousemove', function (e) {
      x = e.clientX; y = e.clientY;
      place();
    }, { passive: true });
  }

  var hots = document.querySelectorAll('a, .card, .ph, button');
  for (var i = 0; i < hots.length; i++) {
    hots[i].addEventListener('mouseenter', function () { star.classList.add('is-hot'); });
    hots[i].addEventListener('mouseleave', function () { star.classList.remove('is-hot'); });
  }
})();
