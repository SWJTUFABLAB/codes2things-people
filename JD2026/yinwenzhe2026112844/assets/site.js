/* Personal HTMLLog interaction layer: a quiet pastel mosaic + lightbox. */
(function () {
  "use strict";

  /* ------------------------------------------------------------------
     Background: a low-contrast pixel mosaic generated locally, no CDN.
     The slow drift is optional; reduced-motion users get a static frame.
  ------------------------------------------------------------------ */
  var canvas = document.getElementById("bg-mosaic");
  if (canvas && canvas.getContext) {
    var ctx = canvas.getContext("2d", { alpha: false });
    var cell = 15;
    var cols = 0;
    var rows = 0;
    var lastFrame = 0;
    var raf = 0;
    var prefersReduced = window.matchMedia &&
      window.matchMedia("(prefers-reduced-motion: reduce)").matches;

    var backgrounds = ["#eef6ee", "#f5e7d8", "#d8eef7", "#f5d9e5", "#def1e2"];
    var colours = [
      "rgba(171, 220, 190, .72)",
      "rgba(197, 223, 243, .78)",
      "rgba(246, 199, 219, .74)",
      "rgba(247, 231, 201, .72)",
      "rgba(205, 228, 205, .60)"
    ];

    function resizeCanvas() {
      var w = window.innerWidth;
      var h = window.innerHeight;
      var dpr = Math.min(window.devicePixelRatio || 1, 2);
      canvas.width = Math.round(w * dpr);
      canvas.height = Math.round(h * dpr);
      canvas.style.width = w + "px";
      canvas.style.height = h + "px";
      ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
      cols = Math.ceil(w / cell) + 1;
      rows = Math.ceil(h / cell) + 1;
    }

    function field(x, y, phase) {
      var a = Math.sin(x * 1.03 + phase * 0.55) +
              Math.sin(y * 1.23 - phase * 0.37) +
              Math.sin((x + y) * 0.57 + 1.6);
      var b = Math.cos(y * 0.91 + phase * 0.33) +
              Math.cos((x - y) * 0.62 + 0.9) +
              Math.cos(x * 0.78 - 0.45);
      var c = Math.sin(x * 0.81 + y * 0.33 + 0.4) +
              Math.cos(y * 1.06 - x * 0.22 - phase * 0.24);
      return (a + b + c) / 6.3;
    }

    function drawFrame(phase) {
      var w = canvas.clientWidth;
      var h = canvas.clientHeight;
      ctx.fillStyle = backgrounds[0];
      ctx.fillRect(0, 0, w, h);
      for (var gy = 0; gy < rows; gy++) {
        for (var gx = 0; gx < cols; gx++) {
          /* broad soft blobs + one finer field, still snapped to the pixel grid */
          var x = gx * cell;
          var y = gy * cell;
          var v = field(gx * 0.155, gy * 0.155, phase);
          var fine = field(gx * 0.26 + 11.3, gy * 0.26 - 4.7, phase * 0.6);
          var ci = -1;
          if (v > 0.11) {
            ci = (fine > 0.02) ? 2 : (fine < -0.18 ? 1 : 0);
          } else if (v < -0.16) {
            ci = (fine > 0.10) ? 3 : 4;
          }
          if (ci >= 0) {
            ctx.fillStyle = colours[ci];
            ctx.fillRect(x, y, cell + 0.6, cell + 0.6);
          }
        }
      }
    }

    function tick(now) {
      if (!lastFrame || now - lastFrame > 170) {
        lastFrame = now;
        drawFrame(now / 1000);
      }
      if (!prefersReduced) {
        raf = window.requestAnimationFrame(tick);
      }
    }

    function startBackground() {
      resizeCanvas();
      drawFrame(0);
      if (!prefersReduced) {
        raf = window.requestAnimationFrame(tick);
      }
    }

    var resizeTimer = 0;
    window.addEventListener("resize", function () {
      window.clearTimeout(resizeTimer);
      resizeTimer = window.setTimeout(function () {
        resizeCanvas();
        drawFrame(0);
      }, 130);
    });
    document.addEventListener("visibilitychange", function () {
      if (document.hidden) {
        window.cancelAnimationFrame(raf);
      } else if (!prefersReduced) {
        lastFrame = 0;
        raf = window.requestAnimationFrame(tick);
      }
    });

    startBackground();
  }

  /* ------------------------------------------------------------------
     Lightbox for figures and screenshots marked with .zoomable
  ------------------------------------------------------------------ */
  var zoomables = document.querySelectorAll("img.zoomable");
  if (!zoomables.length) return;

  var overlay = document.getElementById("lightbox");
  if (!overlay) {
    overlay = document.createElement("div");
    overlay.className = "lightbox";
    overlay.id = "lightbox";
    overlay.hidden = true;
    overlay.setAttribute("role", "dialog");
    overlay.setAttribute("aria-modal", "true");
    overlay.setAttribute("aria-label", "图片放大预览");
    overlay.innerHTML =
      '<button class="lightbox-close" type="button" aria-label="关闭图片预览">×</button>' +
      '<img id="lightbox-img" src="" alt="">' +
      '<div class="lightbox-hint">点击任意处或按 Esc 关闭</div>';
    document.body.appendChild(overlay);
  }
  var overlayImg = document.getElementById("lightbox-img");
  var closeButton = overlay.querySelector(".lightbox-close");

  function closeLightbox() {
    overlay.hidden = true;
    document.body.style.overflow = "";
    overlayImg.src = "";
  }

  zoomables.forEach(function (img) {
    img.setAttribute("tabindex", "0");
    img.setAttribute("role", "button");
    img.setAttribute("aria-label", (img.alt || "图片") + "（点击放大）");
    function openLightbox() {
      overlayImg.src = img.currentSrc || img.src;
      overlayImg.alt = img.alt || "图片放大预览";
      overlay.hidden = false;
      document.body.style.overflow = "hidden";
      closeButton.focus();
    }
    img.addEventListener("click", openLightbox);
    img.addEventListener("keydown", function (event) {
      if (event.key === "Enter" || event.key === " ") {
        event.preventDefault();
        openLightbox();
      }
    });
  });

  closeButton.addEventListener("click", function (event) {
    event.stopPropagation();
    closeLightbox();
  });
  overlay.addEventListener("click", closeLightbox);
  document.addEventListener("keydown", function (event) {
    if (event.key === "Escape" && !overlay.hidden) closeLightbox();
  });
})();
