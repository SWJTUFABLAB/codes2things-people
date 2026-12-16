(() => {
  document.documentElement.classList.add("js");

  const page = document.body.dataset.page || "";
  const navItems = [
    { key: "home", label: "总览", href: "index.html" },
    { key: "courses", label: "课程日志", href: "index.html#course-index" },
    { key: "project", label: "中期项目", href: "project.html" },
    { key: "profile", label: "关于我", href: "profile.html" },
  ];

  const headerHost = document.querySelector("[data-site-header]");
  if (headerHost) {
    headerHost.outerHTML = `
      <a class="skip-link" href="#main">跳到正文</a>
      <div class="reading-progress" aria-hidden="true"></div>
      <header class="site-header">
        <div class="header-inner">
          <a class="brand" href="index.html" aria-label="返回 HTML Log 首页">
            <span class="brand-mark" aria-hidden="true">WX</span>
            <span class="brand-copy">
              <strong>从代码到实物</strong>
              <small>HTMLLOG · 2026 AUTUMN</small>
            </span>
          </a>
          <button class="menu-toggle" type="button" aria-expanded="false" aria-controls="site-navigation">
            <span></span><span class="sr-only">打开导航</span>
          </button>
          <div class="nav-wrap" id="site-navigation">
            <nav class="site-nav" aria-label="主导航">
              ${navItems
                .map(
                  (item) =>
                    `<a href="${item.href}" ${
                      item.key === page ? 'aria-current="page"' : ""
                    }>${item.label}</a>`
                )
                .join("")}
              <a class="github-link" href="https://github.com/wxin7836" target="_blank" rel="noreferrer">
                GitHub <span aria-hidden="true">↗</span>
              </a>
            </nav>
          </div>
        </div>
      </header>`;
  }

  const footerHost = document.querySelector("[data-site-footer]");
  if (footerHost) {
    footerHost.outerHTML = `
      <footer class="site-footer">
        <div class="container">
          <div class="footer-grid">
            <div>
              <h3>汪鑫 · 从代码到实物</h3>
              <p>记录七次课程的学习与实践，也记录一次从资料检索、固件编译到外壳打印的真实制作过程。</p>
            </div>
            <div>
              <h3>站点导航</h3>
              <ul>
                <li><a href="index.html#course-index">七次课程</a></li>
                <li><a href="project.html">中期创客项目</a></li>
                <li><a href="profile.html">个人简介</a></li>
              </ul>
            </div>
            <div>
              <h3>参考资料</h3>
              <ul>
                <li><a href="https://docs.xiaozhi.me/zh/" target="_blank" rel="noreferrer">小智 AI 文档</a></li>
                <li><a href="https://github.com/78/xiaozhi-esp32" target="_blank" rel="noreferrer">xiaozhi-esp32 源码</a></li>
                <li><a href="https://github.com/wxin7836" target="_blank" rel="noreferrer">GitHub @wxin7836</a></li>
              </ul>
            </div>
          </div>
          <div class="footer-bottom">
            <span>© <span data-current-year></span> WANG XIN · HTML LOG</span>
            <span>LAST UPDATED · 2026.12.09</span>
          </div>
        </div>
      </footer>`;
  }

  document.querySelectorAll("[data-current-year]").forEach((node) => {
    node.textContent = new Date().getFullYear();
  });

  const menuButton = document.querySelector(".menu-toggle");
  const navWrap = document.querySelector(".nav-wrap");
  if (menuButton && navWrap) {
    menuButton.addEventListener("click", () => {
      const open = menuButton.getAttribute("aria-expanded") === "true";
      menuButton.setAttribute("aria-expanded", String(!open));
      navWrap.classList.toggle("is-open", !open);
    });

    navWrap.addEventListener("click", (event) => {
      if (event.target.closest("a")) {
        menuButton.setAttribute("aria-expanded", "false");
        navWrap.classList.remove("is-open");
      }
    });
  }

  const progress = document.querySelector(".reading-progress");
  const updateProgress = () => {
    if (!progress) return;
    const height = document.documentElement.scrollHeight - window.innerHeight;
    progress.style.width = height > 0 ? `${Math.min(100, (window.scrollY / height) * 100)}%` : "0";
  };
  updateProgress();
  window.addEventListener("scroll", updateProgress, { passive: true });
  window.addEventListener("resize", updateProgress);

  const revealItems = document.querySelectorAll(".reveal");
  if ("IntersectionObserver" in window && !window.matchMedia("(prefers-reduced-motion: reduce)").matches) {
    const observer = new IntersectionObserver(
      (entries) => {
        entries.forEach((entry) => {
          if (entry.isIntersecting) {
            entry.target.classList.add("is-visible");
            observer.unobserve(entry.target);
          }
        });
      },
      { threshold: 0.12 }
    );
    revealItems.forEach((item) => observer.observe(item));
  } else {
    revealItems.forEach((item) => item.classList.add("is-visible"));
  }

  const lightbox = document.createElement("dialog");
  lightbox.className = "lightbox";
  lightbox.innerHTML = `
    <div class="lightbox__bar">
      <span data-lightbox-caption>图片预览</span>
      <button class="lightbox__close" type="button" aria-label="关闭图片预览">关闭</button>
    </div>
    <img src="data:image/gif;base64,R0lGODlhAQABAIAAAAAAAP///ywAAAAAAQABAAACAUwAOw==" alt="">`;
  document.body.appendChild(lightbox);

  const lightboxImage = lightbox.querySelector("img");
  const lightboxCaption = lightbox.querySelector("[data-lightbox-caption]");
  const closeButton = lightbox.querySelector(".lightbox__close");

  document.querySelectorAll(".image-button").forEach((button) => {
    button.addEventListener("click", () => {
      const image = button.querySelector("img");
      if (!image) return;
      lightboxImage.src = button.dataset.full || image.src;
      lightboxImage.alt = image.alt;
      lightboxCaption.textContent = button.dataset.caption || image.alt;
      lightbox.showModal();
    });
  });

  closeButton.addEventListener("click", () => lightbox.close());
  lightbox.addEventListener("click", (event) => {
    if (event.target === lightbox) lightbox.close();
  });
})();
