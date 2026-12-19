/* 造物手记 — shared interaction layer */
(() => {
  "use strict";

  const reduceMotion = window.matchMedia("(prefers-reduced-motion: reduce)").matches;
  const $ = (selector, root = document) => root.querySelector(selector);
  const $$ = (selector, root = document) => Array.from(root.querySelectorAll(selector));

  /* ---------------------------------------------------------
     Scroll progress + header state
     --------------------------------------------------------- */
  const header = $(".site-header");
  const progress = $(".scroll-progress i");
  let scrollTicking = false;

  function updateOnScroll() {
    const doc = document.documentElement;
    const max = doc.scrollHeight - window.innerHeight;
    const ratio = max > 0 ? Math.min(1, Math.max(0, window.scrollY / max)) : 0;
    if (progress) progress.style.transform = `scaleX(${ratio})`;
    if (header) header.classList.toggle("is-scrolled", window.scrollY > 18);
    scrollTicking = false;
  }

  window.addEventListener(
    "scroll",
    () => {
      if (!scrollTicking) {
        scrollTicking = true;
        window.requestAnimationFrame(updateOnScroll);
      }
    },
    { passive: true }
  );
  window.addEventListener("resize", updateOnScroll, { passive: true });
  updateOnScroll();

  /* ---------------------------------------------------------
     Mobile menu
     --------------------------------------------------------- */
  const menuToggle = $(".menu-toggle");
  const menuPanel = $("#site-menu");
  let menuReturnFocus = null;

  function setMenu(open) {
    if (!menuToggle || !menuPanel) return;
    menuToggle.setAttribute("aria-expanded", String(open));
    menuToggle.textContent = open ? "关闭" : "菜单";
    menuPanel.hidden = !open;
    menuPanel.classList.toggle("is-open", open);
    menuPanel.setAttribute("aria-hidden", String(!open));
    document.body.classList.toggle("menu-open", open);
    if (header) header.classList.toggle("is-menu-open", open);
    if (open) {
      menuReturnFocus = document.activeElement;
      menuPanel.focus({ preventScroll: true });
    } else if (menuReturnFocus && typeof menuReturnFocus.focus === "function") {
      menuReturnFocus.focus({ preventScroll: true });
      menuReturnFocus = null;
    }
  }

  if (menuToggle && menuPanel) {
    menuToggle.addEventListener("click", () => {
      setMenu(menuToggle.getAttribute("aria-expanded") !== "true");
    });

    menuPanel.addEventListener("click", (event) => {
      const link = event.target.closest("a");
      if (link) setMenu(false);
    });

    document.addEventListener("keydown", (event) => {
      if (event.key === "Escape" && !menuPanel.hidden) setMenu(false);
      if (event.key !== "Tab" || menuPanel.hidden) return;
      const focusables = $$("a, button", menuPanel).filter(
        (element) => !element.hasAttribute("disabled")
      );
      if (!focusables.length) return;
      const first = focusables[0];
      const last = focusables[focusables.length - 1];
      const activeInside = menuPanel.contains(document.activeElement) && document.activeElement !== menuPanel;
      if (event.shiftKey && (!activeInside || document.activeElement === first)) {
        event.preventDefault();
        last.focus();
      } else if (!event.shiftKey && document.activeElement === last) {
        event.preventDefault();
        first.focus();
      }
    });

    window.addEventListener("resize", () => {
      if (window.innerWidth > 1020 && !menuPanel.hidden) setMenu(false);
    });
  }

  /* ---------------------------------------------------------
     Reveal on scroll
     --------------------------------------------------------- */
  const revealItems = $$("[data-reveal]");
  if (revealItems.length) {
    if ("IntersectionObserver" in window && !reduceMotion) {
      const revealObserver = new IntersectionObserver(
        (entries, observer) => {
          entries.forEach((entry) => {
            if (entry.isIntersecting) {
              entry.target.classList.add("is-inview");
              observer.unobserve(entry.target);
            }
          });
        },
        { threshold: 0.05, rootMargin: "0px 0px -6% 0px" }
      );
      revealItems.forEach((item) => revealObserver.observe(item));
    } else {
      revealItems.forEach((item) => item.classList.add("is-inview"));
    }

    // A simple geometry fallback keeps the page reliable when the browser skips
    // IntersectionObserver frames during fast scrolling or background rendering.
    const revealInView = () => {
      const height = window.innerHeight;
      revealItems.forEach((item) => {
        if (item.classList.contains("is-inview")) return;
        const rect = item.getBoundingClientRect();
        if (rect.top < height * 0.94 && rect.bottom > -height * 0.05) {
          item.classList.add("is-inview");
        }
      });
    };
    window.addEventListener("scroll", revealInView, { passive: true });
    window.addEventListener("resize", revealInView, { passive: true });
    window.addEventListener("load", revealInView);
    revealInView();
  }

  /* ---------------------------------------------------------
     Hero canvas — a slowly turning gimbal of wire rings
     --------------------------------------------------------- */
  const heroCanvas = $("#hero-canvas");
  if (heroCanvas) {
    initHeroCanvas(heroCanvas);
  }

  function initHeroCanvas(canvas) {
    const ctx = canvas.getContext("2d");
    if (!ctx) return;
    const host = canvas.parentElement;
    const hero = canvas.closest(".hero");
    let width = 0;
    let height = 0;
    let dpr = 1;
    let frameId = 0;
    let isVisible = true;
    let startedAt = performance.now();
    const pointer = { x: 0, y: 0 };
    const pointerTarget = { x: 0, y: 0 };
    const cream = [242, 237, 226];
    const orange = [255, 90, 31];
    const ringCount = 132;

    const rings = [
      { radius: 1, plane: "xy", alpha: 0.56, dots: 0.24 },
      { radius: 0.77, plane: "xz", alpha: 0.46, dots: 0.2 },
      { radius: 0.54, plane: "yz", alpha: 0.7, dots: 0.44 },
    ];

    function pointOnRing(ring, index, count) {
      const angle = (index / count) * Math.PI * 2;
      const c = Math.cos(angle) * ring.radius;
      const s = Math.sin(angle) * ring.radius;
      if (ring.plane === "xy") return [c, s, 0];
      if (ring.plane === "xz") return [c, 0, s];
      return [0, c, s];
    }

    function rotatePoint([x, y, z], rx, ry, rz) {
      const cy = Math.cos(ry);
      const sy = Math.sin(ry);
      const x1 = x * cy + z * sy;
      const z1 = -x * sy + z * cy;

      const cx = Math.cos(rx);
      const sx = Math.sin(rx);
      const y2 = y * cx - z1 * sx;
      const z2 = y * sx + z1 * cx;

      const cz = Math.cos(rz);
      const sz = Math.sin(rz);
      return [x1 * cz - y2 * sz, x1 * sz + y2 * cz, z2];
    }

    function project([x, y, z], scale) {
      const perspective = 2.4 / (2.4 - z * 0.55);
      return {
        x: width / 2 + x * scale * perspective,
        y: height / 2 - y * scale * perspective,
        z,
        perspective,
      };
    }

    function resize() {
      const rect = host.getBoundingClientRect();
      width = Math.max(260, rect.width);
      height = Math.max(260, rect.height);
      dpr = Math.min(window.devicePixelRatio || 1, 2);
      canvas.width = Math.round(width * dpr);
      canvas.height = Math.round(height * dpr);
      ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    }

    function draw(now) {
      if (!width || !height) return;
      const elapsed = reduceMotion ? 1.8 : (now - startedAt) / 1000;
      pointer.x += (pointerTarget.x - pointer.x) * 0.055;
      pointer.y += (pointerTarget.y - pointer.y) * 0.055;

      const scale = Math.min(width, height) * 0.34;
      const rx = 0.58 + Math.sin(elapsed * 0.19) * 0.09 - pointer.y * 0.24;
      const ry = elapsed * 0.085 + pointer.x * 0.42;
      const rz = -0.13 + Math.sin(elapsed * 0.16) * 0.07;

      ctx.clearRect(0, 0, width, height);
      ctx.save();
      ctx.translate(width / 2, height / 2);

      // outer measuring circle and ticks
      const outer = Math.min(width, height) * 0.455;
      ctx.save();
      ctx.rotate(elapsed * 0.018);
      ctx.strokeStyle = "rgba(242,237,226,0.16)";
      ctx.lineWidth = 1;
      ctx.setLineDash([2, 9]);
      ctx.beginPath();
      ctx.arc(0, 0, outer, 0, Math.PI * 2);
      ctx.stroke();
      ctx.setLineDash([]);
      for (let i = 0; i < 48; i += 1) {
        const a = (i / 48) * Math.PI * 2;
        const inner = i % 4 === 0 ? outer - 9 : outer - 5;
        ctx.strokeStyle = "rgba(242,237,226,0.2)";
        ctx.beginPath();
        ctx.moveTo(Math.cos(a) * inner, Math.sin(a) * inner);
        ctx.lineTo(Math.cos(a) * outer, Math.sin(a) * outer);
        ctx.stroke();
      }
      ctx.restore();

      // horizontal guide
      ctx.strokeStyle = "rgba(242,237,226,0.09)";
      ctx.lineWidth = 1;
      ctx.beginPath();
      ctx.moveTo(-width * 0.44, 0);
      ctx.lineTo(width * 0.44, 0);
      ctx.stroke();

      const segments = [];
      const dots = [];

      rings.forEach((ring, ringIndex) => {
        for (let i = 0; i < ringCount; i += 1) {
          const a = rotatePoint(pointOnRing(ring, i, ringCount), rx, ry, rz);
          const b = rotatePoint(pointOnRing(ring, i + 1, ringCount), rx, ry, rz);
          const pa = project(a, scale);
          const pb = project(b, scale);
          segments.push({
            x1: pa.x,
            y1: pa.y,
            x2: pb.x,
            y2: pb.y,
            z: (a[2] + b[2]) / 2,
            color: ringIndex === 2 ? orange : cream,
            alpha: ring.alpha,
          });
          if (i % 4 === 0 || ringIndex === 2) {
            const p = project(a, scale);
            dots.push({
              x: p.x,
              y: p.y,
              z: a[2],
              radius: ringIndex === 2 ? 0.95 : 0.7,
              color: ringIndex === 2 ? orange : cream,
              alpha: ring.dots,
            });
          }
        }
      });

      // spokes from center to the largest ring
      for (let i = 0; i < 12; i += 1) {
        const p1 = rotatePoint([0, 0, 0], rx, ry, rz);
        const p2 = rotatePoint(
          pointOnRing(rings[0], Math.round((i / 12) * ringCount), ringCount),
          rx,
          ry,
          rz
        );
        const a = project(p1, scale);
        const b = project(p2, scale);
        segments.push({
          x1: a.x,
          y1: a.y,
          x2: b.x,
          y2: b.y,
          z: b.z * 0.5,
          color: cream,
          alpha: 0.22,
        });
      }

      segments.sort((a, b) => a.z - b.z);
      segments.forEach((segment) => {
        const depth = (segment.z + 1) / 2;
        ctx.strokeStyle = `rgba(${segment.color.join(",")},${0.06 + depth * segment.alpha})`;
        ctx.lineWidth = 0.72 + depth * 0.75;
        ctx.beginPath();
        ctx.moveTo(segment.x1 - width / 2, segment.y1 - height / 2);
        ctx.lineTo(segment.x2 - width / 2, segment.y2 - height / 2);
        ctx.stroke();
      });

      // central little chip-like cube
      const half = 0.18;
      const cube = [
        [-1, -1, -1],
        [1, -1, -1],
        [1, 1, -1],
        [-1, 1, -1],
        [-1, -1, 1],
        [1, -1, 1],
        [1, 1, 1],
        [-1, 1, 1],
      ].map(([x, y, z]) => {
        const p = project(rotatePoint([x * half, y * half, z * half], rx, ry, rz), scale);
        return { x: p.x - width / 2, y: p.y - height / 2 };
      });
      const edges = [
        [0, 1], [1, 2], [2, 3], [3, 0],
        [4, 5], [5, 6], [6, 7], [7, 4],
        [0, 4], [1, 5], [2, 6], [3, 7],
      ];
      ctx.lineWidth = 1;
      edges.forEach(([a, b]) => {
        ctx.strokeStyle = "rgba(255,90,31,0.8)";
        ctx.beginPath();
        ctx.moveTo(cube[a].x, cube[a].y);
        ctx.lineTo(cube[b].x, cube[b].y);
        ctx.stroke();
      });

      ctx.restore();

      dots.forEach((dot) => {
        const depth = (dot.z + 1) / 2;
        const x = dot.x;
        const y = dot.y;
        ctx.fillStyle = `rgba(${dot.color.join(",")},${0.14 + depth * dot.alpha})`;
        ctx.beginPath();
        ctx.arc(x, y, dot.radius + depth * 0.72, 0, Math.PI * 2);
        ctx.fill();
      });
    }

    function loop(now) {
      if (!isVisible) return;
      draw(now);
      frameId = window.requestAnimationFrame(loop);
    }

    function start() {
      window.cancelAnimationFrame(frameId);
      if (reduceMotion) {
        draw(performance.now());
        return;
      }
      startedAt = performance.now();
      frameId = window.requestAnimationFrame(loop);
    }

    resize();
    draw(performance.now());

    if ("ResizeObserver" in window) {
      const resizeObserver = new ResizeObserver(() => {
        resize();
        draw(performance.now());
      });
      resizeObserver.observe(host);
    } else {
      window.addEventListener("resize", () => {
        resize();
        draw(performance.now());
      });
    }

    if ("IntersectionObserver" in window) {
      const visibilityObserver = new IntersectionObserver((entries) => {
        entries.forEach((entry) => {
          isVisible = entry.isIntersecting;
          if (isVisible && !reduceMotion) start();
          if (!isVisible) window.cancelAnimationFrame(frameId);
        });
      });
      visibilityObserver.observe(canvas);
    }

    if (hero && !reduceMotion) {
      hero.addEventListener("pointermove", (event) => {
        pointerTarget.x = event.clientX / window.innerWidth - 0.5;
        pointerTarget.y = event.clientY / window.innerHeight - 0.5;
      });
      hero.addEventListener("pointerleave", () => {
        pointerTarget.x = 0;
        pointerTarget.y = 0;
      });
    }

    if (reduceMotion) {
      draw(performance.now());
    } else {
      start();
    }
  }

  /* ---------------------------------------------------------
     Mini piano — Web Audio API, no samples required
     --------------------------------------------------------- */
  const keyboard = $(".keyboard");
  if (keyboard) initPiano(keyboard);

  function initPiano(keyboardEl) {
    const notes = {
      C4: 261.63,
      "C#4": 277.18,
      D4: 293.66,
      "D#4": 311.13,
      E4: 329.63,
      F4: 349.23,
      "F#4": 369.99,
      G4: 392,
      "G#4": 415.3,
      A4: 440,
      "A#4": 466.16,
      B4: 493.88,
      C5: 523.25,
    };
    const noteLabel = $(".piano-note");
    const playButton = $(".piano-play");
    let audioContext = null;

    function getContext() {
      if (!audioContext) {
        const AudioCtor = window.AudioContext || window.webkitAudioContext;
        if (!AudioCtor) return null;
        audioContext = new AudioCtor();
      }
      if (audioContext.state === "suspended") audioContext.resume();
      return audioContext;
    }

    function pressVisual(note) {
      const keys = $$(`[data-note="${CSS.escape(note)}"]`, keyboardEl);
      keys.forEach((key) => key.classList.add("is-down"));
      window.setTimeout(() => {
        keys.forEach((key) => key.classList.remove("is-down"));
      }, 220);
    }

    function playNote(note, when = 0, duration = 1.55) {
      const frequency = notes[note];
      const ctx = getContext();
      if (!frequency || !ctx) return;

      const start = ctx.currentTime + when;
      const master = ctx.createGain();
      const filter = ctx.createBiquadFilter();
      filter.type = "lowpass";
      filter.frequency.value = 2300;
      filter.Q.value = 0.45;
      master.gain.setValueAtTime(0.0001, start);
      master.gain.exponentialRampToValueAtTime(0.14, start + 0.012);
      master.gain.exponentialRampToValueAtTime(0.0001, start + duration);
      master.connect(filter);
      filter.connect(ctx.destination);

      const partials = [
        { type: "triangle", multiple: 1, gain: 0.72 },
        { type: "sine", multiple: 2.01, gain: 0.16 },
        { type: "sine", multiple: 3.02, gain: 0.05 },
      ];

      partials.forEach((partial) => {
        const oscillator = ctx.createOscillator();
        const gain = ctx.createGain();
        oscillator.type = partial.type;
        oscillator.frequency.value = frequency * partial.multiple;
        oscillator.detune.value = partial.multiple === 1 ? 0 : 2;
        gain.gain.value = partial.gain;
        oscillator.connect(gain);
        gain.connect(master);
        oscillator.start(start);
        oscillator.stop(start + duration + 0.08);
      });

      if (noteLabel) noteLabel.textContent = note;
      pressVisual(note);
    }

    keyboardEl.addEventListener("click", (event) => {
      const key = event.target.closest("[data-note]");
      if (!key) return;
      playNote(key.dataset.note);
    });

    if (playButton) {
      playButton.addEventListener("click", () => {
        const sequence = ["E4", "G4", "B4", "C5", "B4", "G4", "E4"];
        sequence.forEach((note, index) => {
          window.setTimeout(() => {
            playNote(note, 0, 1.35);
          }, index * 255);
        });
      });
    }
  }

  /* ---------------------------------------------------------
     Tabs — used on the PCB lesson
     --------------------------------------------------------- */
  $$("[data-tabs]").forEach((tabs) => {
    const buttons = $$(".tab-btn", tabs);
    const panels = $$(".tab-panel", tabs);
    if (!buttons.length || !panels.length) return;

    const activate = (name, focus = false) => {
      buttons.forEach((button) => {
        const on = button.dataset.tab === name;
        button.classList.toggle("is-active", on);
        button.setAttribute("aria-selected", String(on));
        button.tabIndex = on ? 0 : -1;
        if (on && focus) button.focus();
      });
      panels.forEach((panel) => {
        const on = panel.dataset.panel === name;
        panel.classList.toggle("is-active", on);
        panel.hidden = !on;
      });
    };

    buttons.forEach((button, index) => {
      button.addEventListener("click", () => activate(button.dataset.tab));
      button.addEventListener("keydown", (event) => {
        const keys = ["ArrowLeft", "ArrowRight", "Home", "End"];
        if (!keys.includes(event.key)) return;
        event.preventDefault();
        let next = index;
        if (event.key === "ArrowLeft") next = (index - 1 + buttons.length) % buttons.length;
        if (event.key === "ArrowRight") next = (index + 1) % buttons.length;
        if (event.key === "Home") next = 0;
        if (event.key === "End") next = buttons.length - 1;
        activate(buttons[next].dataset.tab, true);
      });
    });

    const initial = buttons.find((button) => button.classList.contains("is-active")) || buttons[0];
    activate(initial.dataset.tab);
  });

  /* ---------------------------------------------------------
     Lightbox
     --------------------------------------------------------- */
  const lightbox = $("#lightbox");
  const lightboxImage = $("#lightbox-image");
  const lightboxCaption = $("#lightbox-caption");
  const lightboxClose = $(".lightbox-close");

  if (lightbox && lightboxImage) {
    $$("[data-lightbox-src]").forEach((trigger) => {
      trigger.addEventListener("click", () => {
        lightboxImage.src = trigger.dataset.lightboxSrc;
        lightboxImage.alt = trigger.dataset.lightboxAlt || "";
        if (lightboxCaption) {
          lightboxCaption.textContent = trigger.dataset.lightboxCaption || "";
        }
        if (typeof lightbox.showModal === "function") {
          lightbox.showModal();
        }
      });
    });

    if (lightboxClose) {
      lightboxClose.addEventListener("click", () => lightbox.close());
    }

    lightbox.addEventListener("click", (event) => {
      if (event.target === lightbox) lightbox.close();
    });
  }

  /* ---------------------------------------------------------
     Pause looping video for people who prefer less motion
     --------------------------------------------------------- */
  if (reduceMotion) {
    $$("video[autoplay]").forEach((video) => {
      video.autoplay = false;
      video.pause();
    });
  }
})();
