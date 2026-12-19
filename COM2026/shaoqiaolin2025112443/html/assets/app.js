/* ============================================================
   从代码到实物 · HTML Log
   渐进增强脚本：目录高亮 / 阅读进度 / 图片灯箱 / 代码复制
   所有内容在禁用 JS 时依然完整可读
   ============================================================ */
(function () {
  "use strict";

  /* ---------- 1. 侧边目录高亮当前页 ---------- */
  var current = window.location.pathname.split("/").pop() || "index.html";
  var navLinks = document.querySelectorAll(".navlist a, .topnav a");

  Array.prototype.forEach.call(navLinks, function (link) {
    var href = link.getAttribute("href") || "";
    if (href === current) {
      link.setAttribute("aria-current", "page");
    }
  });

  /* ---------- 2. 阅读进度条 ---------- */
  var bar = document.querySelector(".progress span");
  if (bar) {
    var updateProgress = function () {
      var doc = document.documentElement;
      var max = doc.scrollHeight - window.innerHeight;
      var ratio = max > 0 ? window.scrollY / max : 0;
      bar.style.width = Math.min(100, Math.max(0, ratio * 100)) + "%";
    };

    updateProgress();
    window.addEventListener("scroll", updateProgress, { passive: true });
    window.addEventListener("resize", updateProgress);
  }

  /* ---------- 3. 代码块复制按钮 ---------- */
  Array.prototype.forEach.call(document.querySelectorAll("pre.code"), function (pre) {
    var btn = document.createElement("button");
    btn.type = "button";
    btn.className = "copy-btn";
    btn.textContent = "COPY";

    btn.addEventListener("click", function () {
      var text = pre.querySelector("code") ? pre.querySelector("code").textContent : pre.textContent;

      var done = function () {
        btn.textContent = "COPIED";
        setTimeout(function () {
          btn.textContent = "COPY";
        }, 1400);
      };

      if (navigator.clipboard && window.isSecureContext) {
        navigator.clipboard.writeText(text).then(done, done);
        return;
      }

      // file:// 或非安全上下文的兜底方案
      var area = document.createElement("textarea");
      area.value = text;
      area.setAttribute("readonly", "readonly");
      area.style.position = "fixed";
      area.style.opacity = "0";
      document.body.appendChild(area);
      area.select();
      try {
        document.execCommand("copy");
      } catch (e) {
        /* 复制失败时静默忽略，不影响阅读 */
      }
      document.body.removeChild(area);
      done();
    });

    pre.appendChild(btn);
  });

  /* ---------- 4. 图片灯箱 ---------- */
  var figures = Array.prototype.slice.call(
    document.querySelectorAll("figure.shot img")
  );

  // 占位图不参与放大，替换成真实照片后自动生效
  figures = figures.filter(function (img) {
    return img.getAttribute("src").indexOf("_placeholder") === -1;
  });

  if (figures.length) {
    var dialog = document.createElement("dialog");
    dialog.className = "lightbox";
    dialog.innerHTML =
      '<button type="button" class="lb-close" aria-label="关闭">×</button>' +
      '<img alt="">' +
      '<p class="lb-caption"></p>';
    document.body.appendChild(dialog);

    var bigImg = dialog.querySelector("img");
    var caption = dialog.querySelector(".lb-caption");

    figures.forEach(function (img) {
      img.addEventListener("click", function () {
        var fig = img.closest("figure");
        var cap = fig ? fig.querySelector("figcaption") : null;
        bigImg.src = img.currentSrc || img.src;
        bigImg.alt = img.alt || "";
        caption.textContent = cap ? cap.textContent : img.alt || "";
        if (typeof dialog.showModal === "function") {
          dialog.showModal();
        }
      });
    });

    var close = function () {
      if (dialog.open) {
        dialog.close();
      }
    };

    dialog.querySelector(".lb-close").addEventListener("click", close);
    dialog.addEventListener("click", function (event) {
      // 点击图片以外的区域也关闭
      if (event.target === dialog) {
        close();
      }
    });
  }
})();
