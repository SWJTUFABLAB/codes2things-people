<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>李舒钰 · 大功率半导体 · 个人介绍</title>
  <style>
    /* 干净、现代、半导体感的配色 —— 冷色基调 + 少许暖色点缀 */
    * {
      margin: 0;
      padding: 0;
      box-sizing: border-box;
    }

    body {
      background: linear-gradient(145deg, #0b1a2e 0%, #1b2f44 100%);
      font-family: 'Inter', 'Segoe UI', Roboto, system-ui, -apple-system, sans-serif;
      min-height: 100vh;
      display: flex;
      align-items: center;
      justify-content: center;
      padding: 2rem 1rem;
      color: #e9f1f9;
    }

    /* 主卡片 —— 像一片晶圆/芯片的封装 */
    .card {
      max-width: 1100px;
      width: 100%;
      background: rgba(18, 30, 45, 0.85);
      backdrop-filter: blur(12px);
      -webkit-backdrop-filter: blur(12px);
      border-radius: 2.5rem;
      border: 1px solid rgba(100, 180, 255, 0.25);
      box-shadow: 0 30px 50px -20px rgba(0, 0, 0, 0.8), 0 0 0 1px rgba(70, 150, 255, 0.1) inset;
      padding: 2.5rem 2.8rem;
      transition: all 0.2s ease;
    }

    /* 头部区域 —— 姓名 + 专业标签 */
    .identity {
      display: flex;
      flex-wrap: wrap;
      align-items: baseline;
      gap: 1rem 1.5rem;
      margin-bottom: 2.5rem;
      border-bottom: 2px solid rgba(64, 164, 255, 0.3);
      padding-bottom: 1.5rem;
    }

    .name {
      font-size: 3.2rem;
      font-weight: 700;
      letter-spacing: -0.02em;
      background: linear-gradient(135deg, #ffffff 0%, #aad0ff 100%);
      -webkit-background-clip: text;
      background-clip: text;
      color: transparent;
      line-height: 1.1;
      text-shadow: 0 2px 10px rgba(0, 160, 255, 0.3);
    }

    .badge {
      background: rgba(0, 140, 255, 0.18);
      border: 1.5px solid #2f7fd0;
      padding: 0.5rem 1.3rem;
      border-radius: 40px;
      font-size: 1.1rem;
      font-weight: 500;
      color: #b3daff;
      letter-spacing: 0.3px;
      box-shadow: 0 0 12px rgba(0, 140, 255, 0.2);
      white-space: nowrap;
    }

    /* 三个核心模块网格 */
    .grid {
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(280px, 1fr));
      gap: 1.8rem;
      margin-top: 1.2rem;
    }

    /* 每个卡片 / 区块 */
    .block {
      background: rgba(8, 20, 34, 0.7);
      border-radius: 1.8rem;
      padding: 1.8rem 1.8rem 2rem;
      border: 1px solid rgba(70, 150, 255, 0.25);
      box-shadow: 0 8px 20px -8px rgba(0, 0, 0, 0.5);
      transition: transform 0.15s ease, border-color 0.2s;
      backdrop-filter: blur(4px);
      display: flex;
      flex-direction: column;
    }

    .block:hover {
      border-color: rgba(100, 190, 255, 0.7);
      transform: translateY(-3px);
    }

    /* 每个区块的小标题 —— 带图标感 */
    .block-title {
      display: flex;
      align-items: center;
      gap: 0.7rem;
      font-size: 1.3rem;
      font-weight: 600;
      text-transform: uppercase;
      letter-spacing: 1px;
      color: #9ac7ff;
      margin-bottom: 1.5rem;
      border-left: 4px solid #2f7fd0;
      padding-left: 1rem;
    }

    .block-title span {
      font-size: 1.7rem;
      line-height: 1;
    }

    /* 正文内容 */
    .block-content {
      font-size: 1rem;
      line-height: 1.7;
      color: #d0e2f5;
      flex: 1;
    }

    .block-content p {
      margin-bottom: 1rem;
    }

    .block-content p:last-child {
      margin-bottom: 0;
    }

    /* 高亮某些关键词 */
    .highlight {
      color: #8bc2ff;
      font-weight: 600;
      background: rgba(47, 127, 208, 0.15);
      padding: 0.1rem 0.3rem;
      border-radius: 6px;
    }

    /* 为什么选这门课 中引用语气 */
    .quote-note {
      font-style: italic;
      border-left: 3px solid #2f7fd0;
      padding-left: 1rem;
      margin-top: 0.8rem;
      color: #c2d9f0;
      font-size: 0.98rem;
    }

    /* 目标区块的特殊装饰 —— 半导体线条感 */
    .goal-glow {
      background: radial-gradient(circle at 0% 20%, rgba(0, 120, 255, 0.15), transparent 70%);
    }

    /* 脚注 / 装饰 */
    .footer-note {
      margin-top: 2.5rem;
      text-align: right;
      font-size: 0.85rem;
      color: #6585a8;
      border-top: 1px solid rgba(70, 150, 255, 0.2);
      padding-top: 1.2rem;
      letter-spacing: 0.5px;
    }

    /* 让名字和标签在移动端更友好 */
    @media (max-width: 700px) {
      body {
        padding: 1rem 0.8rem;
      }
      .card {
        padding: 1.8rem 1.5rem;
        border-radius: 1.8rem;
      }
      .name {
        font-size: 2.3rem;
      }
      .badge {
        font-size: 0.95rem;
        padding: 0.4rem 1rem;
      }
      .block {
        padding: 1.5rem 1.3rem;
      }
    }

    @media (max-width: 400px) {
      .name {
        font-size: 1.9rem;
      }
      .badge {
        font-size: 0.85rem;
      }
    }

    /* 自定义滚动条 (可选) */
    ::-webkit-scrollbar {
      width: 6px;
    }
    ::-webkit-scrollbar-track {
      background: #0d1a26;
    }
    ::-webkit-scrollbar-thumb {
      background: #2a5f8a;
      border-radius: 10px;
    }
  </style>
</head>
<body>

<div class="card">
  <!-- 我是谁：姓名 + 专业 -->
  <div class="identity">
    <div class="name">李舒钰</div>
    <div class="badge">⚡ 大功率半导体</div>
  </div>

  <!-- 三个核心模块：我是谁 / 为什么选课 / 本学期目标 -->
  <div class="grid">
    <!-- 我是谁 (专业及身份) -->
    <div class="block">
      <div class="block-title">
        <span>🧑‍🔬</span> 我是谁
      </div>
      <div class="block-content">
        <p><span class="highlight">李舒钰</span>，大功率半导体专业学生。</p>
        <p>我对半导体物理、功率器件以及电力电子有着深厚的兴趣。大功率半导体不仅是现代能源转换的核心，更是连接理论与产业的关键领域。作为一名工科生，我始终相信：<strong>芯片不只是设计出来的，更是动手做出来的。</strong></p>
        <p>在这个领域，每一微米的精度、每一瓦的功耗都至关重要——而我想成为那个能把想法变成实物的人。</p>
      </div>
    </div>

    <!-- 我为什么选这门课程 -->
    <div class="block">
      <div class="block-title">
        <span>🎯</span> 为什么选这门课
      </div>
      <div class="block-content">
        <p>作为一个半导体专业的学生，我认为<strong class="highlight">动手实践能力</strong>至关重要。这门专业需要我们掌握好将理论转化为实物的能力，而课程恰好提供了这样的平台。</p>
        <p>对我自己而言，我从小喜欢自己动手实践制造东西——从简单的电子小制作到复杂的电路模块。选择这门课程既是我自己的兴趣所在，也是一种新的突破：</p>
        <div class="quote-note">
          “去尝试更加复杂的东西，去不断挑战自我，掌握实用的开发技能，同时体会开发的乐趣。”
        </div>
      </div>
    </div>

    <!-- 这学期我想造出什么 -->
    <div class="block goal-glow">
      <div class="block-title">
        <span>⚙️</span> 本学期目标
      </div>
      <div class="block-content">
        <p>我希望可以<strong class="highlight">熟练掌握书中的技术线</strong>，从器件原理到驱动设计，从仿真到实测，一步步踏实走完。</p>
        <p>而后<strong>成功做出一个能顺利运行的实物</strong>，以此来检验我的学习成果。</p>
        <p>这个实物不仅是一个作品，更是我向自己证明“理论可以落地”的里程碑。我会享受调试的过程，珍惜每一次烧录和测量。</p>
        <p style="margin-top: 1rem; color: #aac9ff;">—— 从晶圆到系统，从理论到实物，挑战自我，乐在其中。</p>
      </div>
    </div>
  </div>

  <!-- 简洁脚注 (可选) -->
  <div class="footer-note">
    ⚡ 大功率半导体 · 李舒钰 · 实践出真知
  </div>
</div>

</body>
</html>