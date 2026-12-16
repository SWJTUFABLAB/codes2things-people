/* ============================================================
   由 assets/site-data.js 生成：
     · 页头（站名 / 个人信息 / 分页导航）
     · 首页的日志列表
     · 页脚的上一条 / 下一条
   页面只需声明 <body data-page="…" data-root="../">。
   ============================================================ */

(function () {
  var SITE = window.SITE;
  if (!SITE || !Array.isArray(SITE.pages)) return;

  var body = document.body;
  var root = body.getAttribute("data-root") || "";
  var current = body.getAttribute("data-page") || "";

  function esc(value) {
    return String(value).replace(/[&<>"]/g, function (ch) {
      return { "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;" }[ch];
    });
  }

  function pageHref(page) {
    return root + page.href + "index.html";
  }

  /* ---------- 页头 ---------- */

  var head = document.getElementById("site-head");
  if (head) {
    var navItems = SITE.pages
      .map(function (page) {
        var active = page.id === current ? ' aria-current="page"' : "";
        return '<li><a href="' + pageHref(page) + '"' + active + ">" + esc(page.nav) + "</a></li>";
      })
      .join("");

    head.innerHTML =
      '<h1 class="site-title"><a href="' + root + 'index.html">' + esc(SITE.title) + "</a></h1>" +
      '<p class="site-meta">' +
      esc(SITE.owner) + " · " + esc(SITE.meta) + " · " + esc(SITE.course) +
      "</p>" +
      '<nav class="site-nav" aria-label="分页导航"><ul>' + navItems + "</ul></nav>";
  }

  /* ---------- 首页列表 ---------- */

  var list = document.getElementById("log-list");
  if (list) {
    list.innerHTML = SITE.pages
      .map(function (page) {
        var tags = (page.tags || [])
          .map(function (tag) {
            return '<span class="tag">' + esc(tag) + "</span>";
          })
          .join("");
        return (
          '<li class="log-item"><a href="' + pageHref(page) + '">' +
          '<span class="log-no">' + esc(page.no) + "</span>" +
          "<span>" +
          '<span class="log-title">' + esc(page.title) + "</span>" +
          '<span class="log-sum">' + esc(page.summary) + "</span>" +
          '<span class="tags">' + tags + "</span>" +
          "</span>" +
          '<span class="log-date">' + esc(page.date) + "</span>" +
          "</a></li>"
        );
      })
      .join("");
  }

  /* ---------- 页脚翻页 ---------- */

  var foot = document.getElementById("site-foot");
  if (foot) {
    var index = -1;
    for (var i = 0; i < SITE.pages.length; i++) {
      if (SITE.pages[i].id === current) index = i;
    }

    var links = [];
    if (index > -1) {
      links.push('<li><a href="' + root + 'index.html">返回首页</a></li>');
    }
    if (index > 0) {
      var prev = SITE.pages[index - 1];
      links.push(
        '<li><a href="' + pageHref(prev) + '">← 上一条：' + esc(prev.no) + " " + esc(prev.title) + "</a></li>"
      );
    }
    if (index > -1 && index < SITE.pages.length - 1) {
      var next = SITE.pages[index + 1];
      links.push(
        '<li><a href="' + pageHref(next) + '">下一条：' + esc(next.no) + " " + esc(next.title) + " →</a></li>"
      );
    }

    foot.innerHTML =
      '<ul class="pager">' + links.join("") + "</ul>" +
      '<p class="foot-note">' + esc(SITE.title) + " · " + esc(SITE.owner) + " · " + esc(SITE.course) + "</p>";
  }
})();
