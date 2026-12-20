/* 阅读进度条 + 移动端目录 + 视觉交互 */
(function () {
  var reduceMotion = !!(window.matchMedia && window.matchMedia('(prefers-reduced-motion: reduce)').matches);
  var scrollY = function () {
    return window.scrollY || document.documentElement.scrollTop || 0;
  };

  /* 顶部阅读进度条 */
  var bar = document.getElementById('progress');

  if (bar) {
    var updateProgress = function () {
      var doc = document.documentElement;
      var max = doc.scrollHeight - window.innerHeight;
      bar.style.transform = 'scaleX(' + (max > 0 ? Math.min(1, scrollY() / max) : 0) + ')';
    };

    updateProgress();
    window.addEventListener('scroll', updateProgress, { passive: true });
    window.addEventListener('resize', updateProgress);
  }

  /* 移动端目录收起 */
  var mobileToc = document.querySelector('.toc-mobile');

  if (mobileToc) {
    mobileToc.addEventListener('click', function (event) {
      if (event.target.closest('a')) {
        mobileToc.open = false;
      }
    });
  }

  /* 首页卡片：跟随鼠标的聚光效果 */
  var cards = document.querySelectorAll('.log-card');

  if (cards.length) {
    var canHover = !window.matchMedia || window.matchMedia('(hover: hover)').matches;

    if (canHover) {
      cards.forEach(function (card) {
        var frame = null;

        card.addEventListener('pointermove', function (event) {
          if (event.pointerType && event.pointerType !== 'mouse') {
            return;
          }

          var x = event.clientX;
          var y = event.clientY;

          if (frame) {
            return;
          }

          frame = window.requestAnimationFrame(function () {
            var rect = card.getBoundingClientRect();
            card.style.setProperty('--mx', (x - rect.left) + 'px');
            card.style.setProperty('--my', (y - rect.top) + 'px');
            frame = null;
          });
        });

        card.addEventListener('pointerleave', function () {
          card.style.setProperty('--mx', '50%');
          card.style.setProperty('--my', '50%');
        });
      });
    }
  }

  /* 章节图片：点击放大查看 */
  var zoomImages = document.querySelectorAll('article figure img');

  if (zoomImages.length) {
    var lastTrigger = null;
    var lightbox = document.createElement('dialog');
    lightbox.className = 'lightbox';
    lightbox.setAttribute('aria-label', '图片预览');
    lightbox.innerHTML =
      '<button type="button" class="lightbox-close" aria-label="关闭大图">×</button>' +
      '<div class="lightbox-inner">' +
      '<img alt="">' +
      '<p class="lightbox-caption"></p>' +
      '</div>';
    document.body.appendChild(lightbox);

    var lbImg = lightbox.querySelector('img');
    var lbCaption = lightbox.querySelector('.lightbox-caption');
    var lbClose = lightbox.querySelector('.lightbox-close');

    var closeLightbox = function () {
      if (lightbox.open && typeof lightbox.close === 'function') {
        lightbox.close();
      } else {
        lightbox.removeAttribute('open');
      }
    };

    var openLightbox = function (img) {
      var figure = img.closest('figure');
      var captionNode = figure ? figure.querySelector('figcaption') : null;
      var caption = captionNode ? captionNode.textContent.replace(/\s+/g, ' ').trim() : '';

      lastTrigger = img;
      lbImg.src = img.currentSrc || img.src;
      lbImg.alt = img.alt || '';
      lbCaption.textContent = caption || img.alt || '';
      lbCaption.style.display = (caption || img.alt) ? '' : 'none';

      if (typeof lightbox.showModal === 'function') {
        if (lightbox.open) {
          lightbox.close();
        }
        lightbox.showModal();
      } else {
        lightbox.setAttribute('open', '');
      }
    };

    zoomImages.forEach(function (img) {
      img.tabIndex = 0;
      img.setAttribute('role', 'button');
      img.setAttribute('aria-label', '放大查看：' + (img.alt || '图片'));

      img.addEventListener('click', function () {
        openLightbox(img);
      });

      img.addEventListener('keydown', function (event) {
        if (event.key === 'Enter' || event.key === ' ') {
          event.preventDefault();
          openLightbox(img);
        }
      });
    });

    lbClose.addEventListener('click', closeLightbox);

    lightbox.addEventListener('click', function (event) {
      if (event.target === lightbox) {
        closeLightbox();
      }
    });

    lightbox.addEventListener('close', function () {
      if (lastTrigger && typeof lastTrigger.focus === 'function') {
        lastTrigger.focus();
      }
    });
  }

  /* 代码块：一键复制 */
  var codeBlocks = document.querySelectorAll('pre');

  if (codeBlocks.length) {
    codeBlocks.forEach(function (pre) {
      var code = pre.querySelector('code');
      var text = (code || pre).textContent;
      var wrap = document.createElement('div');
      wrap.className = 'code-wrap';
      pre.parentNode.insertBefore(wrap, pre);
      wrap.appendChild(pre);

      var button = document.createElement('button');
      button.type = 'button';
      button.className = 'copy-code';
      button.textContent = '复制';
      button.setAttribute('aria-label', '复制代码');
      button.setAttribute('aria-live', 'polite');
      wrap.appendChild(button);

      var timer = null;
      var reset = function () {
        button.textContent = '复制';
        button.classList.remove('copied');
        timer = null;
      };
      var done = function () {
        button.textContent = '已复制';
        button.classList.add('copied');
        if (timer) {
          window.clearTimeout(timer);
        }
        timer = window.setTimeout(reset, 1800);
      };

      var fallback = function () {
        var area = document.createElement('textarea');
        area.value = text;
        area.setAttribute('readonly', '');
        area.style.position = 'fixed';
        area.style.top = '-1000px';
        area.style.opacity = '0';
        document.body.appendChild(area);
        area.select();

        var ok = false;

        try {
          ok = document.execCommand('copy');
        } catch (error) {
          ok = false;
        }

        document.body.removeChild(area);

        if (ok) {
          done();
        } else {
          button.textContent = '复制失败';
          window.setTimeout(reset, 1800);
        }
      };

      button.addEventListener('click', function () {
        if (navigator.clipboard && window.isSecureContext) {
          navigator.clipboard.writeText(text).then(done).catch(fallback);
        } else {
          fallback();
        }
      });
    });
  }

  /* 回到顶部 */
  var topButton = document.createElement('button');
  topButton.type = 'button';
  topButton.className = 'to-top';
  topButton.setAttribute('aria-label', '回到顶部');
  topButton.title = '回到顶部';
  topButton.innerHTML =
    '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" ' +
    'stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">' +
    '<path d="M12 19V5M5 12l7-7 7 7"/></svg>';
  document.body.appendChild(topButton);

  var updateTopButton = function () {
    topButton.classList.toggle('show', scrollY() > 700);
  };

  updateTopButton();
  window.addEventListener('scroll', updateTopButton, { passive: true });

  topButton.addEventListener('click', function () {
    window.scrollTo({
      top: 0,
      behavior: reduceMotion ? 'auto' : 'smooth'
    });
  });
})();
