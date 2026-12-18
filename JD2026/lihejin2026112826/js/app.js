(function () {
  "use strict";

  var here = location.pathname.split("/").pop() || "index.html";
  document.querySelectorAll(".site-nav a").forEach(function (a) {
    var target = (a.getAttribute("href") || "").split("#")[0];
    if (target && target === here) { a.classList.add("is-active"); }
  });

  document.querySelectorAll("[data-year]").forEach(function (el) {
    el.textContent = new Date().getFullYear();
  });

  function closeBox() {
    var box = document.querySelector(".lightbox");
    if (box) { box.remove(); document.removeEventListener("keydown", onKey); }
  }
  function onKey(e) { if (e.key === "Escape") { closeBox(); } }

  document.querySelectorAll("figure.figure img").forEach(function (img) {
    img.classList.add("zoomable");
    img.addEventListener("click", function () {
      if (document.querySelector(".lightbox")) { return; }
      var box = document.createElement("div");
      box.className = "lightbox";
      var big = document.createElement("img");
      big.src = img.currentSrc || img.src;
      big.alt = img.alt || "";
      box.appendChild(big);
      box.addEventListener("click", closeBox);
      document.body.appendChild(box);
      document.addEventListener("keydown", onKey);
    });
  });
})();
