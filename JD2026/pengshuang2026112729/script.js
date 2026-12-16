/* =========================================================
   从代码到实物 · JD2026 · HTMLLog
   交互脚本：阅读进度、素材占位、目录高亮、卡片入场
   ========================================================= */
(function () {
  "use strict";

  var reduceMotion = window.matchMedia("(prefers-reduced-motion: reduce)").matches;

  /* ---------- 1. 周页面：阅读进度条 ---------- */
  var progressBar = document.querySelector(".progress");
  if (progressBar) {
    var updateProgress = function () {
      var doc = document.documentElement;
      var max = doc.scrollHeight - window.innerHeight;
      var ratio = max > 0 ? window.scrollY / max : 0;
      progressBar.style.width = Math.min(100, Math.max(0, ratio * 100)) + "%";
    };
    updateProgress();
    window.addEventListener("scroll", updateProgress, { passive: true });
    window.addEventListener("resize", updateProgress);
  }

  /* ---------- 2. 图片 / 视频占位框 ---------- */
  Array.prototype.forEach.call(
    document.querySelectorAll(".media-frame"),
    function (frame) {
      var img = frame.querySelector("img");
      var video = frame.querySelector("video");

      var markLoaded = function () {
        frame.classList.add("loaded");
        frame.classList.remove("empty");
      };

      if (img) {
        if (img.complete && img.naturalWidth > 0) {
          markLoaded();
        } else {
          img.addEventListener("load", markLoaded);
          img.addEventListener("error", function () {
            frame.classList.add("empty");
          });
        }
      }

      if (video) {
        video.addEventListener("loadeddata", markLoaded);
        video.addEventListener("loadedmetadata", markLoaded);
        video.addEventListener("error", function () {
          frame.classList.add("empty");
        });
        if (video.readyState >= 2) {
          markLoaded();
        }
      }
    }
  );

  /* ---------- 3. 周页面：自动生成侧栏目录 + 高亮 ---------- */
  var toc = document.getElementById("toc");
  var sections = Array.prototype.slice.call(
    document.querySelectorAll(".article-body .sec")
  );

  if (toc && sections.length) {
    sections.forEach(function (sec, index) {
      var h2 = sec.querySelector("h2");
      if (!h2) return;
      if (!sec.id) sec.id = "sec-" + (index + 1);
      var a = document.createElement("a");
      a.href = "#" + sec.id;
      a.textContent = h2.textContent.replace(/^\s*\d+\s*/, "").trim();
      toc.appendChild(a);
    });

    var tocLinks = Array.prototype.slice.call(toc.querySelectorAll("a"));

    if ("IntersectionObserver" in window) {
      var spy = new IntersectionObserver(
        function (entries) {
          entries.forEach(function (entry) {
            if (!entry.isIntersecting) return;
            var id = entry.target.id;
            tocLinks.forEach(function (link) {
              link.classList.toggle(
                "is-active",
                link.getAttribute("href") === "#" + id
              );
            });
          });
        },
        { rootMargin: "-20% 0px -70% 0px", threshold: 0 }
      );
      sections.forEach(function (sec) {
        spy.observe(sec);
      });
    }
  }

  /* ---------- 4. 首页：卡片依次入场 ---------- */
  var cards = Array.prototype.slice.call(document.querySelectorAll(".week-card"));
  if (cards.length) {
    if (reduceMotion || !("IntersectionObserver" in window)) {
      cards.forEach(function (card) {
        card.classList.add("is-visible");
      });
    } else {
      var reveal = new IntersectionObserver(
        function (entries, observer) {
          entries.forEach(function (entry) {
            if (!entry.isIntersecting) return;
            var card = entry.target;
            var order = cards.indexOf(card);
            card.style.transitionDelay = Math.min(order, 6) * 55 + "ms";
            card.classList.add("is-visible");
            observer.unobserve(card);
          });
        },
        { rootMargin: "0px 0px -8% 0px", threshold: 0.08 }
      );
      cards.forEach(function (card) {
        reveal.observe(card);
      });
    }
  }
})();
