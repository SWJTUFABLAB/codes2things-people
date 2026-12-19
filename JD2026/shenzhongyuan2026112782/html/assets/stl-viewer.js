/* ============================================================
   极简 STL 查看器（原生 WebGL，无第三方依赖）。
   用法：在页面里放一个 <figure class="viewer" data-stl="路径.stl">，
   内部结构见 _template/index.html，本脚本会自动接管。
   支持拖动旋转、滚轮缩放、重置视角。
   ============================================================ */

(function () {
  "use strict";

  function parseBinaryStl(buffer) {
    var view = new DataView(buffer);
    var count = view.getUint32(80, true);
    var positions = new Float32Array(count * 9);
    var normals = new Float32Array(count * 9);
    var min = [Infinity, Infinity, Infinity];
    var max = [-Infinity, -Infinity, -Infinity];

    for (var i = 0; i < count; i++) {
      var offset = 84 + i * 50 + 12;
      var ax = view.getFloat32(offset, true);
      var ay = view.getFloat32(offset + 4, true);
      var az = view.getFloat32(offset + 8, true);
      var bx = view.getFloat32(offset + 12, true);
      var by = view.getFloat32(offset + 16, true);
      var bz = view.getFloat32(offset + 20, true);
      var cx = view.getFloat32(offset + 24, true);
      var cy = view.getFloat32(offset + 28, true);
      var cz = view.getFloat32(offset + 32, true);

      var ux = bx - ax, uy = by - ay, uz = bz - az;
      var vx = cx - ax, vy = cy - ay, vz = cz - az;
      var nx = uy * vz - uz * vy;
      var ny = uz * vx - ux * vz;
      var nz = ux * vy - uy * vx;
      var len = Math.hypot(nx, ny, nz) || 1;
      nx /= len;
      ny /= len;
      nz /= len;

      var base = i * 9;
      positions[base] = ax; positions[base + 1] = ay; positions[base + 2] = az;
      positions[base + 3] = bx; positions[base + 4] = by; positions[base + 5] = bz;
      positions[base + 6] = cx; positions[base + 7] = cy; positions[base + 8] = cz;
      for (var k = 0; k < 3; k++) {
        normals[base + k * 3] = nx;
        normals[base + k * 3 + 1] = ny;
        normals[base + k * 3 + 2] = nz;
      }

      var corners = [ax, ay, az, bx, by, bz, cx, cy, cz];
      for (var c = 0; c < 3; c++) {
        var x = corners[c * 3], y = corners[c * 3 + 1], z = corners[c * 3 + 2];
        if (x < min[0]) min[0] = x;
        if (y < min[1]) min[1] = y;
        if (z < min[2]) min[2] = z;
        if (x > max[0]) max[0] = x;
        if (y > max[1]) max[1] = y;
        if (z > max[2]) max[2] = z;
      }
    }

    return { positions: positions, normals: normals, min: min, max: max, count: count };
  }

  function parseAsciiStl(text) {
    var vertices = [];
    var re = /vertex\s+([-\d.eE+]+)\s+([-\d.eE+]+)\s+([-\d.eE+]+)/g;
    var m;
    while ((m = re.exec(text)) !== null) {
      vertices.push(parseFloat(m[1]), parseFloat(m[2]), parseFloat(m[3]));
    }
    var count = Math.floor(vertices.length / 9);
    var positions = new Float32Array(count * 9);
    var normals = new Float32Array(count * 9);
    var min = [Infinity, Infinity, Infinity];
    var max = [-Infinity, -Infinity, -Infinity];

    for (var i = 0; i < count; i++) {
      var base = i * 9;
      for (var v = 0; v < 9; v++) positions[base + v] = vertices[base + v];

      var ax = positions[base], ay = positions[base + 1], az = positions[base + 2];
      var bx = positions[base + 3], by = positions[base + 4], bz = positions[base + 5];
      var cx = positions[base + 6], cy = positions[base + 7], cz = positions[base + 8];
      var nx = (by - ay) * (cz - az) - (bz - az) * (cy - ay);
      var ny = (bz - az) * (cx - ax) - (bx - ax) * (cz - az);
      var nz = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
      var len = Math.hypot(nx, ny, nz) || 1;
      for (var k = 0; k < 3; k++) {
        normals[base + k * 3] = nx / len;
        normals[base + k * 3 + 1] = ny / len;
        normals[base + k * 3 + 2] = nz / len;
        var x = positions[base + k * 3], y = positions[base + k * 3 + 1], z = positions[base + k * 3 + 2];
        if (x < min[0]) min[0] = x;
        if (y < min[1]) min[1] = y;
        if (z < min[2]) min[2] = z;
        if (x > max[0]) max[0] = x;
        if (y > max[1]) max[1] = y;
        if (z > max[2]) max[2] = z;
      }
    }

    return { positions: positions, normals: normals, min: min, max: max, count: count };
  }

  function parseStl(buffer) {
    var size = buffer.byteLength;
    if (size >= 84) {
      var count = new DataView(buffer).getUint32(80, true);
      if (84 + count * 50 === size) return parseBinaryStl(buffer);
    }
    return parseAsciiStl(new TextDecoder("utf-8").decode(buffer));
  }

  function numberAttr(el, name, fallback) {
    var raw = el.getAttribute(name);
    if (raw === null || raw === "") return fallback;
    var value = parseFloat(raw);
    return isFinite(value) ? value : fallback;
  }

  var VERTEX_SHADER = [
    "attribute vec3 aPos;",
    "attribute vec3 aNormal;",
    "uniform mat3 uRot;",
    "uniform float uScale;",
    "uniform float uAspect;",
    "uniform float uZoom;",
    "varying vec3 vNormal;",
    "void main() {",
    "  vec3 p = uRot * (aPos * uScale);",
    "  vNormal = uRot * aNormal;",
    "  float dist = 3.2;",
    "  float w = dist - p.z;",
    "  float f = 2.2;",
    "  gl_Position = vec4(f * p.x * uZoom / (uAspect * w), f * p.y * uZoom / w, (w - dist) * 0.4, 1.0);",
    "}"
  ].join("\n");

  var FRAGMENT_SHADER = [
    "precision mediump float;",
    "varying vec3 vNormal;",
    "void main() {",
    "  vec3 n = normalize(vNormal);",
    "  vec3 l1 = normalize(vec3(0.45, 0.75, 1.0));",
    "  vec3 l2 = normalize(vec3(-0.8, -0.3, 0.35));",
    "  float d1 = abs(dot(n, l1));",
    "  float d2 = abs(dot(n, l2));",
    "  float rim = pow(1.0 - abs(n.z), 2.0);",
    "  vec3 base = vec3(0.55, 0.68, 0.80);",
    "  vec3 color = base * (0.22 + 0.68 * d1 + 0.22 * d2) + vec3(0.10, 0.38, 0.55) * rim;",
    "  gl_FragColor = vec4(color, 1.0);",
    "}"
  ].join("\n");

  function compile(gl, type, source) {
    var shader = gl.createShader(type);
    gl.shaderSource(shader, source);
    gl.compileShader(shader);
    if (!gl.getShaderParameter(shader, gl.COMPILE_STATUS)) {
      throw new Error(gl.getShaderInfoLog(shader) || "shader error");
    }
    return shader;
  }

  function buildProgram(gl) {
    var program = gl.createProgram();
    gl.attachShader(program, compile(gl, gl.VERTEX_SHADER, VERTEX_SHADER));
    gl.attachShader(program, compile(gl, gl.FRAGMENT_SHADER, FRAGMENT_SHADER));
    gl.linkProgram(program);
    if (!gl.getProgramParameter(program, gl.LINK_STATUS)) {
      throw new Error(gl.getProgramInfoLog(program) || "link error");
    }
    return program;
  }

  function setup(canvas) {
    var gl = canvas.getContext("webgl", { antialias: true, alpha: true });
    return gl;
  }

  function initViewer(figure) {
    var url = figure.getAttribute("data-stl");
    var label = figure.getAttribute("data-name") || url.split("/").pop();
    var canvas = figure.querySelector("canvas");
    var stage = figure.querySelector(".viewer-stage");
    var message = figure.querySelector(".viewer-msg");
    var nameEl = figure.querySelector(".viewer-name");

    if (!canvas || !stage) return;

    var gl = setup(canvas);
    if (!gl) {
      if (message) message.textContent = "浏览器不支持 WebGL，无法显示 3D 预览，可直接下载 STL 文件。";
      return;
    }

    var program, posBuffer, normBuffer, vertexCount = 0, ready = false;
    var defaultYaw = numberAttr(figure, "data-yaw", 0.55);
    var defaultPitch = numberAttr(figure, "data-pitch", 0.35);
    var yaw = defaultYaw, pitch = defaultPitch, zoom = 0.92, defaultZoom = 0.92;
    var scale = 1, aspect = 1;
    var halfX = 1, halfY = 1, halfZ = 1;
    var interacted = false;
    var reduceMotion = window.matchMedia("(prefers-reduced-motion: reduce)").matches;

    try {
      program = buildProgram(gl);
    } catch (err) {
      if (message) message.textContent = "3D 预览初始化失败：" + err.message;
      return;
    }

    gl.enable(gl.DEPTH_TEST);
    gl.clearColor(0, 0, 0, 0);

    var loc = {
      pos: gl.getAttribLocation(program, "aPos"),
      normal: gl.getAttribLocation(program, "aNormal"),
      rot: gl.getUniformLocation(program, "uRot"),
      scale: gl.getUniformLocation(program, "uScale"),
      aspect: gl.getUniformLocation(program, "uAspect"),
      zoom: gl.getUniformLocation(program, "uZoom")
    };

    function resize() {
      var dpr = Math.min(window.devicePixelRatio || 1, 2);
      var width = Math.max(1, Math.round(stage.clientWidth * dpr));
      var height = Math.max(1, Math.round(stage.clientHeight * dpr));
      if (canvas.width !== width || canvas.height !== height) {
        canvas.width = width;
        canvas.height = height;
      }
      aspect = width / height;
      render();
    }

    function rotationMatrix(y, p) {
      var cy = Math.cos(y), sy = Math.sin(y);
      var cp = Math.cos(p), sp = Math.sin(p);
      // R = Rx(pitch) * Ry(yaw)
      return new Float32Array([
        cy, sp * sy, -cp * sy,
        0, cp, sp,
        sy, -sp * cy, cp * cy
      ]);
    }

    // 用包围盒的 8 个角点估算当前视角下刚好放得下的缩放
    function fitZoom(y, p) {
      var m = rotationMatrix(y, p);
      var maxN = 0.001;
      for (var i = 0; i < 8; i++) {
        var x = (i & 1 ? 1 : -1) * halfX;
        var yy = (i & 2 ? 1 : -1) * halfY;
        var z = (i & 4 ? 1 : -1) * halfZ;
        var rx = m[0] * x + m[3] * yy + m[6] * z;
        var ry = m[1] * x + m[4] * yy + m[7] * z;
        var rz = m[2] * x + m[5] * yy + m[8] * z;
        var w = Math.max(0.6, 3.2 - rz);
        maxN = Math.max(maxN, Math.abs((2.2 * rx) / (aspect * w)), Math.abs((2.2 * ry) / w));
      }
      return Math.max(0.35, Math.min(8, 0.86 / maxN));
    }

    function render() {
      gl.viewport(0, 0, canvas.width, canvas.height);
      gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
      if (!ready) return;

      gl.useProgram(program);
      gl.uniformMatrix3fv(loc.rot, false, rotationMatrix(yaw, pitch));
      gl.uniform1f(loc.scale, scale);
      gl.uniform1f(loc.aspect, aspect);
      gl.uniform1f(loc.zoom, zoom);

      gl.bindBuffer(gl.ARRAY_BUFFER, posBuffer);
      gl.enableVertexAttribArray(loc.pos);
      gl.vertexAttribPointer(loc.pos, 3, gl.FLOAT, false, 0, 0);

      gl.bindBuffer(gl.ARRAY_BUFFER, normBuffer);
      gl.enableVertexAttribArray(loc.normal);
      gl.vertexAttribPointer(loc.normal, 3, gl.FLOAT, false, 0, 0);

      gl.drawArrays(gl.TRIANGLES, 0, vertexCount);
    }

    function loop() {
      if (!interacted && !reduceMotion && ready) {
        yaw += 0.002;
        render();
      }
      requestAnimationFrame(loop);
    }

    function reset() {
      yaw = defaultYaw;
      pitch = defaultPitch;
      defaultZoom = fitZoom(yaw, pitch);
      zoom = defaultZoom;
      interacted = false;
      render();
    }

    var resetBtn = figure.querySelector('[data-action="reset"]');
    if (resetBtn) resetBtn.addEventListener("click", reset);

    var dragging = false, lastX = 0, lastY = 0;
    canvas.addEventListener("pointerdown", function (event) {
      dragging = true;
      interacted = true;
      lastX = event.clientX;
      lastY = event.clientY;
      canvas.setPointerCapture(event.pointerId);
    });
    canvas.addEventListener("pointermove", function (event) {
      if (!dragging) return;
      yaw += (event.clientX - lastX) * 0.01;
      pitch += (event.clientY - lastY) * 0.01;
      pitch = Math.max(-1.45, Math.min(1.45, pitch));
      lastX = event.clientX;
      lastY = event.clientY;
      render();
    });
    function stopDrag(event) {
      dragging = false;
      if (event.pointerId !== undefined && canvas.hasPointerCapture(event.pointerId)) {
        canvas.releasePointerCapture(event.pointerId);
      }
    }
    canvas.addEventListener("pointerup", stopDrag);
    canvas.addEventListener("pointercancel", stopDrag);
    canvas.addEventListener(
      "wheel",
      function (event) {
        event.preventDefault();
        interacted = true;
        zoom = Math.max(0.45, Math.min(3.2, zoom * Math.exp(-event.deltaY * 0.0012)));
        render();
      },
      { passive: false }
    );

    if (window.ResizeObserver) {
      new ResizeObserver(resize).observe(stage);
    } else {
      window.addEventListener("resize", resize);
    }
    resize();

    fetch(url)
      .then(function (response) {
        if (!response.ok) throw new Error("HTTP " + response.status);
        return response.arrayBuffer();
      })
      .then(function (buffer) {
        var stl = parseStl(buffer);
        var maxExtent = Math.max(stl.max[0] - stl.min[0], stl.max[1] - stl.min[1], stl.max[2] - stl.min[2]) || 1;
        var cx = (stl.max[0] + stl.min[0]) / 2;
        var cy = (stl.max[1] + stl.min[1]) / 2;
        var cz = (stl.max[2] + stl.min[2]) / 2;

        halfX = (stl.max[0] - stl.min[0]) / maxExtent;
        halfY = (stl.max[1] - stl.min[1]) / maxExtent;
        halfZ = (stl.max[2] - stl.min[2]) / maxExtent;

        defaultZoom = fitZoom(defaultYaw, defaultPitch);
        zoom = defaultZoom;

        for (var i = 0; i < stl.positions.length; i += 3) {
          stl.positions[i] = (stl.positions[i] - cx) / maxExtent;
          stl.positions[i + 1] = (stl.positions[i + 1] - cy) / maxExtent;
          stl.positions[i + 2] = (stl.positions[i + 2] - cz) / maxExtent;
        }
        scale = 2;

        posBuffer = gl.createBuffer();
        gl.bindBuffer(gl.ARRAY_BUFFER, posBuffer);
        gl.bufferData(gl.ARRAY_BUFFER, stl.positions, gl.STATIC_DRAW);

        normBuffer = gl.createBuffer();
        gl.bindBuffer(gl.ARRAY_BUFFER, normBuffer);
        gl.bufferData(gl.ARRAY_BUFFER, stl.normals, gl.STATIC_DRAW);

        vertexCount = stl.count * 3;
        ready = true;
        if (message) message.remove();
        if (nameEl) {
          nameEl.textContent = label + " · " + stl.count.toLocaleString("zh-CN") + " 个三角面";
        }
        render();
        requestAnimationFrame(loop);
      })
      .catch(function (err) {
        if (message) {
          message.textContent =
            "无法读取模型：" + err.message +
            "。直接双击打开本地文件时浏览器会拦截读取，请用本地 HTTP 服务预览，或下载 STL 文件。";
        }
      });
  }

  function initAll() {
    var figures = document.querySelectorAll(".viewer[data-stl]");
    for (var i = 0; i < figures.length; i++) initViewer(figures[i]);
  }

  if (document.readyState === "loading") {
    document.addEventListener("DOMContentLoaded", initAll);
  } else {
    initAll();
  }
})();
