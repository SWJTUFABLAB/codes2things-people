/* =========================================================
   Local STL viewer for the 3D printing board.
   Loads Three.js + STLLoader + OrbitControls from js/vendor,
   and the embedded STL data from js/models-data.js.
   Works from file:// because the STL is embedded as base64.
   ========================================================= */
(function () {
  "use strict";

  const stages = Array.from(document.querySelectorAll("[data-model]"));
  if (!stages.length) return;

  function fail(stage, message) {
    stage.innerHTML = `<div class="model-stage__status">${message}</div>`;
    const card = stage.closest(".model-card");
    const reset = card ? card.querySelector("[data-model-reset]") : null;
    if (reset) reset.disabled = true;
  }

  if (!window.THREE || !window.THREE.STLLoader || !window.THREE.OrbitControls) {
    stages.forEach((stage) => fail(stage, "3D 预览库没有加载，可下载 STL 查看。"));
    return;
  }

  const models = window.LOG_MODELS || {};

  function decodeBase64(base64) {
    const binary = window.atob(base64);
    const bytes = new Uint8Array(binary.length);
    for (let index = 0; index < binary.length; index += 1) {
      bytes[index] = binary.charCodeAt(index);
    }
    return bytes.buffer;
  }

  function buildViewer(stage) {
    const key = stage.dataset.model;
    const entry = models[key];

    if (!entry || !entry.data) {
      fail(stage, "没有找到这个 3D 模型，可下载 STL 查看。");
      return;
    }

    let geometry;
    try {
      geometry = new THREE.STLLoader().parse(decodeBase64(entry.data));
      geometry.computeBoundingBox();
      geometry.computeVertexNormals();
    } catch (error) {
      console.error("[STL viewer]", error);
      fail(stage, "模型解析失败，可下载 STL 查看。");
      return;
    }

    const box = geometry.boundingBox;
    if (!box) {
      fail(stage, "模型没有有效的尺寸信息，可下载 STL 查看。");
      return;
    }

    const center = new THREE.Vector3();
    const size = new THREE.Vector3();
    box.getCenter(center);
    box.getSize(size);
    geometry.translate(-center.x, -center.y, -center.z);

    const maxDim = Math.max(size.x, size.y, size.z) || 1;

    const scene = new THREE.Scene();
    const camera = new THREE.PerspectiveCamera(30, 1, maxDim / 100, maxDim * 60);
    camera.up.set(0, 0, 1);

    let renderer;
    try {
      renderer = new THREE.WebGLRenderer({ antialias: true, alpha: true });
    } catch (error) {
      fail(stage, "当前浏览器无法启动 3D 预览，可下载 STL 查看。");
      return;
    }

    renderer.setPixelRatio(Math.min(window.devicePixelRatio || 1, 2));
    renderer.setClearColor(0x000000, 0);
    if ("outputEncoding" in renderer && THREE.sRGBEncoding) {
      renderer.outputEncoding = THREE.sRGBEncoding;
    }
    stage.appendChild(renderer.domElement);
    const status = stage.querySelector(".model-stage__status");
    if (status) status.remove();

    const controls = new THREE.OrbitControls(camera, renderer.domElement);
    controls.enableDamping = true;
    controls.dampingFactor = 0.08;
    controls.autoRotate = true;
    controls.autoRotateSpeed = 0.9;
    controls.minDistance = maxDim * 0.55;
    controls.maxDistance = maxDim * 4.5;
    controls.target.set(0, 0, 0);

    const material = new THREE.MeshStandardMaterial({
      color: 0x8cb9e8,
      metalness: 0.22,
      roughness: 0.48,
      side: THREE.DoubleSide
    });
    const mesh = new THREE.Mesh(geometry, material);
    scene.add(mesh);

    scene.add(new THREE.HemisphereLight(0xe9f4ff, 0x1a2a40, 1.05));

    const keyLight = new THREE.DirectionalLight(0xffffff, 1.15);
    keyLight.position.set(maxDim * 1.4, -maxDim * 1.8, maxDim * 2);
    scene.add(keyLight);

    const rimLight = new THREE.DirectionalLight(0x4fa4ff, 0.7);
    rimLight.position.set(-maxDim * 2, maxDim, maxDim * 0.8);
    scene.add(rimLight);

    function resetView() {
      const distance = maxDim * 1.45;
      camera.position.set(distance * 0.72, -distance, distance * 0.82);
      camera.up.set(0, 0, 1);
      controls.target.set(0, 0, 0);
      controls.update();
    }

    resetView();

    const card = stage.closest(".model-card");
    const resetButton = card ? card.querySelector("[data-model-reset]") : null;
    if (resetButton) {
      resetButton.addEventListener("click", () => {
        controls.autoRotate = true;
        resetView();
      });
    }

    renderer.domElement.addEventListener("pointerdown", () => {
      controls.autoRotate = false;
    });

    function resize() {
      const width = stage.clientWidth;
      const height = stage.clientHeight;
      if (!width || !height) return;
      renderer.setSize(width, height, false);
      camera.aspect = width / height;
      camera.updateProjectionMatrix();
    }

    if ("ResizeObserver" in window) {
      new ResizeObserver(resize).observe(stage);
    } else {
      window.addEventListener("resize", resize);
    }
    resize();

    function animate() {
      window.requestAnimationFrame(animate);
      controls.update();
      renderer.render(scene, camera);
    }

    animate();
  }

  stages.forEach(buildViewer);
})();
