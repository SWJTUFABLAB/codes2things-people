(() => {
  if (window.self !== window.top) {
    const link = document.querySelector(".hack-promo .go");
    link.href = "final.html";
    link.firstChild.nodeValue = "查看制作日程 ";
  }
  const viewer = document.querySelector(".viewer");
  const panel = viewer.querySelector(".stage");
  const switches = [...viewer.querySelectorAll("[data-view]")];
  const modes = switches.map(button => button.dataset.view);
  const screen = viewer.querySelector(".display");

  function select(mode) {
    if (!modes.includes(mode) || viewer.dataset.mode === mode) return;
    viewer.dataset.mode = mode;
    switches.forEach(button => {
      const current = button.dataset.view === mode;
      button.setAttribute("aria-pressed", String(current));
      viewer.querySelector("." + button.dataset.view).hidden = !current;
    });
    screen.setAttribute("aria-pressed", "false");
  }

  switches.forEach((button, i) => {
    button.addEventListener("click", () => select(modes[i]));
    button.addEventListener("keydown", event => {
      const step = { ArrowLeft: -1, ArrowRight: 1 }[event.key];
      if (!step) return;
      event.preventDefault();
      const next = switches[(i + step + modes.length) % modes.length];
      next.focus();
      next.click();
    });
  });

  // The little display is a silent illustration. No audio or microphone permissions.
  screen.addEventListener("click", () => {
    screen.setAttribute("aria-pressed", String(screen.getAttribute("aria-pressed") !== "true"));
  });

  // Allow horizontal swipes without interfering with vertical page scrolling.
  let start;
  let swiped = false;
  panel.addEventListener("pointerdown", event => {
    swiped = false;
    start = event.pointerType === "touch" && event.isPrimary
      ? [event.clientX, event.clientY] : null;
  });
  panel.addEventListener("pointercancel", () => { start = null; });
  panel.addEventListener("pointerup", event => {
    if (!start) return;
    const dx = start[0] - event.clientX;
    const dy = start[1] - event.clientY;
    start = null;
    if (Math.abs(dx) < 44 || Math.abs(dx) < Math.abs(dy) * 1.6) return;
    swiped = true;
    select(modes[(modes.indexOf(viewer.dataset.mode) + Math.sign(dx) + modes.length) % modes.length]);
  });
  panel.addEventListener("click", event => {
    if (swiped && event.detail) {
      event.preventDefault();
      event.stopPropagation();
    }
    swiped = false;
  }, true);

  const rows = document.querySelectorAll(".log-row");
  function highlight(row) {
    rows.forEach(link => link.classList.toggle("highlighted", link === row));
  }
  rows.forEach(row => {
    row.addEventListener("pointerenter", () => highlight(row));
    row.addEventListener("focus", () => highlight(row));
  });
})();
