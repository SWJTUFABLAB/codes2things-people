// 舵机角度时序图：10° 与 85° 两个位置，各停留 600 ms
(function () {
  var style = getComputedStyle(document.documentElement);
  var accent = style.getPropertyValue('--accent').trim();
  var muted = style.getPropertyValue('--muted').trim();
  var rule = style.getPropertyValue('--rule').trim();

  var el = document.getElementById('chart-servo');
  if (!el || !window.echarts) return;

  var chart = echarts.init(el, null, { renderer: 'svg' });

  chart.setOption({
    animation: false,
    grid: { left: 62, right: 30, top: 26, bottom: 54 },
    tooltip: {
      trigger: 'axis',
      appendToBody: true,
      formatter: function (params) {
        var p = params[0];
        return '时间 ' + p.value[0].toFixed(1) + ' s<br/>舵机角度 <b>' + p.value[1] + '°</b>';
      }
    },
    xAxis: {
      type: 'value',
      min: 0,
      max: 2.4,
      interval: 0.6,
      name: '时间 / s',
      nameLocation: 'middle',
      nameGap: 34,
      nameTextStyle: { color: muted, fontSize: 11 },
      axisLabel: {
        color: muted,
        fontSize: 11,
        formatter: function (v) { return v.toFixed(1) + 's'; }
      },
      axisTick: { show: false },
      axisLine: { lineStyle: { color: rule } },
      splitLine: { show: true, lineStyle: { color: rule, type: 'dashed' } }
    },
    yAxis: {
      type: 'value',
      min: 0,
      max: 100,
      interval: 20,
      axisLabel: {
        color: muted,
        fontSize: 11,
        formatter: '{value}°'
      },
      axisTick: { show: false },
      axisLine: { show: false },
      splitLine: { lineStyle: { color: rule, type: 'dashed' } }
    },
    series: [{
      type: 'line',
      step: 'end',
      symbol: 'circle',
      symbolSize: 7,
      data: [[0, 10], [0.6, 10], [0.6, 85], [1.2, 85], [1.2, 10], [1.8, 10], [1.8, 85], [2.4, 85]],
      lineStyle: { color: accent, width: 2 },
      itemStyle: { color: accent, borderColor: '#fff', borderWidth: 1.5 },
      areaStyle: { color: accent + '1a' }
    }]
  });

  window.addEventListener('resize', function () { chart.resize(); });
})();

// 旋涂机三档转速的程序设定曲线：1500 rpm/s 升速，恒速 30 s，3000 rpm/s 减速
(function () {
  var style = getComputedStyle(document.documentElement);
  var muted = style.getPropertyValue('--muted').trim();
  var rule = style.getPropertyValue('--rule').trim();
  var accent = style.getPropertyValue('--accent').trim();
  var accent2 = style.getPropertyValue('--accent2').trim();

  var el = document.getElementById('chart-spin');
  if (!el || !window.echarts) return;

  // 按固件里的参数生成目标转速曲线（目标值，不是实测）
  function profile(rpm) {
    var up = rpm / 1500, hold = 30, down = rpm / 3000;
    var pts = [], t;
    for (t = 0; t <= up; t += 0.05) pts.push([+t.toFixed(2), +(1500 * t).toFixed(0)]);
    for (t = up; t <= up + hold; t += 0.25) pts.push([+t.toFixed(2), rpm]);
    for (t = up + hold; t <= up + hold + down + 0.05; t += 0.05) {
      pts.push([+t.toFixed(2), Math.max(0, Math.round(rpm - 3000 * (t - up - hold)))]);
    }
    return pts;
  }

  var chart = echarts.init(el, null, { renderer: 'svg' });

  chart.setOption({
    animation: false,
    grid: { left: 64, right: 28, top: 54, bottom: 54 },
    legend: {
      top: 12,
      itemWidth: 16,
      itemHeight: 2,
      textStyle: { color: muted, fontSize: 11 },
      data: ['200 rpm', '400 rpm（受电机限制）', '800 rpm（受电机限制）']
    },
    tooltip: {
      trigger: 'axis',
      appendToBody: true,
      formatter: function (params) {
        var s = '时间 ' + params[0].value[0].toFixed(1) + ' s';
        params.forEach(function (p) {
          s += '<br/>' + p.seriesName + '：<b>' + p.value[1] + ' rpm</b>';
        });
        return s;
      }
    },
    xAxis: {
      type: 'value',
      min: 0,
      max: 34,
      interval: 5,
      name: '时间 / s',
      nameLocation: 'middle',
      nameGap: 34,
      nameTextStyle: { color: muted, fontSize: 11 },
      axisLabel: { color: muted, fontSize: 11, formatter: '{value}' },
      axisTick: { show: false },
      axisLine: { lineStyle: { color: rule } },
      splitLine: { show: true, lineStyle: { color: rule, type: 'dashed' } }
    },
    yAxis: {
      type: 'value',
      min: 0,
      max: 900,
      interval: 200,
      name: '转速 / rpm',
      nameTextStyle: { color: muted, fontSize: 11 },
      axisLabel: { color: muted, fontSize: 11 },
      axisTick: { show: false },
      axisLine: { show: false },
      splitLine: { lineStyle: { color: rule, type: 'dashed' } }
    },
    series: [
      {
        name: '200 rpm', type: 'line', showSymbol: false, smooth: false,
        data: profile(200),
        lineStyle: { color: accent, width: 2 },
        areaStyle: { color: accent + '12' }
      },
      {
        name: '400 rpm（受电机限制）', type: 'line', showSymbol: false, smooth: false,
        data: profile(400),
        lineStyle: { color: accent2, width: 1.6, type: 'dashed' }
      },
      {
        name: '800 rpm（受电机限制）', type: 'line', showSymbol: false, smooth: false,
        data: profile(800),
        lineStyle: { color: muted, width: 1.4, type: 'dashed' }
      }
    ]
  });

  window.addEventListener('resize', function () { chart.resize(); });
})();
