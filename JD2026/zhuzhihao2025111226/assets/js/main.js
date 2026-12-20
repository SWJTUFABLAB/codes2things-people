/* 造物手记 · interaction layer. No dependencies. */
(function () {
  "use strict";

  const root = document.documentElement;
  root.classList.add("js");
  const reducedMotion = window.matchMedia("(prefers-reduced-motion: reduce)").matches;

  /* Header state + back-to-top ------------------------------------------------ */
  const header = document.getElementById("site-header");
  const toTop = document.querySelector(".to-top");
  let ticking = false;
  function onScroll() {
    if (ticking) return;
    ticking = true;
    window.requestAnimationFrame(function () {
      const y = window.scrollY || window.pageYOffset;
      if (header) header.classList.toggle("is-scrolled", y > 12);
      if (toTop) toTop.classList.toggle("is-visible", y > 560);
      ticking = false;
    });
  }
  window.addEventListener("scroll", onScroll, { passive: true });
  onScroll();

  document.querySelectorAll("[data-to-top]").forEach(function (button) {
    button.addEventListener("click", function () {
      window.scrollTo({ top: 0, behavior: reducedMotion ? "auto" : "smooth" });
    });
  });

  /* Mobile menu --------------------------------------------------------------- */
  const menuToggle = document.querySelector(".menu-toggle");
  const mobileMenu = document.getElementById("mobile-menu");
  const menuIcon = '<svg class="icon" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M4 7h16M4 12h16M4 17h16"/></svg>';
  const closeIcon = '<svg class="icon" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="M18 6 6 18M6 6l12 12"/></svg>';
  function setMenu(open) {
    if (!menuToggle || !mobileMenu) return;
    mobileMenu.hidden = !open;
    menuToggle.setAttribute("aria-expanded", String(open));
    menuToggle.setAttribute("aria-label", open ? "关闭导航菜单" : "打开导航菜单");
    menuToggle.innerHTML = open ? closeIcon : menuIcon;
    document.body.classList.toggle("menu-open", open);
  }
  if (menuToggle && mobileMenu) {
    menuToggle.addEventListener("click", function () {
      setMenu(mobileMenu.hidden);
    });
    mobileMenu.querySelectorAll("a").forEach(function (link) {
      link.addEventListener("click", function () { setMenu(false); });
    });
    window.addEventListener("keydown", function (event) {
      if (event.key === "Escape" && !mobileMenu.hidden) {
        setMenu(false);
        menuToggle.focus();
      }
    });
    window.addEventListener("resize", function () {
      if (window.innerWidth > 1040 && !mobileMenu.hidden) setMenu(false);
    });
  }

  /* Scroll reveal ------------------------------------------------------------- */
  const revealItems = Array.from(document.querySelectorAll(".reveal"));
  if ("IntersectionObserver" in window && !reducedMotion) {
    revealItems.forEach(function (item) { item.classList.remove("is-visible"); });
    const revealObserver = new IntersectionObserver(function (entries, observer) {
      entries.forEach(function (entry) {
        if (entry.isIntersecting) {
          entry.target.classList.add("is-visible");
          observer.unobserve(entry.target);
        }
      });
    }, { threshold: 0.08, rootMargin: "0px 0px -36px 0px" });
    revealItems.forEach(function (item) { revealObserver.observe(item); });
  } else {
    revealItems.forEach(function (item) { item.classList.add("is-visible"); });
  }

  /* Homepage module filters --------------------------------------------------- */
  const filterButtons = Array.from(document.querySelectorAll(".filter-chip"));
  const logGrid = document.getElementById("log-grid");
  if (filterButtons.length && logGrid) {
    const cards = Array.from(logGrid.querySelectorAll(".log-card"));
    const status = document.getElementById("filter-status-text");
    const labels = {
      all: "全部 14 个模块",
      foundation: "启蒙 · 工具",
      design: "设计 · 制造",
      code: "代码 · 硬件",
      project: "集成 · 产业"
    };
    filterButtons.forEach(function (button) {
      button.addEventListener("click", function () {
        const filter = button.dataset.filter;
        filterButtons.forEach(function (other) {
          const active = other === button;
          other.classList.toggle("is-active", active);
          other.setAttribute("aria-pressed", String(active));
        });
        logGrid.classList.toggle("is-filtered", filter !== "all");
        logGrid.dataset.active = filter;
        let shown = 0;
        cards.forEach(function (card) {
          const match = filter === "all" || card.dataset.phase === filter;
          card.hidden = !match;
          if (match) {
            shown += 1;
            card.classList.add("is-visible");
            // Restart the little entrance animation for filtered cards.
            card.style.animation = "none";
            void card.offsetWidth;
            card.style.animation = "";
          }
        });
        if (status) {
          status.textContent = filter === "all"
            ? "正在展示全部 14 个模块"
            : "已筛选：" + labels[filter] + " · " + String(shown).padStart(2, "0") + " 个模块";
        }
      });
    });
  }

  /* Hero wafer · gentle pointer parallax ------------------------------------- */
  const heroVisual = document.querySelector(".hero-visual");
  if (heroVisual && !reducedMotion && window.matchMedia("(hover: hover) and (pointer: fine)").matches) {
    const hero = heroVisual.closest(".hero");
    hero.addEventListener("pointermove", function (event) {
      const rect = heroVisual.getBoundingClientRect();
      const x = (event.clientX - rect.left) / rect.width - 0.5;
      const y = (event.clientY - rect.top) / rect.height - 0.5;
      if (x < -0.2 || x > 1.2 || y < -0.25 || y > 1.25) return;
      heroVisual.classList.add("is-live");
      heroVisual.style.setProperty("--ry", (x * 5.5).toFixed(2) + "deg");
      heroVisual.style.setProperty("--rx", (-y * 5.5).toFixed(2) + "deg");
    });
    hero.addEventListener("pointerleave", function () {
      heroVisual.style.setProperty("--ry", "0deg");
      heroVisual.style.setProperty("--rx", "0deg");
    });
  }

  /* Reading progress + scrollspy (chapter pages) ------------------------------ */
  const progress = document.querySelector(".reading-progress span");
  const tocLinks = Array.from(document.querySelectorAll(".toc-list a, .mobile-toc a"));
  const tocTargets = tocLinks
    .map(function (link) {
      const id = link.getAttribute("href");
      return id && id.charAt(0) === "#" ? document.getElementById(id.slice(1)) : null;
    })
    .filter(Boolean);
  const article = document.querySelector(".article-flow");
  function readingUpdate() {
    const scrollY = window.scrollY || window.pageYOffset;
    if (progress && article) {
      const start = article.offsetTop - 140;
      const total = article.offsetHeight - window.innerHeight + 280;
      const pct = total > 0 ? Math.max(0, Math.min(1, (scrollY - start) / total)) : 0;
      progress.style.transform = "scaleX(" + pct.toFixed(4) + ")";
    }
    if (tocTargets.length) {
      let current = tocTargets[0].id;
      tocTargets.forEach(function (target) {
        if (target.getBoundingClientRect().top <= 170) current = target.id;
      });
      tocLinks.forEach(function (link) {
        const isCurrent = link.getAttribute("href") === "#" + current;
        link.classList.toggle("is-active", isCurrent);
        if (isCurrent) link.setAttribute("aria-current", "location");
        else link.removeAttribute("aria-current");
      });
    }
  }
  let readTick = false;
  window.addEventListener("scroll", function () {
    if (readTick) return;
    readTick = true;
    window.requestAnimationFrame(function () {
      readingUpdate();
      readTick = false;
    });
  }, { passive: true });
  readingUpdate();

  /* Image lightbox ------------------------------------------------------------ */
  const lightbox = document.getElementById("lightbox");
  const galleryButtons = Array.from(document.querySelectorAll(".gallery-item"));
  if (lightbox && galleryButtons.length) {
    const image = document.getElementById("lightbox-image");
    const caption = document.getElementById("lightbox-caption");
    const counter = document.getElementById("lightbox-counter");
    const originalLink = document.getElementById("lightbox-original");
    const btnClose = lightbox.querySelector(".lb-close");
    const btnPrev = lightbox.querySelector(".lb-prev");
    const btnNext = lightbox.querySelector(".lb-next");
    let current = 0;
    let lastFocus = null;

    function showImage(index) {
      current = (index + galleryButtons.length) % galleryButtons.length;
      const source = galleryButtons[current];
      const thumb = source.querySelector("img");
      image.src = source.dataset.full || (thumb ? thumb.getAttribute("src") : "");
      image.alt = source.dataset.alt || (thumb ? thumb.alt : "");
      caption.textContent = source.dataset.caption || "";
      counter.textContent = String(current + 1).padStart(2, "0") + " / " + String(galleryButtons.length).padStart(2, "0");
      if (originalLink) originalLink.href = image.getAttribute("src");
    }
    function openLightbox(index) {
      lastFocus = document.activeElement;
      showImage(index);
      lightbox.hidden = false;
      document.body.classList.add("lb-open");
      btnClose.focus();
    }
    function closeLightbox() {
      lightbox.hidden = true;
      document.body.classList.remove("lb-open");
      if (lastFocus && typeof lastFocus.focus === "function") lastFocus.focus();
    }
    galleryButtons.forEach(function (button, index) {
      button.addEventListener("click", function () { openLightbox(index); });
    });
    btnClose.addEventListener("click", closeLightbox);
    btnPrev.addEventListener("click", function () { showImage(current - 1); });
    btnNext.addEventListener("click", function () { showImage(current + 1); });
    lightbox.addEventListener("click", function (event) {
      if (event.target === lightbox) closeLightbox();
    });
    document.addEventListener("keydown", function (event) {
      if (lightbox.hidden) return;
      if (event.key === "Escape") closeLightbox();
      else if (event.key === "ArrowLeft") showImage(current - 1);
      else if (event.key === "ArrowRight") showImage(current + 1);
      else if (event.key === "Tab") {
        const focusables = [btnClose, btnPrev, btnNext, originalLink];
        const idx = focusables.indexOf(document.activeElement);
        event.preventDefault();
        const next = event.shiftKey ? (idx - 1 + focusables.length) % focusables.length : (idx + 1) % focusables.length;
        focusables[next].focus();
      }
    });
  }
})();
