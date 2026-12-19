(() => {
  const page = document.body.dataset.page || "";
  const repo = "https://github.com/wxin7836/my-project";
  const navItems = [
    ["home", "首页", "index.html"],
    ["courses", "课程日志", "index.html#course-index"],
    ["project", "中期项目", "project.html"],
    ["final", "期末黑客松", "final.html"],
    ["profile", "关于我", "profile.html"]
  ];
  const icon = d => '<svg class="icon" viewBox="0 0 24 24" aria-hidden="true"><path d="' + d + '"/></svg>';
  const sun = icon("M12 2v2m0 16v2M2 12h2m16 0h2M5 5l1.5 1.5m11 11L19 19M5 19l1.5-1.5m11-11L19 5M17 12a5 5 0 1 1-10 0 5 5 0 0 1 10 0");
  const moon = icon("M21 13A9 9 0 0 1 11 3a9 9 0 1 0 10 10Z");
  const out = icon("M5 19 19 5M6 5h13v13");
  const up = icon("M12 20V4m-7 7 7-7 7 7");
  const close = icon("M5 5l14 14M19 5 5 19");
  const github = '<svg class="icon gh" fill="currentColor" stroke="none" viewBox="0 0 24 24" aria-hidden="true"><path d="M12 1a11.2 11.2 0 0 0-3.54 21.82c.56.1.77-.24.77-.54v-2.09c-3.13.68-3.79-1.32-3.79-1.32-.51-1.3-1.25-1.64-1.25-1.64-1.02-.7.07-.68.07-.68 1.13.08 1.72 1.16 1.72 1.16 1 1.73 2.63 1.23 3.27.94.1-.73.39-1.23.71-1.52-2.5-.28-5.12-1.25-5.12-5.54 0-1.23.44-2.23 1.16-3.02-.12-.28-.5-1.43.11-2.98 0 0 .95-.3 3.09 1.15a10.76 10.76 0 0 1 5.62 0c2.14-1.45 3.08-1.15 3.08-1.15.61 1.55.23 2.7.11 2.98.72.79 1.16 1.79 1.16 3.02 0 4.3-2.63 5.25-5.13 5.53.4.35.76 1.04.76 2.09v3.07c0 .3.2.65.77.54A11.2 11.2 0 0 0 12 1Z"/></svg>';
  const displayLink = window.self === window.top
    ? `<a class="booth-link" href="showcase.html" aria-label="展台模式，扫码阅读" title="展台模式 · 扫码阅读">${icon("M3 3h7v7H3zM14 3h7v7h-7zM3 14h7v7H3zM14 14h2v2h-2zM20 14v3m-6 3h3m3-1v2")}</a>`
    : "";
  const brand = '<img width="36" height="36" src="assets/icons/favicon.svg?v=2" alt=""><strong>汪鑫</strong><span>造物日志</span>';

  document.querySelector("[data-site-header]").outerHTML = `
    <a class="skip-link" href="#main">跳到正文</a>
    <header class="site-header">
      <div class="container header-inner">
        <a class="brand" href="index.html" aria-label="汪鑫的造物日志首页">${brand}</a>
        <nav class="site-nav" id="site-navigation" aria-label="主导航">
          ${navItems.map(([key, label, href]) => `<a data-nav="${key}" href="${href}" ${key === page ? 'aria-current="page"' : ''}>${label}</a>`).join("")}
        </nav>
        <div class="tools">
          ${displayLink}
          <button type="button" class="theme" aria-label="切换配色"></button>
          <a class="github-link" href="${repo}" target="_blank" rel="noopener noreferrer" aria-label="打开 GitHub 仓库">${github}<span>GitHub</span>${out}</a>
          <button type="button" class="menu-toggle" aria-label="打开导航" aria-expanded="false" aria-controls="site-navigation">
            ${icon("M3 6h18M3 12h18M3 18h18")}${close}
          </button>
        </div>
      </div>
      <div class="reading-progress" aria-hidden="true"></div>
    </header>`;

  document.querySelector("[data-site-footer]").outerHTML = `
    <footer class="site-footer">
      <div class="container">
        <div class="foot-main">
          <a class="brand" href="index.html">${brand}</a>
          <nav aria-label="页脚导航">${navItems.slice(1).map(([,label,href]) => `<a href="${href}">${label}</a>`).join("")}</nav>
          <a href="#main" class="back">回到顶部 ${up}</a>
        </div>
        <div class="foot-info">
          <span>© 2026 WANG XIN &nbsp; / &nbsp; 从代码到实物</span>
          <div>
            <a href="https://docs.xiaozhi.me/zh/" target="_blank" rel="noopener noreferrer">小智 AI 文档</a>
            <a href="https://github.com/78/xiaozhi-esp32" target="_blank" rel="noopener noreferrer">xiaozhi-esp32 源码</a>
            <a href="https://github.com/wxin7836" target="_blank" rel="noopener noreferrer">@wxin7836 ${out}</a>
          </div>
        </div>
      </div>
    </footer>`;

  const root = document.documentElement;
  const theme = document.querySelector(".theme");
  function paint(light) {
    root.classList.toggle("day", light);
    theme.innerHTML = light ? moon : sun;
    theme.title = light ? "切换到深色" : "切换到浅色";
    theme.setAttribute("aria-label", theme.title);
    document.querySelector('meta[name="theme-color"]').content = light ? "#f5f5f1" : "#0d0f12";
  }
  let light = false;
  try { light = localStorage.getItem("wxin.theme") === "day"; } catch {}
  paint(light);
  theme.addEventListener("click", () => {
    light = !light;
    paint(light);
    try { localStorage.setItem("wxin.theme", light ? "day" : "night"); } catch {}
  });

  const menu = document.querySelector(".menu-toggle");
  const nav = document.querySelector(".site-nav");
  function setMenu(open) {
    menu.setAttribute("aria-expanded", String(open));
    menu.setAttribute("aria-label", open ? "关闭导航" : "打开导航");
    nav.classList.toggle("open", open);
  }
  menu.addEventListener("click", event => {
    const open = !nav.classList.contains("open");
    setMenu(open);
    if (open && event.detail === 0) nav.querySelector("a").focus();
  });
  document.addEventListener("click", event => {
    if (!menu.contains(event.target)) setMenu(false);
  });
  document.addEventListener("keydown", event => {
    if (event.key === "Escape" && nav.classList.contains("open")) {
      setMenu(false);
      menu.focus();
    }
  });
  document.addEventListener("focusin", event => {
    if (!event.target.closest(".site-header")) setMenu(false);
  });

  // Keep the index in the document flow on narrow screens.
  const sections = [...document.querySelectorAll(".article-section")];
  let links = [];
  if (sections.length) {
    const outline = document.createElement("nav");
    outline.className = "outline";
    outline.setAttribute("aria-label", "本页目录");
    outline.innerHTML = '<div><h2>本页目录</h2></div>';
    links = sections.map((section, index) => {
      const link = document.createElement("a");
      link.href = "#" + section.id;
      link.textContent = section.querySelector("h2").textContent;
      link.dataset.num = String(index + 1).padStart(2, "0");
      outline.firstChild.appendChild(link);
      return link;
    });
    document.querySelector(".reader").prepend(outline);
  }
  document.querySelectorAll(".table-wrap,.code-block").forEach(node => {
    node.tabIndex = 0;
  });
  const bar = document.querySelector(".reading-progress");
  const courseIndex = document.querySelector("#course-index");
  const homeLink = nav.querySelector('[data-nav="home"]');
  const logLink = nav.querySelector('[data-nav="courses"]');
  let previous = -1;
  let frame = 0;
  function update() {
    frame = 0;
    const height = root.scrollHeight - window.innerHeight;
    const ratio = height > 0 ? Math.max(0, Math.min(1, window.scrollY / height)) : 0;
    bar.style.transform = "scaleX(" + ratio + ")";
    if (courseIndex) {
      const rect = courseIndex.getBoundingClientRect();
      const current = rect.top < 155 && rect.bottom > 155 ? 1 : 0;
      if (previous !== current) {
        [homeLink,logLink].forEach((link,i) => {
          if (current === i) link.setAttribute("aria-current", i ? "location" : "page");
          else link.removeAttribute("aria-current");
        });
        previous = current;
      }
    } else if (sections.length) {
      let current = 0;
      sections.forEach((section, i) => {
        if (section.getBoundingClientRect().top <= 156 || ratio >= 0.999) current = i;
      });
      if (current !== previous) {
        links.forEach((link, i) => {
          if (i === current) link.setAttribute("aria-current", "location");
          else link.removeAttribute("aria-current");
        });
        previous = current;
      }
    }
  }
  const refresh = () => { if (!frame) frame = requestAnimationFrame(update); };
  update();
  window.addEventListener("scroll", refresh, {passive: true});
  window.addEventListener("resize", refresh);
  if ("ResizeObserver" in window) new ResizeObserver(refresh).observe(document.body);

  const shots = [...document.querySelectorAll(".image-button")];
  if (!shots.length) return;
  const dialog = document.createElement("dialog");
  dialog.className = "lightbox";
  dialog.setAttribute("aria-labelledby", "lightbox-title");
  dialog.innerHTML = `
    <div class="photo-tools">
      <span id="lightbox-title"></span>
      <a aria-label="打开原图" title="打开原图" target="_blank" rel="noopener noreferrer">${out}</a>
      <button type="button" class="dismiss" aria-label="关闭图片预览" autofocus>${close}</button>
    </div>
    <div class="photo-body"><img alt=""></div>
    <div class="pager">
      <button type="button" aria-label="上一张">${icon("M20 12H4m7-7-7 7 7 7")}</button>
      <span aria-live="polite"></span>
      <button type="button" aria-label="下一张">${icon("M4 12h16m-7-7 7 7-7 7")}</button>
    </div>`;
  document.body.append(dialog);
  let group = [];
  let position = 0;
  function show(index) {
    position = (index + group.length) % group.length;
    const selected = group[position];
    const image = selected.querySelector("img");
    dialog.querySelector("img").src = selected.dataset.full || image.src;
    dialog.querySelector("img").alt = image.alt;
    dialog.querySelector("a").href = selected.dataset.full || image.src;
    dialog.querySelector("#lightbox-title").textContent = selected.dataset.caption || image.alt;
    dialog.querySelector(".pager span").textContent = (position + 1) + " / " + group.length;
    dialog.querySelector(".pager").hidden = group.length === 1;
  }
  shots.forEach(button => {
    button.addEventListener("click", () => {
      if (!dialog.showModal) {
        window.open(button.querySelector("img").src, "_blank", "noopener");
        return;
      }
      group = shots.filter(other => other.closest("section") === button.closest("section") || (button.closest(".article") && other.closest(".article")));
      show(group.indexOf(button));
      dialog.showModal();
      root.classList.add("viewing");
    });
  });
  const [prev,next] = dialog.querySelectorAll(".pager button");
  prev.addEventListener("click", () => show(position - 1));
  next.addEventListener("click", () => show(position + 1));
  dialog.querySelector(".dismiss").addEventListener("click", () => dialog.close());
  dialog.addEventListener("close", () => root.classList.remove("viewing"));
  dialog.addEventListener("click", event => { if (event.target === dialog) dialog.close(); });
  dialog.addEventListener("keydown", event => {
    if (event.key === "ArrowRight") show(position + 1);
    if (event.key === "ArrowLeft") show(position - 1);
  });
})();
