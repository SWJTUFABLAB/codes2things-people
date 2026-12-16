/* 交互脚本：滚动显现、当前页导航、页脚年份、阅读进度条 */
(function () {
  "use strict";

  // 顶部阅读进度
  var bar = document.createElement("div");
  bar.style.cssText =
    "position:fixed;left:0;top:0;height:2px;width:0;z-index:60;" +
    "background:linear-gradient(90deg,#1b5ea8,#d9822b);transition:width .1s linear;";
  document.body.appendChild(bar);

  function onScroll() {
    var h = document.documentElement.scrollHeight - window.innerHeight;
    var p = h > 0 ? (window.scrollY / h) * 100 : 0;
    bar.style.width = p + "%";
  }
  window.addEventListener("scroll", onScroll, { passive: true });
  onScroll();

  // 滚动显现
  var items = document.querySelectorAll(".card, .shot, .table-wrap, .timeline li, .callout, .hero-card");
  if ("IntersectionObserver" in window) {
    var io = new IntersectionObserver(function (entries) {
      entries.forEach(function (e) {
        if (e.isIntersecting) {
          e.target.classList.add("in");
          io.unobserve(e.target);
        }
      });
    }, { rootMargin: "0px 0px -8% 0px", threshold: 0.06 });

    items.forEach(function (el, i) {
      el.classList.add("reveal");
      el.style.transitionDelay = Math.min(i % 6, 5) * 45 + "ms";
      io.observe(el);
    });
  }

  // 当前页高亮
  var here = location.pathname.split("/").pop() || "index.html";
  document.querySelectorAll(".site-nav a").forEach(function (a) {
    var href = a.getAttribute("href");
    if (href === here) a.setAttribute("aria-current", "page");
  });

  // 页脚年份
  var y = document.getElementById("year");
  if (y) y.textContent = new Date().getFullYear();

  // 代码块一键复制
  document.querySelectorAll(".code").forEach(function (block) {
    var btn = document.createElement("button");
    btn.textContent = "复制";
    btn.style.cssText =
      "position:absolute;right:10px;top:8px;font:12px/1.6 var(--mono);" +
      "padding:2px 9px;border-radius:6px;border:1px solid #2b3f55;" +
      "background:#17222f;color:#9fb4c9;cursor:pointer;";
    block.style.position = "relative";
    block.appendChild(btn);
    btn.addEventListener("click", function () {
      var text = block.innerText.replace(/复制\s*$/, "");
      if (navigator.clipboard) navigator.clipboard.writeText(text.trim());
      btn.textContent = "已复制";
      setTimeout(function () { btn.textContent = "复制"; }, 1400);
    });
  });
})();
