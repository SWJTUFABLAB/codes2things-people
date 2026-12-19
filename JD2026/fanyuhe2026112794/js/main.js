/* ==========================================================================
   main.js —— 全站交互脚本（原生 JS，无任何依赖）
   功能：1) 移动端导航  2) 图片灯箱  3) 滚动出现动画  4) 自动标记当前页导航
   ========================================================================== */
(function () {
  'use strict';

  /* ---------- 1. 移动端导航展开 / 收起 ---------- */
  function initNav() {
    var toggle = document.querySelector('.nav__toggle');
    var links = document.querySelector('.nav__links');
    if (!toggle || !links) return;

    toggle.addEventListener('click', function () {
      var open = links.classList.toggle('is-open');
      toggle.setAttribute('aria-expanded', String(open));
    });

    links.addEventListener('click', function (e) {
      if (e.target.tagName === 'A') {
        links.classList.remove('is-open');
        toggle.setAttribute('aria-expanded', 'false');
      }
    });
  }

  /* ---------- 2. 自动高亮当前页面导航项 ---------- */
  function initCurrentPage() {
    var here = location.pathname.split('/').pop() || 'index.html';
    document.querySelectorAll('.nav__links a').forEach(function (a) {
      var target = a.getAttribute('href');
      if (target === here) a.setAttribute('aria-current', 'page');
    });
  }

  /* ---------- 3. 图片灯箱 ---------- */
  function initLightbox() {
    var figures = document.querySelectorAll('.gallery figure');
    if (!figures.length) return;

    var box = document.createElement('div');
    box.className = 'lightbox';
    box.setAttribute('role', 'dialog');
    box.setAttribute('aria-label', '图片查看');
    box.innerHTML =
      '<button class="lightbox__close" aria-label="关闭">&times;</button>' +
      '<div><img alt=""><p class="lightbox__cap"></p></div>';
    document.body.appendChild(box);

    var img = box.querySelector('img');
    var cap = box.querySelector('.lightbox__cap');

    function open(figure) {
      var source = figure.querySelector('img');
      if (!source) return;                       // 占位块不可放大
      img.src = source.src;
      img.alt = source.alt || '';
      cap.textContent = figure.querySelector('figcaption')
        ? figure.querySelector('figcaption').textContent : '';
      box.classList.add('is-open');
      document.body.style.overflow = 'hidden';
    }

    function close() {
      box.classList.remove('is-open');
      document.body.style.overflow = '';
    }

    figures.forEach(function (figure) {
      figure.setAttribute('tabindex', '0');
      figure.addEventListener('click', function () { open(figure); });
      figure.addEventListener('keydown', function (e) {
        if (e.key === 'Enter' || e.key === ' ') { e.preventDefault(); open(figure); }
      });
    });

    box.addEventListener('click', function (e) {
      if (e.target === box || e.target.classList.contains('lightbox__close')) close();
    });
    document.addEventListener('keydown', function (e) {
      if (e.key === 'Escape') close();
    });
  }

  /* ---------- 4. 滚动出现动画 ---------- */
  function initReveal() {
    var items = document.querySelectorAll('.reveal');
    if (!items.length) return;

    if (!('IntersectionObserver' in window)) {
      items.forEach(function (el) { el.classList.add('is-visible'); });
      return;
    }

    var io = new IntersectionObserver(function (entries) {
      entries.forEach(function (entry) {
        if (entry.isIntersecting) {
          entry.target.classList.add('is-visible');
          io.unobserve(entry.target);
        }
      });
    }, { rootMargin: '0px 0px -8% 0px', threshold: .08 });

    items.forEach(function (el) { io.observe(el); });
  }

  /* ---------- 5. 视频：点击占位后加载真实文件 ---------- */
  function initVideo() {
    document.querySelectorAll('[data-video]').forEach(function (holder) {
      var original = holder.innerHTML;

      holder.addEventListener('click', function onFirstClick() {
        holder.removeEventListener('click', onFirstClick);
        var src = holder.getAttribute('data-video');
        var poster = holder.getAttribute('data-poster') || '';
        var video = document.createElement('video');

        video.controls = true;
        video.autoplay = true;
        video.playsInline = true;
        if (poster) video.poster = poster;

        // 视频文件不存在或格式不支持时，还原占位提示，避免出现黑屏
        video.addEventListener('error', function () {
          holder.innerHTML = original;
          var small = holder.querySelector('small');
          if (small) small.textContent = '未找到视频文件：' + src;
          holder.addEventListener('click', onFirstClick);
        });

        video.src = src;
        holder.innerHTML = '';
        holder.style.background = '#000';
        holder.style.padding = '0';
        holder.appendChild(video);
      });
    });
  }

  document.addEventListener('DOMContentLoaded', function () {
    initNav();
    initCurrentPage();
    initLightbox();
    initReveal();
    initVideo();
    var y = document.getElementById('year');
    if (y) y.textContent = new Date().getFullYear();
  });
})();
