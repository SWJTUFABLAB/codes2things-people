/* ============================================================
   site.js — 阅读进度、滚动出现、图片灯箱、键盘翻页
   无依赖，全部功能都有降级：禁用 JS 时页面依然完整可读。
   ============================================================ */
(function () {
  "use strict";

  /* ---------- 阅读进度条 ---------- */
  var bar = document.querySelector(".scrollbar i");
  if (bar) {
    var update = function () {
      var h = document.documentElement;
      var max = h.scrollHeight - h.clientHeight;
      var p = max > 0 ? (h.scrollTop || document.body.scrollTop) / max : 0;
      bar.style.width = Math.min(100, Math.max(0, p * 100)) + "%";
    };
    update();
    window.addEventListener("scroll", update, { passive: true });
    window.addEventListener("resize", update);
  }

  /* ---------- 滚动出现 ---------- */
  var reveals = document.querySelectorAll(".reveal");
  if (reveals.length) {
    if ("IntersectionObserver" in window) {
      var io = new IntersectionObserver(
        function (entries) {
          entries.forEach(function (e) {
            if (e.isIntersecting) {
              e.target.classList.add("in");
              io.unobserve(e.target);
            }
          });
        },
        { rootMargin: "0px 0px -8% 0px", threshold: 0.05 }
      );
      reveals.forEach(function (el) {
        io.observe(el);
      });
    } else {
      reveals.forEach(function (el) {
        el.classList.add("in");
      });
    }
  }

  /* ---------- 图片灯箱 ---------- */
  var imgs = Array.prototype.slice.call(document.querySelectorAll(".fig img"));
  var box = null;
  var current = 0;

  function buildLightbox() {
    box = document.createElement("div");
    box.className = "lightbox";
    box.setAttribute("role", "dialog");
    box.setAttribute("aria-modal", "true");
    box.setAttribute("aria-label", "图片放大预览");
    box.innerHTML =
      '<button class="lightbox-close" type="button" aria-label="关闭">×</button>' +
      '<img alt="">' +
      '<div class="lightbox-bar"><span class="lb-cap"></span><span class="lb-idx"></span></div>';
    document.body.appendChild(box);

    box.addEventListener("click", function (e) {
      if (e.target === box || e.target.classList.contains("lightbox-close")) close();
    });
  }

  function caption(img) {
    var fig = img.closest("figure");
    var cap = fig && fig.querySelector("figcaption");
    return cap ? cap.textContent.replace(/\s+/g, " ").trim() : img.alt || "";
  }

  function show(i) {
    if (!imgs.length) return;
    if (!box) buildLightbox();
    current = (i + imgs.length) % imgs.length;
    var src = imgs[current].currentSrc || imgs[current].src;
    box.querySelector("img").src = src;
    box.querySelector("img").alt = imgs[current].alt || "";
    box.querySelector(".lb-cap").textContent = caption(imgs[current]);
    box.querySelector(".lb-idx").textContent =
      imgs.length > 1 ? current + 1 + " / " + imgs.length : "";
    box.classList.add("open");
    document.body.style.overflow = "hidden";
  }

  function close() {
    if (!box) return;
    box.classList.remove("open");
    document.body.style.overflow = "";
  }

  imgs.forEach(function (img, i) {
    img.addEventListener("click", function () {
      show(i);
    });
    img.setAttribute("tabindex", "0");
    img.setAttribute("role", "button");
    img.addEventListener("keydown", function (e) {
      if (e.key === "Enter" || e.key === " ") {
        e.preventDefault();
        show(i);
      }
    });
  });

  /* ---------- 键盘：Esc 关闭、左右切图、左右翻页 ---------- */
  var next = document.querySelector(".pager a.next");
  var prev = document.querySelector(".pager a.prev");

  document.addEventListener("keydown", function (e) {
    if (box && box.classList.contains("open")) {
      if (e.key === "Escape") close();
      if (e.key === "ArrowRight") show(current + 1);
      if (e.key === "ArrowLeft") show(current - 1);
      return;
    }
    var t = e.target;
    if (t && (t.tagName === "INPUT" || t.tagName === "TEXTAREA" || t.isContentEditable)) return;
    if (e.metaKey || e.ctrlKey || e.altKey) return;
    if (e.key === "ArrowRight" && next && !e.shiftKey) {
      window.location.href = next.getAttribute("href");
    } else if (e.key === "ArrowLeft" && prev) {
      window.location.href = prev.getAttribute("href");
    }
  });

  /* ---------- 当前导航高亮 ---------- */
  var herePath = location.pathname.split("/").pop() || "index.html";
  var hereHash = location.hash;
  document.querySelectorAll(".nav a").forEach(function (a) {
    var href = a.getAttribute("href") || "";
    var parts = href.split("#");
    var path = parts[0] || herePath;
    var hash = parts[1] ? "#" + parts[1] : "";
    var match = path === herePath && (hash ? hash === hereHash : !hereHash);
    if (match) a.setAttribute("aria-current", "page");
  });
})();
