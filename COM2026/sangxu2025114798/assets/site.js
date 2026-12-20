/* 从代码到实物 · 个人日志 —— 公共导航 / 页脚 / 交互 */
(() => {
  document.documentElement.classList.add("js");

  const page = document.body.dataset.page || "home";

  const nav = [
    { key: "home", idx: "·", label: "总览", href: "index.html" },
    { key: "profile", idx: "00", label: "个人简介", href: "profile.html" },
    { key: "maker", idx: "01", label: "什么是创客", href: "maker.html" },
    { key: "git", idx: "02", label: "Git 项目管理", href: "git.html" },
    { key: "design", idx: "03", label: "3D 设计", href: "design.html" },
    { key: "printing", idx: "04", label: "3D 打印", href: "printing.html" },
    { key: "soldering", idx: "05", label: "电子焊接", href: "soldering.html" },
    { key: "embedded", idx: "06", label: "嵌入式计算", href: "embedded.html" },
    { key: "project", idx: "07", label: "中期项目", href: "project.html" },
    { key: "log1220", idx: "12.20", label: "12.20 日志", href: "log-1220.html" },
    { key: "log1219", idx: "12.19", label: "12.19 日志", href: "log-1219.html" },
  ];

  const railHost = document.querySelector("[data-rail]");
  if (railHost) {
    railHost.outerHTML = `
      <button class="rail-toggle" type="button" aria-expanded="false" aria-controls="rail">MENU</button>
      <aside class="rail" id="rail">
        <a class="rail__brand" href="index.html" aria-label="返回首页">
          <span class="rail__mark" aria-hidden="true">SX</span>
          <span>
            <b>从代码到实物</b>
            <span>personal log · 2026 autumn</span>
          </span>
        </a>
        <div>
          <div class="rail__label">索引 / index</div>
          <nav class="rail__nav" aria-label="站点导航">
            ${nav
              .map(
                (n) => `<a href="${n.href}" ${n.key === page ? 'aria-current="page"' : ""}>
                  <i>${n.idx}</i><span>${n.label}</span>
                </a>`
              )
              .join("")}
          </nav>
        </div>
        <div class="rail__foot">
          西南交通大学<br>
          2026 秋 · 每周一次动手<br>
          <span class="dot" style="display:inline-block;width:5px;height:5px;background:var(--lime);border-radius:50%;margin-right:6px"></span>持续更新中
        </div>
      </aside>`;
  }

  const footHost = document.querySelector("[data-foot]");
  if (footHost) {
    footHost.outerHTML = `
      <footer class="foot">
        <div class="wrap">
          <div class="foot__grid">
            <div>
              <h3>关于这份日志</h3>
              <p>课程作业之外，我更想留一份能复盘的过程记录：每周做了什么、卡在哪里、下一次准备怎么改。</p>
            </div>
            <div>
              <h3>页面索引</h3>
              <ul>
                <li><a href="profile.html">00 · 个人简介</a></li>
                <li><a href="index.html#course">01—06 课程记录</a></li>
                <li><a href="project.html">07 · 中期创客项目</a></li>
                <li><a href="log-1220.html">12.20 · 单日项目日志</a></li>
                <li><a href="log-1219.html">12.19 · 单日项目日志</a></li>
              </ul>
            </div>
            <div>
              <h3>参考资料</h3>
              <ul>
                <li><a href="https://docs.xiaozhi.me/zh/" target="_blank" rel="noreferrer">小智 AI 文档</a></li>
                <li><a href="https://github.com/78/xiaozhi-esp32" target="_blank" rel="noreferrer">xiaozhi-esp32 源码</a></li>
                <li><a href="https://git-scm.com/book/zh/v2" target="_blank" rel="noreferrer">Pro Git（中文版）</a></li>
              </ul>
            </div>
          </div>
          <div class="foot__bottom">
            <span>© <span data-year></span> 桑旭 · HTML LOG</span>
            <span>LAST UPDATE · 2026.12.20</span>
          </div>
        </div>
      </footer>`;
  }

  document.querySelectorAll("[data-year]").forEach((node) => {
    node.textContent = String(new Date().getFullYear());
  });

  const toggle = document.querySelector(".rail-toggle");
  const rail = document.querySelector(".rail");
  if (toggle && rail) {
    toggle.addEventListener("click", () => {
      const open = toggle.getAttribute("aria-expanded") === "true";
      toggle.setAttribute("aria-expanded", String(!open));
      rail.classList.toggle("is-open", !open);
    });
    rail.addEventListener("click", (e) => {
      if (e.target.closest("a")) {
        toggle.setAttribute("aria-expanded", "false");
        rail.classList.remove("is-open");
      }
    });
  }

  const bar = document.querySelector(".progress i");
  const onScroll = () => {
    if (!bar) return;
    const h = document.documentElement.scrollHeight - window.innerHeight;
    bar.style.width = h > 0 ? `${Math.min(100, (window.scrollY / h) * 100)}%` : "0";
  };
  onScroll();
  window.addEventListener("scroll", onScroll, { passive: true });
  window.addEventListener("resize", onScroll);

  const items = document.querySelectorAll(".reveal");
  if ("IntersectionObserver" in window && !window.matchMedia("(prefers-reduced-motion: reduce)").matches) {
    const io = new IntersectionObserver(
      (entries) => {
        entries.forEach((entry) => {
          if (entry.isIntersecting) {
            entry.target.classList.add("is-in");
            io.unobserve(entry.target);
          }
        });
      },
      { threshold: 0.12 }
    );
    items.forEach((el) => io.observe(el));
  } else {
    items.forEach((el) => el.classList.add("is-in"));
  }
})();