/* 期末项目 HTMLLog 交互：图片放大、顶栏高亮、代码复制、网页联动模拟（12.20 固件规则）。无外部依赖。 */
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
  var navLinks = Array.prototype.slice.call(
    document.querySelectorAll('.nav-link[href^="#"]')
  );
  var sections = navLinks
    .map(function (link) {
      return document.getElementById(link.getAttribute("href").slice(1));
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

  /* ---------- 代码片段复制 ---------- */
  function legacyCopy(text) {
    var area = document.createElement("textarea");
    area.value = text;
    area.setAttribute("readonly", "");
    area.style.position = "fixed";
    area.style.top = "-1000px";
    area.style.opacity = "0";
    document.body.appendChild(area);
    area.select();
    var ok = false;
    try {
      ok = document.execCommand("copy");
    } catch (err) {
      ok = false;
    }
    document.body.removeChild(area);
    return ok;
  }

  document.querySelectorAll("[data-copy]").forEach(function (button) {
    button.addEventListener("click", function () {
      var card = button.closest(".code-card");
      var code = card ? card.querySelector("pre code") : null;
      var text = code ? code.textContent : "";
      var original = button.getAttribute("data-label") || button.textContent;

      function done(ok) {
        button.textContent = ok ? "已复制 ✓" : "请手动复制";
        button.classList.toggle("is-copied", ok);
        window.setTimeout(function () {
          button.textContent = original;
          button.classList.remove("is-copied");
        }, 1600);
      }

      if (navigator.clipboard && window.isSecureContext) {
        navigator.clipboard.writeText(text).then(
          function () {
            done(true);
          },
          function () {
            done(legacyCopy(text));
          }
        );
      } else {
        done(legacyCopy(text));
      }
    });
  });

  /* ---------- 网页联动模拟（12.20 固件规则；非实物） ---------- */
  var sim = document.getElementById("sim-app");
  if (sim) {
    var el = {
      roll: document.getElementById("sim-roll"),
      pitch: document.getElementById("sim-pitch"),
      thr: document.getElementById("sim-thr"),
      rollVal: document.getElementById("sim-roll-val"),
      pitchVal: document.getElementById("sim-pitch-val"),
      thrVal: document.getElementById("sim-thr-val"),
      thrControl: document.getElementById("sim-thr-control"),
      tiltVal: document.getElementById("sim-tilt-val"),
      statusText: document.getElementById("sim-status-text"),
      buzzerText: document.getElementById("sim-buzzer-text"),
      note: document.getElementById("sim-note"),
      oledTilt: document.getElementById("sim-oled-tilt"),
      oledWafer: document.getElementById("sim-oled-wafer"),
      thrTag: document.getElementById("sim-thr-tag"),
      thrBig: document.getElementById("sim-thr-big"),
      waferTag: document.getElementById("sim-wafer-tag"),
      waferBig: document.getElementById("sim-wafer-big"),
      oledBadge: document.getElementById("sim-oled-badge"),
      waferBadge: document.getElementById("sim-wafer-badge"),
      oledRoll: document.getElementById("sim-oled-roll"),
      oledPitch: document.getElementById("sim-oled-pitch"),
      oledTiltV: document.getElementById("sim-oled-tilt-v"),
      waferLine: document.getElementById("sim-wafer-line"),
      waferChip: document.getElementById("sim-wafer-chip"),
      waferWord: document.getElementById("sim-wafer-word"),
      waferR: document.getElementById("sim-wafer-r"),
      waferP: document.getElementById("sim-wafer-p"),
      btnZero: document.getElementById("sim-zero"),
      btnLevel: document.getElementById("sim-level"),
      btnFail: document.getElementById("sim-fail"),
      btnReset: document.getElementById("sim-reset")
    };

    var D2R = Math.PI / 180;
    var WAFER_CX = 38;
    var WAFER_CY = 32;
    var CHIP_HALF = 9;
    var MAX_OFFSET = 8;
    var FAIL_HOLD_MS = 300;
    var PASS_HYST = 0.3;
    var LOCK_MS = 1000;
    var BEEP_ON_MS = 200;
    var BEEP_OFF_MS = 300;
    var INITIAL = { roll: 12.3, pitch: -8.4, thr: 5.0 };

    var state = {
      roll: INITIAL.roll,
      pitch: INITIAL.pitch,
      thr: INITIAL.thr,
      armed: false,
      status: "PASS",
      overSince: null,
      lockUntil: 0,
      buzzerActive: false,
      buzzerOn: false,
      phaseStart: 0
    };

    function calcTilt(roll, pitch) {
      var c = Math.cos(roll * D2R) * Math.cos(pitch * D2R);
      c = Math.max(-1, Math.min(1, c));
      return Math.acos(c) / D2R;
    }

    function clamp(v, lo, hi) {
      return Math.max(lo, Math.min(hi, v));
    }

    function fmt(v) {
      var n = Math.abs(v) < 0.05 ? 0 : v;
      return (n >= 0 ? "+" : "") + n.toFixed(1) + "°";
    }

    function setBadge(node, mode) {
      if (!node) {
        return;
      }
      node.textContent = mode === "standby" ? "SET 0" : mode === "fail" ? "FAIL" : "PASS";
      node.classList.toggle("fail", mode === "fail");
      node.classList.toggle("pass", mode === "pass");
      node.classList.toggle("standby", mode === "standby");
    }

    function render(tilt, buzzerOn, now) {
      var rollS = fmt(state.roll);
      var pitchS = fmt(state.pitch);
      var tiltS = fmt(tilt);
      var thrS = state.thr.toFixed(1) + "°";
      var standby = !state.armed;
      var failed = state.armed && state.status === "FAIL";
      var pending = state.armed && state.status !== "FAIL" && state.overSince !== null;
      var locked = state.armed && now < state.lockUntil;

      if (el.rollVal) el.rollVal.textContent = rollS;
      if (el.pitchVal) el.pitchVal.textContent = pitchS;
      if (el.thrVal) el.thrVal.textContent = thrS;
      if (el.tiltVal) el.tiltVal.textContent = tiltS;
      if (el.roll) el.roll.setAttribute("aria-valuetext", rollS);
      if (el.pitch) el.pitch.setAttribute("aria-valuetext", pitchS);
      if (el.thr) el.thr.setAttribute("aria-valuetext", (locked ? "锁定中，" : "") + thrS);

      if (el.thr) {
        el.thr.disabled = locked;
      }
      if (el.thrControl) {
        el.thrControl.classList.toggle("is-locked", locked);
      }

      var tagText = locked ? "LOCK" : "THR";
      if (el.thrTag) el.thrTag.textContent = tagText;
      if (el.waferTag) el.waferTag.textContent = tagText;
      if (el.thrBig) el.thrBig.textContent = thrS;
      if (el.waferBig) el.waferBig.textContent = thrS;

      var badgeMode = standby ? "standby" : failed ? "fail" : "pass";
      setBadge(el.oledBadge, badgeMode);
      setBadge(el.waferBadge, badgeMode);

      var stateClass = standby ? "is-standby" : failed ? "is-fail" : pending ? "is-pending" : "is-pass";

      if (el.statusText) {
        el.statusText.textContent = standby
          ? "SET 0 · 未启用"
          : failed
            ? "FAIL"
            : pending
              ? "超差计时中…"
              : "PASS";
        el.statusText.className = stateClass;
      }

      if (el.buzzerText) {
        if (standby) {
          el.buzzerText.textContent = "静音 · 待命";
          el.buzzerText.className = "is-silent";
        } else if (failed) {
          el.buzzerText.textContent = buzzerOn ? "报警 · LOW 响" : "间歇 · HIGH 停";
          el.buzzerText.className = buzzerOn ? "is-alarm" : "is-pending";
        } else {
          el.buzzerText.textContent = "静音 · HIGH";
          el.buzzerText.className = "is-silent";
        }
      }

      if (el.note) {
        var noteText;
        if (standby) {
          noteText = "当前为 SET 0 待命：报警尚未启用，无论怎么倾斜都不会 FAIL，蜂鸣器保持静音。先点“调零并启用报警”或转动阈值再试。";
        } else if (locked) {
          noteText = "自动调零后 1 秒锁定中：小标签显示 LOCK，阈值保持 5.0°；此时旋转阈值会被丢弃、不累计（阈值滑块已禁用），角度与报警不受影响。";
        } else if (failed) {
          noteText = "已启用且超差：FAIL + 蜂鸣器 200 ms 响 / 300 ms 停；回落到低于 THR − 0.3° 才恢复 PASS，PASS 或传感器失联时立即静音。";
        } else if (pending) {
          noteText = "已超过阈值，正在累计 300 ms；期间回落到阈值内会重新计时。";
        } else {
          noteText = "报警已启用且当前合格（PASS）：超过阈值并持续 300 ms 才会 FAIL；编码器阈值已解锁，可继续调 1.0–10.0°。";
        }
        el.note.textContent = noteText;
        el.note.className = "sim-note " + stateClass;
      }

      if (el.oledRoll) el.oledRoll.textContent = rollS;
      if (el.oledPitch) el.oledPitch.textContent = pitchS;
      if (el.oledTiltV) el.oledTiltV.textContent = tiltS;

      [el.oledTilt, el.oledWafer].forEach(function (node) {
        if (!node) return;
        node.classList.toggle("is-standby", standby);
        node.classList.toggle("is-fail", failed);
        node.classList.toggle("is-pending", pending);
        node.classList.toggle("is-pass", !standby && !failed && !pending);
        node.classList.toggle("is-locked", locked);
      });

      if (el.waferWord) {
        el.waferWord.textContent = standby ? "SET ZERO" : failed ? "WARNING" : "ALIGNED";
        el.waferWord.className =
          "wafer-word" + (standby ? " is-standby" : failed ? " is-warning" : "");
      }
      if (el.waferR) el.waferR.textContent = rollS;
      if (el.waferP) el.waferP.textContent = pitchS;

      var dx = clamp(Math.round(state.roll), -MAX_OFFSET, MAX_OFFSET);
      var dy = clamp(Math.round(-state.pitch), -MAX_OFFSET, MAX_OFFSET);
      if (el.waferChip) {
        el.waferChip.setAttribute("x", String(WAFER_CX + dx - CHIP_HALF));
        el.waferChip.setAttribute("y", String(WAFER_CY + dy - CHIP_HALF));
      }
      if (el.waferLine) {
        el.waferLine.setAttribute("x2", String(WAFER_CX + dx));
        el.waferLine.setAttribute("y2", String(WAFER_CY + dy));
      }
    }

    function tick(now) {
      if (typeof now !== "number") {
        now = performance.now();
      }
      var tilt = calcTilt(state.roll, state.pitch);

      if (!state.armed) {
        state.status = "PASS";
        state.overSince = null;
      } else if (state.status === "PASS") {
        if (tilt > state.thr + 1e-9) {
          if (state.overSince === null) {
            state.overSince = now;
          } else if (now - state.overSince >= FAIL_HOLD_MS) {
            state.status = "FAIL";
            state.overSince = null;
            state.buzzerActive = false;
          }
        } else {
          state.overSince = null;
        }
      } else if (tilt < state.thr - PASS_HYST - 1e-9) {
        state.status = "PASS";
        state.overSince = null;
        state.buzzerActive = false;
        state.buzzerOn = false;
        state.phaseStart = now;
      }

      var buzzerOn = false;
      if (state.armed && state.status === "FAIL") {
        if (!state.buzzerActive) {
          state.buzzerActive = true;
          state.buzzerOn = true;
          state.phaseStart = now;
        } else {
          var elapsed = now - state.phaseStart;
          if (state.buzzerOn && elapsed >= BEEP_ON_MS) {
            state.buzzerOn = false;
            state.phaseStart = now;
          } else if (!state.buzzerOn && elapsed >= BEEP_OFF_MS) {
            state.buzzerOn = true;
            state.phaseStart = now;
          }
        }
        buzzerOn = state.buzzerOn;
      } else {
        state.buzzerActive = false;
        state.buzzerOn = false;
      }

      render(tilt, buzzerOn, now);
    }

    function syncSliders() {
      if (el.roll) el.roll.value = String(state.roll);
      if (el.pitch) el.pitch.value = String(state.pitch);
      if (el.thr) el.thr.value = String(state.thr);
    }

    function onInput() {
      state.roll = Number(el.roll.value);
      state.pitch = Number(el.pitch.value);
      if (!el.thr.disabled) {
        state.thr = Math.round(Number(el.thr.value) * 10) / 10;
      }
      tick(performance.now());
    }

    function zeroAndArm() {
      var now = performance.now();
      state.roll = 0;
      state.pitch = 0;
      state.thr = INITIAL.thr;
      state.armed = true;
      state.status = "PASS";
      state.overSince = null;
      state.lockUntil = now + LOCK_MS;
      state.buzzerActive = false;
      state.buzzerOn = false;
      state.phaseStart = now;
      syncSliders();
      tick(now);
    }

    function resetAll() {
      state.roll = INITIAL.roll;
      state.pitch = INITIAL.pitch;
      state.thr = INITIAL.thr;
      state.armed = false;
      state.status = "PASS";
      state.overSince = null;
      state.lockUntil = 0;
      state.buzzerActive = false;
      state.buzzerOn = false;
      state.phaseStart = 0;
      syncSliders();
      tick(performance.now());
    }

    if (el.roll && el.pitch && el.thr) {
      [el.roll, el.pitch, el.thr].forEach(function (input) {
        input.addEventListener("input", onInput);
      });

      if (el.btnZero) {
        el.btnZero.addEventListener("click", zeroAndArm);
      }

      if (el.btnLevel) {
        el.btnLevel.addEventListener("click", function () {
          var now = performance.now();
          state.roll = 0;
          state.pitch = 0;
          syncSliders();
          tick(now);
        });
      }

      if (el.btnFail) {
        el.btnFail.addEventListener("click", function () {
          state.roll = 8.0;
          state.pitch = -6.0;
          if (!el.thr.disabled) {
            state.thr = INITIAL.thr;
          }
          syncSliders();
          tick(performance.now());
        });
      }

      if (el.btnReset) {
        el.btnReset.addEventListener("click", resetAll);
      }

      tick(performance.now());
      window.setInterval(function () {
        tick(performance.now());
      }, 50);
    }
  }
})();
