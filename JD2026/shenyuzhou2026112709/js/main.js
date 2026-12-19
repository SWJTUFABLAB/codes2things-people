
(() => {
  'use strict';
  const canvas = document.getElementById('neuralCanvas');
  if (canvas) {
    const ctx = canvas.getContext('2d');
    const resizeCanvas = () => { canvas.width = window.innerWidth; canvas.height = window.innerHeight; };
    resizeCanvas(); window.addEventListener('resize', resizeCanvas);
    const nodes = [];
    const nodeCount = 50;
    for (let i = 0; i < nodeCount; i++) {
      nodes.push({ x: Math.random() * canvas.width, y: Math.random() * canvas.height,
        vx: (Math.random() - 0.5) * 0.5, vy: (Math.random() - 0.5) * 0.5,
        radius: Math.random() * 2 + 1 });
    }
    function animate() {
      ctx.clearRect(0, 0, canvas.width, canvas.height);
      nodes.forEach(n => {
        n.x += n.vx; n.y += n.vy;
        if (n.x < 0 || n.x > canvas.width) n.vx *= -1;
        if (n.y < 0 || n.y > canvas.height) n.vy *= -1;
        ctx.beginPath(); ctx.arc(n.x, n.y, n.radius, 0, Math.PI * 2);
        ctx.fillStyle = 'rgba(0, 102, 204, 0.4)'; ctx.fill();
      });
      ctx.strokeStyle = 'rgba(0, 102, 204, 0.15)'; ctx.lineWidth = 0.5;
      for (let i = 0; i < nodes.length; i++) for (let j = i + 1; j < nodes.length; j++) {
        const dx = nodes[i].x - nodes[j].x, dy = nodes[i].y - nodes[j].y;
        if (Math.hypot(dx, dy) < 150) {
          ctx.beginPath(); ctx.moveTo(nodes[i].x, nodes[i].y); ctx.lineTo(nodes[j].x, nodes[j].y); ctx.stroke();
        }
      }
      requestAnimationFrame(animate);
    }
    animate();
  }

  const cursor = document.getElementById('cursor');
  if (cursor) {
    let mouseX = 0, mouseY = 0, cx = 0, cy = 0;
    document.addEventListener('mousemove', e => { mouseX = e.clientX; mouseY = e.clientY; });
    (function follow() {
      cx += (mouseX - cx) * 0.15; cy += (mouseY - cy) * 0.15;
      cursor.style.left = cx + 'px'; cursor.style.top = cy + 'px';
      requestAnimationFrame(follow);
    })();
    document.querySelectorAll('.project-card, .title, .bio-container, .back-btn, .page-nav a').forEach(el => {
      el.addEventListener('mouseenter', () => cursor.classList.add('hover'));
      el.addEventListener('mouseleave', () => cursor.classList.remove('hover'));
    });
  }

  let hasScrolled = false;
  window.addEventListener('scroll', () => {
    const landing = document.getElementById('landingPage');
    const projects = document.getElementById('projectsPage');
    if (!landing || !projects) return;
    if (window.scrollY > 100 && !hasScrolled) {
      hasScrolled = true;
      landing.classList.add('fade-out');
      projects.classList.add('visible');
      document.querySelectorAll('.project-card').forEach((card, index) => {
        setTimeout(() => card.classList.add('animate'), index * 120);
      });
    } else if (window.scrollY <= 50 && hasScrolled) {
      hasScrolled = false;
      projects.classList.remove('visible');
      landing.classList.remove('fade-out');
      document.querySelectorAll('.project-card').forEach(card => card.classList.remove('animate'));
    }
  });

  document.addEventListener('mousemove', e => {
    document.querySelectorAll('.project-card').forEach(card => {
      const rect = card.getBoundingClientRect();
      const x = e.clientX - rect.left, y = e.clientY - rect.top;
      if (x >= 0 && x <= rect.width && y >= 0 && y <= rect.height) {
        const rotateX = (y - rect.height / 2) / 12;
        const rotateY = (rect.width / 2 - x) / 12;
        card.style.transform = `perspective(1000px) rotateX(${rotateX}deg) rotateY(${rotateY}deg) translateY(-10px) scale(1.05)`;
      } else { card.style.transform = ''; }
    });
  });
})();
