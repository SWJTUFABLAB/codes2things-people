document.addEventListener("DOMContentLoaded", function () {
  const links = Array.from(document.querySelectorAll(".side nav a"));
  const map = new Map();

  links.forEach(function (link) {
    const id = link.getAttribute("href").slice(1);
    const section = document.getElementById(id);
    if (section) map.set(id, link);
  });

  if ("IntersectionObserver" in window && map.size) {
    const observer = new IntersectionObserver(function (entries) {
      entries.forEach(function (entry) {
        if (!entry.isIntersecting) return;
        links.forEach(function (link) { link.classList.remove("active"); });
        const active = map.get(entry.target.id);
        if (active) {
          active.classList.add("active");
          active.scrollIntoView({ block: "nearest" });
        }
      });
    }, { rootMargin: "-20% 0px -70% 0px", threshold: 0 });

    map.forEach(function (_link, id) {
      const section = document.getElementById(id);
      if (section) observer.observe(section);
    });
  }
});
