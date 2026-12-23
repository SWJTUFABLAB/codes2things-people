(() => {
    "use strict";

    const progressBar = document.querySelector("#reading-progress");
    const revealElements = [...document.querySelectorAll(".reveal")];
    const navLinks = [...document.querySelectorAll(".site-nav a")];
    const navSections = navLinks
        .map((link) => document.querySelector(link.getAttribute("href")))
        .filter(Boolean);

    let scrollScheduled = false;

    function updateReadingProgress() {
        const scrollable = document.documentElement.scrollHeight - window.innerHeight;
        const progress = scrollable > 0 ? window.scrollY / scrollable : 0;
        progressBar.style.width = `${Math.min(1, Math.max(0, progress)) * 100}%`;
        scrollScheduled = false;
    }

    window.addEventListener(
        "scroll",
        () => {
            if (!scrollScheduled) {
                scrollScheduled = true;
                window.requestAnimationFrame(updateReadingProgress);
            }
        },
        { passive: true }
    );

    updateReadingProgress();

    if ("IntersectionObserver" in window) {
        const revealObserver = new IntersectionObserver(
            (entries, observer) => {
                entries.forEach((entry) => {
                    if (!entry.isIntersecting) {
                        return;
                    }

                    entry.target.classList.add("is-visible");
                    observer.unobserve(entry.target);
                });
            },
            {
                rootMargin: "0px 0px -8% 0px",
                threshold: 0.08,
            }
        );

        revealElements.forEach((element) => revealObserver.observe(element));

        const navObserver = new IntersectionObserver(
            (entries) => {
                const visibleEntries = entries
                    .filter((entry) => entry.isIntersecting)
                    .sort((a, b) => b.intersectionRatio - a.intersectionRatio);

                if (!visibleEntries.length) {
                    return;
                }

                const activeId = `#${visibleEntries[0].target.id}`;
                navLinks.forEach((link) => {
                    const active = link.getAttribute("href") === activeId;
                    link.classList.toggle("is-active", active);
                    if (active) {
                        link.setAttribute("aria-current", "location");
                    } else {
                        link.removeAttribute("aria-current");
                    }
                });
            },
            {
                rootMargin: "-18% 0px -68% 0px",
                threshold: [0, 0.15, 0.35],
            }
        );

        navSections.forEach((section) => navObserver.observe(section));
    } else {
        revealElements.forEach((element) => element.classList.add("is-visible"));
    }

    const lightbox = document.querySelector("#lightbox");
    const lightboxImage = lightbox.querySelector("img");
    const lightboxCaption = lightbox.querySelector("p");
    const lightboxClose = lightbox.querySelector(".lightbox-close");
    const zoomableItems = [...document.querySelectorAll(".zoomable")];

    zoomableItems.forEach((item) => {
        const image = item.querySelector("img");
        if (!image) {
            return;
        }

        item.tabIndex = 0;
        item.setAttribute("role", "button");
        item.setAttribute("aria-label", `放大大图：${image.alt}`);

        const open = () => {
            lightboxImage.src = image.currentSrc || image.src;
            lightboxImage.alt = image.alt;
            lightboxCaption.textContent =
                item.dataset.caption || image.alt || "项目过程图片";
            document.body.classList.add("lightbox-open");
            lightbox.showModal();
        };

        item.addEventListener("click", open);
        item.addEventListener("keydown", (event) => {
            if (event.key === "Enter" || event.key === " ") {
                event.preventDefault();
                open();
            }
        });
    });

    lightboxClose.addEventListener("click", () => lightbox.close());

    lightbox.addEventListener("click", (event) => {
        if (event.target === lightbox) {
            lightbox.close();
        }
    });

    lightbox.addEventListener("close", () => {
        document.body.classList.remove("lightbox-open");
        lightboxImage.removeAttribute("src");
    });

})();
