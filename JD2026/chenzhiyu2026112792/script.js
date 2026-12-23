(() => {
  document.documentElement.classList.add('js');
  const header = document.querySelector('.site-header');
  const bar = document.getElementById('progressBar');
  const onScroll = () => {
    if (header) header.classList.toggle('scrolled', window.scrollY > 10);
    if (bar) {
      const max = document.documentElement.scrollHeight - window.innerHeight;
      const pct = max > 0 ? Math.min(100, Math.max(0, (window.scrollY / max) * 100)) : 0;
      bar.style.width = pct.toFixed(2) + '%';
    }
  };
  document.addEventListener('scroll', onScroll, { passive: true });
  onScroll();

  const reduce = window.matchMedia && window.matchMedia('(prefers-reduced-motion: reduce)').matches;
  const hero = document.querySelector('.hero');
  if (hero && !reduce) {
    hero.addEventListener('pointermove', (e) => {
      const r = hero.getBoundingClientRect();
      hero.style.setProperty('--mx', (((e.clientX - r.left) / r.width) * 100).toFixed(1) + '%');
      hero.style.setProperty('--my', (((e.clientY - r.top) / r.height) * 100).toFixed(1) + '%');
    });
  }

  const copyText = (text) => {
    if (navigator.clipboard && window.isSecureContext) {
      return navigator.clipboard.writeText(text);
    }
    return new Promise((resolve, reject) => {
      const ta = document.createElement('textarea');
      ta.value = text;
      ta.setAttribute('readonly', '');
      ta.style.position = 'fixed';
      ta.style.opacity = '0';
      document.body.appendChild(ta);
      ta.select();
      try { document.execCommand('copy') ? resolve() : reject(new Error('copy failed')); }
      catch (err) { reject(err); }
      finally { document.body.removeChild(ta); }
    });
  };
  document.addEventListener('click', (e) => {
    const btn = e.target.closest('.code-copy');
    if (!btn) return;
    const card = btn.closest('.code-card');
    const code = card && card.querySelector('.code-pre code');
    if (!code) return;
    copyText(code.textContent).then(() => {
      const old = btn.textContent;
      btn.textContent = '已复制';
      btn.classList.add('done');
      clearTimeout(btn._t);
      btn._t = setTimeout(() => {
        btn.textContent = old;
        btn.classList.remove('done');
      }, 1600);
    }).catch(() => {
      btn.textContent = '请手动复制';
      clearTimeout(btn._t);
      btn._t = setTimeout(() => { btn.textContent = '复制'; }, 1800);
    });
  });
})();
