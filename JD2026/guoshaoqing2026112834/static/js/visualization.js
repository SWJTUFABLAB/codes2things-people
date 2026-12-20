/**
 * Perlin Noise implementation (classic, efficient)
 * Used for procedural generation of the animated background mesh
 */

class PerlinNoise {
  constructor(seed = 0) {
    this.permutation = this.generatePermutation(seed);
    this.p = [...this.permutation, ...this.permutation];
  }

  generatePermutation(seed) {
    const p = Array.from({ length: 256 }, (_, i) => i);
    for (let i = 255; i > 0; i--) {
      const j = Math.floor(((seed + i) * 16807) % 256);
      [p[i], p[j]] = [p[j], p[i]];
    }
    return p;
  }

  fade(t) {
    return t * t * t * (t * (t * 6 - 15) + 10);
  }

  lerp(t, a, b) {
    return a + t * (b - a);
  }

  grad(hash, x, y, z) {
    const h = hash & 15;
    const u = h < 8 ? x : y;
    const v = h < 8 ? y : z;
    return ((h & 1) === 0 ? u : -u) + ((h & 2) === 0 ? v : -v);
  }

  noise(x, y, z = 0) {
    const xi = Math.floor(x) & 255;
    const yi = Math.floor(y) & 255;
    const zi = Math.floor(z) & 255;

    const xf = x - Math.floor(x);
    const yf = y - Math.floor(y);
    const zf = z - Math.floor(z);

    const u = this.fade(xf);
    const v = this.fade(yf);
    const w = this.fade(zf);

    const aa = this.p[this.p[xi] + yi];
    const ab = this.p[this.p[xi + 1] + yi];
    const ba = this.p[this.p[xi] + yi + 1];
    const bb = this.p[this.p[xi + 1] + yi + 1];

    const aaa = this.p[aa + zi];
    const aab = this.p[aa + zi + 1];
    const aba = this.p[ab + zi];
    const abb = this.p[ab + zi + 1];
    const baa = this.p[ba + zi];
    const bab = this.p[ba + zi + 1];
    const bba = this.p[bb + zi];
    const bbb = this.p[bb + zi + 1];

    const g000 = this.grad(aaa, xf, yf, zf);
    const g001 = this.grad(aab, xf, yf, zf - 1);
    const g010 = this.grad(aba, xf, yf - 1, zf);
    const g011 = this.grad(abb, xf, yf - 1, zf - 1);
    const g100 = this.grad(baa, xf - 1, yf, zf);
    const g101 = this.grad(bab, xf - 1, yf, zf - 1);
    const g110 = this.grad(bba, xf - 1, yf - 1, zf);
    const g111 = this.grad(bbb, xf - 1, yf - 1, zf - 1);

    const l00 = this.lerp(u, g000, g100);
    const l01 = this.lerp(u, g001, g101);
    const l10 = this.lerp(u, g010, g110);
    const l11 = this.lerp(u, g011, g111);

    const l0 = this.lerp(v, l00, l10);
    const l1 = this.lerp(v, l01, l11);

    return this.lerp(w, l0, l1);
  }
}

/**
 * 3D Visualization Engine
 * Generates a procedurally animated noise mesh on a canvas
 */
class NoiseVisualization {
  constructor(containerId, seed = 0) {
    this.container = document.getElementById(containerId);
    this.perlin = new PerlinNoise(seed);
    this.time = 0;
    this.animationSpeed = 0.004;
    this.noiseScale = 0.05;
    this.canvas = null;
    this.ctx = null;
    this.width = 0;
    this.height = 0;

    this.initCanvas();
    this.animate();
  }

  initCanvas() {
    this.canvas = document.createElement('canvas');
    this.canvas.style.width = '100%';
    this.canvas.style.height = '100%';
    this.canvas.style.display = 'block';
    this.container.appendChild(this.canvas);

    const rect = this.container.getBoundingClientRect();
    this.width = rect.width;
    this.height = rect.height;
    this.canvas.width = this.width;
    this.canvas.height = this.height;

    this.ctx = this.canvas.getContext('2d');
    window.addEventListener('resize', () => this.handleResize());
  }

  handleResize() {
    const rect = this.container.getBoundingClientRect();
    this.width = rect.width;
    this.height = rect.height;
    this.canvas.width = this.width;
    this.canvas.height = this.height;
  }

  drawNoiseVisualization() {
    this.ctx.fillStyle = '#0a0e27';
    this.ctx.fillRect(0, 0, this.width, this.height);

    const pixelSize = 8;
    const gridWidth = Math.ceil(this.width / pixelSize);
    const gridHeight = Math.ceil(this.height / pixelSize);

    for (let y = 0; y < gridHeight; y++) {
      for (let x = 0; x < gridWidth; x++) {
        const nx = x * this.noiseScale + this.time;
        const ny = y * this.noiseScale + this.time * 0.7;
        const value = this.perlin.noise(nx, ny, this.time * 0.5);

        const normalized = (value + 1) / 2;

        let hue, saturation, lightness;
        if (normalized < 0.33) {
          hue = 180;
          saturation = 100;
          lightness = 40 + normalized * 30;
        } else if (normalized < 0.66) {
          hue = 120;
          saturation = 100;
          lightness = 40 + (normalized - 0.33) * 30;
        } else {
          hue = 300;
          saturation = 100;
          lightness = 40 + (normalized - 0.66) * 30;
        }

        this.ctx.fillStyle = `hsl(${hue}, ${saturation}%, ${lightness}%)`;
        this.ctx.fillRect(x * pixelSize, y * pixelSize, pixelSize, pixelSize);

        if (x % 4 === 0 && y % 4 === 0 && normalized > 0.6) {
          const glowRadius = 2 + normalized * 3;
          const gradient = this.ctx.createRadialGradient(
            x * pixelSize + pixelSize / 2,
            y * pixelSize + pixelSize / 2,
            0,
            x * pixelSize + pixelSize / 2,
            y * pixelSize + pixelSize / 2,
            glowRadius
          );
          gradient.addColorStop(0, `hsla(${hue}, 100%, 60%, 0.3)`);
          gradient.addColorStop(1, `hsla(${hue}, 100%, 60%, 0)`);
          this.ctx.fillStyle = gradient;
          this.ctx.fillRect(
            x * pixelSize - glowRadius,
            y * pixelSize - glowRadius,
            pixelSize + glowRadius * 2,
            pixelSize + glowRadius * 2
          );
        }
      }
    }
  }

  animate() {
    this.drawNoiseVisualization();
    this.time += this.animationSpeed;
    requestAnimationFrame(() => this.animate());
  }
}

// Initialize on page load with a fixed seed
document.addEventListener('DOMContentLoaded', () => {
  const vizContainer = document.getElementById('noise-visualization');
  if (vizContainer) {
    new NoiseVisualization('noise-visualization', 42);
  }
});
