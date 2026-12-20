/* HtmlLog 站点小增强：进度条、入场动画、代码复制、返回顶部、状态胶囊 */
(function () {
  var doc = document;
  function ready(fn) {
    if (doc.readyState === 'loading') doc.addEventListener('DOMContentLoaded', fn);
    else fn();
  }

  ready(function () {
    /* 顶部滚动进度条 */
    var rp = doc.getElementById('rp');
    if (!rp) {
      rp = doc.createElement('div');
      rp.id = 'rp';
      doc.body.appendChild(rp);
    }
    function onScroll() {
      var h = doc.documentElement;
      var max = h.scrollHeight - h.clientHeight;
      rp.style.width = (max > 0 ? (h.scrollTop / max) * 100 : 0) + '%';
      if (tt) tt.classList.toggle('on', h.scrollTop > 600);
    }
    doc.addEventListener('scroll', onScroll, { passive: true });
    onScroll();

    /* 返回顶部 */
    var tt = doc.createElement('button');
    tt.className = 'to-top';
    tt.type = 'button';
    tt.title = '返回顶部';
    tt.setAttribute('aria-label', '返回顶部');
    tt.textContent = '⤒';
    tt.addEventListener('click', function () {
      window.scrollTo({ top: 0, behavior: 'smooth' });
    });
    doc.body.appendChild(tt);

    /* 入场动画：给主要内容块加 .reveal，进入视口后点亮 */
    var reduce = window.matchMedia && window.matchMedia('(prefers-reduced-motion: reduce)').matches;
    var els = doc.querySelectorAll('.entry, .card, .maker .m, .shots figure, .cta, .term, .grid');
    if (!reduce && 'IntersectionObserver' in window) {
      var io = new IntersectionObserver(function (entries) {
        entries.forEach(function (e) {
          if (e.isIntersecting) {
            e.target.classList.add('in');
            io.unobserve(e.target);
          }
        });
      }, { rootMargin: '0px 0px -40px 0px', threshold: 0.02 });
      els.forEach(function (el) {
        if (el.closest('.entry') && el !== el.closest('.entry')) return;
        el.classList.add('reveal');
        io.observe(el);
      });
    }

    /* 代码块复制按钮 */
    doc.querySelectorAll('pre').forEach(function (pre) {
      if (pre.querySelector('.cp')) return;
      var btn = doc.createElement('button');
      btn.className = 'cp';
      btn.type = 'button';
      btn.textContent = '复制';
      btn.addEventListener('click', function () {
        var code = pre.querySelector('code');
        var text = (code || pre).innerText || '';
        function done(ok) {
          btn.textContent = ok ? '已复制' : '复制失败';
          setTimeout(function () { btn.textContent = '复制'; }, 1400);
        }
        if (navigator.clipboard && navigator.clipboard.writeText) {
          navigator.clipboard.writeText(text).then(function () { done(true); }, function () { done(false); });
        } else {
          try {
            var ta = doc.createElement('textarea');
            ta.value = text;
            ta.style.position = 'fixed';
            ta.style.opacity = '0';
            doc.body.appendChild(ta);
            ta.select();
            var ok = doc.execCommand('copy');
            doc.body.removeChild(ta);
            done(ok);
          } catch (err) { done(false); }
        }
      });
      pre.appendChild(btn);
    });
  });
})();
