(() => {
  const progress = document.querySelector('.scroll-progress');
  const setProgress = () => {
    if (!progress) return;
    const doc = document.documentElement;
    const max = doc.scrollHeight - doc.clientHeight;
    progress.style.width = (max > 0 ? (doc.scrollTop / max) * 100 : 0) + '%';
  };
  let ticking = false;
  window.addEventListener('scroll', () => {
    if (ticking) return;
    ticking = true;
    requestAnimationFrame(() => { setProgress(); ticking = false; });
  }, { passive: true });
  window.addEventListener('resize', setProgress);
  setProgress();

  document.querySelectorAll('[data-tabs]').forEach(root => {
    const buttons = [...root.querySelectorAll('[data-tab]')];
    const panels = [...root.querySelectorAll('[data-panel]')];
    if (!buttons.length || !panels.length) return;
    const activate = id => {
      buttons.forEach(btn => {
        const on = btn.dataset.tab === id;
        btn.setAttribute('aria-selected', on ? 'true' : 'false');
        btn.tabIndex = on ? 0 : -1;
      });
      panels.forEach(panel => { panel.hidden = panel.dataset.panel !== id; });
    };
    buttons.forEach((btn, i) => {
      btn.addEventListener('click', () => activate(btn.dataset.tab));
      btn.addEventListener('keydown', ev => {
        if (ev.key !== 'ArrowRight' && ev.key !== 'ArrowLeft') return;
        ev.preventDefault();
        const dir = ev.key === 'ArrowRight' ? 1 : -1;
        const next = buttons[(i + dir + buttons.length) % buttons.length];
        next.focus();
        activate(next.dataset.tab);
      });
    });
    activate((buttons.find(b => b.getAttribute('aria-selected') === 'true') || buttons[0]).dataset.tab);
  });

  document.querySelectorAll('[data-runner]').forEach(root => {
    const btn = root.querySelector('[data-run]');
    const status = root.querySelector('[data-run-status]');
    const steps = [...root.querySelectorAll('[data-flow-step]')];
    if (!btn || !steps.length) return;
    let timer = null;
    const reset = () => {
      clearInterval(timer); timer = null;
      steps.forEach(step => step.classList.remove('is-active', 'is-done'));
      btn.disabled = false;
      btn.textContent = '运行一次模拟';
      if (status) status.textContent = '等待启动';
    };
    btn.addEventListener('click', () => {
      reset();
      let index = 0;
      btn.disabled = true;
      btn.textContent = '运行中…';
      if (status) status.textContent = '正在按节拍演示';
      steps[0].classList.add('is-active');
      timer = setInterval(() => {
        steps[index].classList.remove('is-active');
        steps[index].classList.add('is-done');
        index += 1;
        if (index >= steps.length) {
          clearInterval(timer); timer = null;
          btn.disabled = false;
          btn.textContent = '重新运行';
          if (status) status.textContent = '流程完成';
          return;
        }
        steps[index].classList.add('is-active');
      }, 420);
    });
  });
})();
