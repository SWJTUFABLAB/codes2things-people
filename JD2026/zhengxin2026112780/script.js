/* HTMLLOG 交互：图片放大预览 + 顶栏导航高亮。无外部依赖。 */
(function () {
  "use strict";

  /* ---------- 图片放大预览 ---------- */
  var dialog = document.getElementById("lightbox");
  var lightboxImg = document.getElementById("lightbox-img");
  var lightboxTitle = document.getElementById("lightbox-title");
  var lightboxCap = document.getElementById("lightbox-cap");
  var lightboxClose = document.getElementById("lightbox-close");
  var lastTrigger = null;

  function closeLightbox() {
    if (dialog && dialog.open) {
      dialog.close();
    }
  }

  if (dialog && lightboxImg && lightboxTitle && lightboxCap && lightboxClose) {
    document.addEventListener("click", function (event) {
      var trigger = event.target.closest ? event.target.closest("[data-full]") : null;
      if (!trigger) {
        return;
      }

      event.preventDefault();
      lastTrigger = trigger;

      lightboxImg.src = trigger.getAttribute("data-full");
      lightboxImg.alt = trigger.getAttribute("data-alt") || "";
      lightboxTitle.textContent = trigger.getAttribute("data-title") || "图片预览";
      lightboxCap.textContent = trigger.getAttribute("data-caption") || "";

      if (typeof dialog.showModal === "function") {
        dialog.showModal();
      } else {
        window.open(trigger.getAttribute("data-full"), "_blank", "noopener");
      }
    });

    lightboxClose.addEventListener("click", closeLightbox);

    dialog.addEventListener("click", function (event) {
      if (event.target === dialog) {
        closeLightbox();
      }
    });

    dialog.addEventListener("close", function () {
      if (lastTrigger && typeof lastTrigger.focus === "function") {
        lastTrigger.focus();
      }
    });
  }

  /* ---------- 顶栏导航高亮 ---------- */
  var navLinks = Array.prototype.slice.call(document.querySelectorAll(".nav-link"));
  var sections = navLinks
    .map(function (link) {
      var id = link.getAttribute("href").slice(1);
      return document.getElementById(id);
    })
    .filter(Boolean);

  var ticking = false;

  function setActive(id) {
    navLinks.forEach(function (link) {
      var isActive = link.getAttribute("href") === "#" + id;
      link.classList.toggle("is-active", isActive);
      if (isActive) {
        link.setAttribute("aria-current", "true");
      } else {
        link.removeAttribute("aria-current");
      }
    });
  }

  function updateActiveSection() {
    ticking = false;
    var probe = window.scrollY + Math.min(window.innerHeight * 0.34, 260);
    var current = "";

    sections.forEach(function (section) {
      var top = section.getBoundingClientRect().top + window.scrollY;
      if (top <= probe) {
        current = section.id;
      }
    });

    setActive(current);
  }

  function onScrollOrResize() {
    if (!ticking) {
      ticking = true;
      window.requestAnimationFrame(updateActiveSection);
    }
  }

  if (sections.length) {
    window.addEventListener("scroll", onScrollOrResize, { passive: true });
    window.addEventListener("resize", onScrollOrResize);
    updateActiveSection();
  }
})();
