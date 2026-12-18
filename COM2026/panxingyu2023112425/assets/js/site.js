/* ScanFold site: 少量交互，不引入任何框架或外部请求。 */
(function () {
  "use strict";

  const doc = document.documentElement;
  const topbar = document.querySelector(".topbar");
  const progress = document.querySelector(".scroll-progress");
  const toggle = document.querySelector(".nav-toggle");
  const nav = document.querySelector(".nav");

  // 导航菜单（移动端）
  if (toggle && nav) {
    toggle.addEventListener("click", function () {
      const open = nav.classList.toggle("is-open");
      toggle.setAttribute("aria-expanded", String(open));
      toggle.textContent = open ? "关闭" : "菜单";
    });
    nav.querySelectorAll("a").forEach(function (link) {
      link.addEventListener("click", function () {
        nav.classList.remove("is-open");
        toggle.setAttribute("aria-expanded", "false");
        toggle.textContent = "菜单";
      });
    });
    document.addEventListener("keydown", function (event) {
      if (event.key === "Escape") {
        nav.classList.remove("is-open");
        toggle.setAttribute("aria-expanded", "false");
        toggle.textContent = "菜单";
      }
    });
  }

  // 顶部栏阴影 + 阅读进度
  let ticking = false;
  function onScroll() {
    if (ticking) return;
    ticking = true;
    window.requestAnimationFrame(function () {
      const scrollTop = window.scrollY || window.pageYOffset || 0;
      const height = Math.max(
        document.body.scrollHeight,
        document.documentElement.scrollHeight
      ) - window.innerHeight;
      if (topbar) {
        topbar.classList.toggle("is-scrolled", scrollTop > 8);
      }
      if (progress) {
        const ratio = height > 0 ? Math.min(1, Math.max(0, scrollTop / height)) : 0;
        progress.style.width = (ratio * 100).toFixed(2) + "%";
      }
      ticking = false;
    });
  }
  window.addEventListener("scroll", onScroll, { passive: true });
  window.addEventListener("resize", onScroll);
  onScroll();

  // 滚动出现
  const revealItems = document.querySelectorAll("[data-reveal]");
  if ("IntersectionObserver" in window && revealItems.length) {
    const io = new IntersectionObserver(
      function (entries) {
        entries.forEach(function (entry) {
          if (entry.isIntersecting) {
            entry.target.classList.add("is-visible");
            io.unobserve(entry.target);
          }
        });
      },
      { rootMargin: "0px 0px -8% 0px", threshold: 0.06 }
    );
    revealItems.forEach(function (el) { io.observe(el); });
  } else {
    revealItems.forEach(function (el) { el.classList.add("is-visible"); });
  }

  // 页脚年份由 data-year 提供，避免写死在脚本里
  document.querySelectorAll("[data-year]").forEach(function (el) {
    el.textContent = String(new Date().getFullYear());
  });
})();
