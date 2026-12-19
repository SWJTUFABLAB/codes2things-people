/* ============================================================
   HTML Log 小工具（无依赖）
   1. 为页面里的 C/C++ 代码块加轻量语法高亮
   2. 代码块「复制」按钮
   脚本失效时页面内容依然可读，只是没有颜色和复制功能。
   ============================================================ */
(function () {
  "use strict";

  var KEYWORDS = new Set([
    "void", "int", "float", "double", "char", "bool", "long", "short",
    "unsigned", "const", "static", "volatile", "if", "else", "for",
    "while", "do", "return", "break", "continue", "switch", "case",
    "default", "struct", "class", "true", "false", "HIGH", "LOW",
    "OUTPUT", "INPUT", "INPUT_PULLUP", "LED_BUILTIN"
  ]);

  function esc(s) {
    return s.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;");
  }

  function highlight(src) {
    var re = /(\/\/[^\n]*|\/\*[\s\S]*?\*\/)|("(?:[^"\\]|\\.)*")|(^[ \t]*#[^\n]*)|(\b\d+(?:\.\d+)?\b)|([A-Za-z_]\w*)/gm;
    var out = "";
    var last = 0;
    var m;

    while ((m = re.exec(src)) !== null) {
      out += esc(src.slice(last, m.index));

      if (m[1]) {
        out += '<span class="tok-com">' + esc(m[1]) + "</span>";
      } else if (m[2]) {
        out += '<span class="tok-str">' + esc(m[2]) + "</span>";
      } else if (m[3]) {
        out += '<span class="tok-pp">' + esc(m[3]) + "</span>";
      } else if (m[4]) {
        out += '<span class="tok-num">' + esc(m[4]) + "</span>";
      } else if (m[5]) {
        var word = m[5];
        if (KEYWORDS.has(word)) {
          out += '<span class="tok-key">' + word + "</span>";
        } else if (/^\s*\(/.test(src.slice(m.index + word.length))) {
          out += '<span class="tok-fn">' + word + "</span>";
        } else {
          out += word;
        }
      }

      last = m.index + m[0].length;
    }

    return out + esc(src.slice(last));
  }

  function initHighlight() {
    var blocks = document.querySelectorAll("pre code");
    Array.prototype.forEach.call(blocks, function (code) {
      try {
        code.innerHTML = highlight(code.textContent);
      } catch (e) {
        /* 高亮失败就不动原内容 */
      }
    });
  }

  function initCopy() {
    document.addEventListener("click", function (ev) {
      var btn = ev.target.closest ? ev.target.closest("[data-copy]") : null;
      if (!btn) return;

      var target = document.querySelector(btn.getAttribute("data-copy"));
      if (!target) return;

      var text = target.textContent;
      var done = function () {
        var old = btn.textContent;
        btn.textContent = "已复制 ✓";
        btn.setAttribute("data-copied", "true");
        setTimeout(function () {
          btn.textContent = old;
          btn.removeAttribute("data-copied");
        }, 1600);
      };

      if (navigator.clipboard && window.isSecureContext) {
        navigator.clipboard.writeText(text).then(done, function () { fallback(text, done); });
      } else {
        fallback(text, done);
      }
    });
  }

  function fallback(text, done) {
    var ta = document.createElement("textarea");
    ta.value = text;
    ta.setAttribute("readonly", "");
    ta.style.position = "fixed";
    ta.style.top = "-1000px";
    document.body.appendChild(ta);
    ta.select();
    try { document.execCommand("copy"); done(); } catch (e) { /* 忽略 */ }
    document.body.removeChild(ta);
  }

  document.addEventListener("DOMContentLoaded", function () {
    initHighlight();
    initCopy();
  });
})();
