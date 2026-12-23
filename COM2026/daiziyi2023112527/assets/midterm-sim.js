(function () {
  var lid = document.getElementById("simLid");
  var led = document.getElementById("simLed");
  var btn = document.getElementById("simToggle");
  var stateEl = document.getElementById("simState");
  var angleEl = document.getElementById("simAngle");
  var serial = document.getElementById("simSerial");

  if (!lid || !btn || !stateEl || !angleEl || !serial) return;

  var open = false;
  var angle = 0;
  var busy = false;

  function render() {
    lid.style.transform = "rotate(" + (-angle) + "deg)";
    angleEl.textContent = angle + "°";
  }

  function showLog() {
    serial.textContent =
      "serial · 按键切换\n" +
      "状态：" + (open ? "OPEN" : "CLOSE") + "\n" +
      "舵机角度：" + angle + "°";
  }

  function moveTo(target) {
    if (busy) return;
    busy = true;
    btn.disabled = true;

    var step = target > angle ? 2 : -2;
    var timer = setInterval(function () {
      angle += step;
      var reached = (step > 0 && angle >= target) || (step < 0 && angle <= target);

      if (!reached) {
        render();
        return;
      }

      angle = target;
      clearInterval(timer);
      busy = false;
      btn.disabled = false;
      open = target > 0;
      stateEl.textContent = open ? "OPEN" : "CLOSE";
      led.classList.toggle("is-on", open);
      showLog();
      render();
    }, 20);
  }

  btn.addEventListener("click", function () {
    if (busy) return;
    moveTo(open ? 0 : 90);
  });

  render();
  showLog();
})();
