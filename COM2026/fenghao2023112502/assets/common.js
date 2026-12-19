/* ==========================================================================
   《从代码到实物》全站共用交互脚本
   功能：
   1. 自动渲染统一顶部多模块导航栏与高亮当前页面
   2. 自动渲染全屏图片灯箱（点击放大、键盘 Esc/左右切换）
   3. 代码块一键复制
   4. 大视频离线/未同步优雅降级提示
   ========================================================================== */

(function () {
  const MODULES = [
    { id: 'home',      label: '总览档案',      icon: '⌘',  path: 'index.html' },
    { id: '3d',        label: '3D 建模打印',   icon: '◩',  path: 'modules/3d-printing.html' },
    { id: 'soldering', label: '电子焊接',      icon: '⚡',  path: 'modules/soldering.html' },
    { id: 'eda',       label: 'EDA PCB',       icon: '⊞',  path: 'modules/eda-pcb.html' },
    { id: 'laser',     label: '激光雕刻',      icon: '✦',  path: 'modules/laser.html' },
    { id: 'arduino',   label: 'Arduino 8任务', icon: '◈',  path: 'modules/arduino.html' },
    { id: 'tetris',    label: '期中俄罗斯方块', icon: '▦',  path: 'modules/midterm-tetris.html' }
  ];

  function getPrefix() {
    return document.body.dataset.rootPrefix || '';
  }

  /* 1. 渲染顶部全局模块导航 */
  function renderGlobalNav() {
    const mount = document.getElementById('global-nav-mount');
    if (!mount) return;

    const currentId = document.body.dataset.page || 'home';
    const prefix = getPrefix();

    const linksHtml = MODULES.map(m => {
      const href = prefix + m.path;
      const activeClass = m.id === currentId ? ' active' : '';
      return `<a class="module-link${activeClass}" href="${href}"><span>${m.icon}</span><span>${m.label}</span></a>`;
    }).join('');

    mount.innerHTML = `
      <header class="global-nav">
        <div class="global-nav-inner">
          <a class="global-brand" href="${prefix}index.html">
            <span class="global-brand-dot"></span>
            <span>从代码到实物</span>
            <span class="global-brand-sub">冯昊 · 2026</span>
          </a>
          <nav class="module-switcher" aria-label="课程模块切换">
            ${linksHtml}
          </nav>
        </div>
      </header>
    `;

    // 若小屏横向滚动，自动将当前高亮模块滚入视口
    const activeEl = mount.querySelector('.module-link.active');
    if (activeEl && activeEl.scrollIntoView) {
      activeEl.scrollIntoView({ behavior: 'auto', inline: 'center', block: 'nearest' });
    }
  }

  /* 2. 渲染底部上一模块 / 返回总览 / 下一模块导航 */
  function renderModulePager() {
    const mount = document.getElementById('module-pager-mount');
    if (!mount) return;

    const currentId = document.body.dataset.page || 'home';
    const prefix = getPrefix();
    const idx = MODULES.findIndex(m => m.id === currentId);
    if (idx <= 0) return;

    const prevMod = MODULES[idx - 1];
    const nextMod = idx < MODULES.length - 1 ? MODULES[idx + 1] : MODULES[0];

    mount.innerHTML = `
      <nav class="module-pager" aria-label="模块顺序切换">
        <a class="pager-btn prev" href="${prefix + prevMod.path}">
          <span class="pager-label">← 上一模块</span>
          <span class="pager-title">${prevMod.icon} ${prevMod.label}</span>
        </a>
        <a class="pager-btn home" href="${prefix}index.html">
          <span>返回课程总览</span>
        </a>
        <a class="pager-btn next" href="${prefix + nextMod.path}">
          <span class="pager-label">下一模块 →</span>
          <span class="pager-title">${nextMod.icon} ${nextMod.label}</span>
        </a>
      </nav>
    `;
  }

  /* 3. 初始化全屏图片灯箱 */
  function initLightbox() {
    const imgs = Array.from(document.querySelectorAll('img[data-lightbox]'));
    if (!imgs.length) return;

    const backdrop = document.createElement('div');
    backdrop.className = 'lb-backdrop';
    backdrop.innerHTML = `
      <button class="lb-close" aria-label="关闭大图">✕</button>
      <button class="lb-prev" aria-label="上一张">‹</button>
      <div class="lb-frame">
        <img class="lb-img" src="" alt="">
        <div class="lb-caption"></div>
      </div>
      <button class="lb-next" aria-label="下一张">›</button>
    `;
    document.body.appendChild(backdrop);

    const lbImg = backdrop.querySelector('.lb-img');
    const lbCap = backdrop.querySelector('.lb-caption');
    const btnClose = backdrop.querySelector('.lb-close');
    const btnPrev = backdrop.querySelector('.lb-prev');
    const btnNext = backdrop.querySelector('.lb-next');

    let curIndex = 0;

    function showAt(i) {
      curIndex = (i + imgs.length) % imgs.length;
      const target = imgs[curIndex];
      lbImg.src = target.currentSrc || target.src;
      lbImg.alt = target.alt || '';
      const cap = target.dataset.caption || target.alt || '';
      lbCap.textContent = cap ? `${cap}  (${curIndex + 1} / ${imgs.length})` : `${curIndex + 1} / ${imgs.length}`;
      btnPrev.style.display = imgs.length > 1 ? 'flex' : 'none';
      btnNext.style.display = imgs.length > 1 ? 'flex' : 'none';
      backdrop.classList.add('open');
      document.body.style.overflow = 'hidden';
    }

    function closeLb() {
      backdrop.classList.remove('open');
      document.body.style.overflow = '';
    }

    imgs.forEach((img, idx) => {
      img.addEventListener('click', () => showAt(idx));
    });

    btnClose.addEventListener('click', closeLb);
    btnPrev.addEventListener('click', (e) => { e.stopPropagation(); showAt(curIndex - 1); });
    btnNext.addEventListener('click', (e) => { e.stopPropagation(); showAt(curIndex + 1); });
    backdrop.addEventListener('click', (e) => {
      if (e.target === backdrop) closeLb();
    });

    document.addEventListener('keydown', (e) => {
      if (!backdrop.classList.contains('open')) return;
      if (e.key === 'Escape') closeLb();
      if (e.key === 'ArrowLeft') showAt(curIndex - 1);
      if (e.key === 'ArrowRight') showAt(curIndex + 1);
    });
  }

  /* 4. 代码块一键复制 */
  function initCopyButtons() {
    document.addEventListener('click', (e) => {
      const btn = e.target.closest('[data-copy-target]');
      if (!btn) return;
      const sel = btn.dataset.copyTarget;
      const codeEl = document.querySelector(sel);
      if (!codeEl) return;

      const text = codeEl.textContent || '';
      const finish = () => {
        const orig = btn.dataset.origText || btn.textContent;
        btn.dataset.origText = orig;
        btn.textContent = '已复制 ✓';
        btn.classList.add('copied');
        setTimeout(() => {
          btn.textContent = orig;
          btn.classList.remove('copied');
        }, 1800);
      };

      if (navigator.clipboard && navigator.clipboard.writeText) {
        navigator.clipboard.writeText(text).then(finish).catch(() => fallbackCopy(text, finish));
      } else {
        fallbackCopy(text, finish);
      }
    });
  }

  function fallbackCopy(text, onDone) {
    const ta = document.createElement('textarea');
    ta.value = text;
    ta.style.position = 'fixed';
    ta.style.opacity = '0';
    document.body.appendChild(ta);
    ta.select();
    try { document.execCommand('copy'); } catch (_) {}
    document.body.removeChild(ta);
    onDone();
  }

  /* 5. 视频加载失败时的友好降级提示（用于线上环境跳过 >100MB 原始视频时） */
  function initVideoFallbacks() {
    document.querySelectorAll('video[data-fallback-id]').forEach(video => {
      const showFallback = () => {
        const box = document.getElementById(video.dataset.fallbackId);
        if (box) {
          box.style.display = 'flex';
          video.style.display = 'none';
        }
      };
      video.addEventListener('error', showFallback);
      const src = video.querySelector('source');
      if (src) src.addEventListener('error', showFallback);
    });
  }

  document.addEventListener('DOMContentLoaded', () => {
    renderGlobalNav();
    renderModulePager();
    initLightbox();
    initCopyButtons();
    initVideoFallbacks();
  });
})();
