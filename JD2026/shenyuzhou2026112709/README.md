# 从代码到实物 · 个人网页日志

沈裕洲（2026112709）· 西南交通大学 · 集成电路学院 · 从代码到实物：造你所想（COM）

在线访问：https://91nbhhh.github.io/shenyuzhou/

## 结构

| 文件 | 内容 |
|---|---|
| `html/0.html` | 个人简介 |
| `html/1.html` | 什么是创客 |
| `html/2.html` | Git 项目管理 |
| `html/3.html` | 3D 设计 |
| `html/4.html` | 3D 打印 |
| `html/5.html` | 电子焊接 |
| `html/6.html` | C 语言入门 |
| `html/7.html` | 嵌入式计算 |
| `html/8.html` | 电机项目 |
| `html/9.html` | 中期创客项目 |
| `html/10.html` | PCB 设计 |
| `html/11.html` | 讲座与企业参观 |
| `html/12.html` | 激光切割 |
| `html/13.html` | 期末黑客松项目 |
| `images/midterm-robot.jpg` | 中期项目成品图 |
| `images/wiring.svg` | 接线示意图 |

首页 `index.html` 是欢迎页 + `[项目档案]` 卡片墙；子页在 `html/` 下；旧的根目录链接（0–7.html）留了跳转桩。

## 怎么更新

1. 直接改 `html/<编号>.html`（或改 `gen_c2t_log.py` / `c2t_content.py` 后重新生成）
2. 图片压到 1280 px 宽、文件名用英文，放进 `images/`
3. 提交：

```bash
git add -A
git commit -m "week7: 补实物照片"
git push
```

GitHub Pages 一分钟内自动重新发布。
