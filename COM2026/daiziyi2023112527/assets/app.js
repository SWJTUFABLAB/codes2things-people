(function () {
  var root = document.documentElement;
  var KEY = "maker-theme";
  var toggle = document.getElementById("themeToggle");

  function applyButton() {
    if (!toggle) return;
    var dark = root.dataset.theme === "dark";
    toggle.textContent = dark ? "☀" : "☾";
    toggle.setAttribute("aria-label", dark ? "切换到浅色主题" : "切换到深色主题");
    toggle.setAttribute("title", dark ? "切换到浅色主题" : "切换到深色主题");
  }

  try {
    var saved = localStorage.getItem(KEY);
    if (saved === "light" || saved === "dark") root.dataset.theme = saved;
  } catch (e) {}

  applyButton();

  if (toggle) {
    toggle.addEventListener("click", function () {
      var next = root.dataset.theme === "dark" ? "light" : "dark";
      root.dataset.theme = next;
      try { localStorage.setItem(KEY, next); } catch (e) {}
      applyButton();
    });
  }

  var bar = document.querySelector(".progress span");
  if (bar) {
    var update = function () {
      var max = document.documentElement.scrollHeight - window.innerHeight;
      var ratio = max > 0 ? window.scrollY / max : 0;
      bar.style.transform = "scaleX(" + Math.max(0, Math.min(1, ratio)) + ")";
    };
    window.addEventListener("scroll", update, { passive: true });
    window.addEventListener("resize", update);
    update();
  }
})();
