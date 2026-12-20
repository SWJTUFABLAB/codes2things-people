# HTML Log · 课程个人日志站点

> **线上地址：<https://cosmic-tartufo-43cf9b.netlify.app>**
> 仓库：<https://gitee.com/uwwl/gitee/tree/html-log>

按课程 **COM2026（从代码到实物：造你所想）** 的模板结构：**12 个编号页面，0–11**。
纯静态 HTML，无框架、无构建、无依赖。

## 页面结构

| 文件 | 内容 | 备注 |
|---|---|---|
| `index.html` | 首页 · 12 项目录 | |
| `0.html` | 个人简介 | |
| `1.html` | 什么是创客 | |
| `2.html` | Git项目管理 | |
| `3.html` | 3D设计 | 折叠阅读架 |
| `4.html` | 3D打印 | 同上，70% 缩放 |
| `5.html` | 电子焊接 | LED 星形阵列练习板 |
| `6.html` | **嵌入式计算** | ESP32 入门 + **附一：C 语言工作坊** + **附二：电机项目（DRV8825）** |
| `7.html` | 中期创客项目 | 琛光 E1 MINI 四轴无人机（8 张实拍图） |
| `8.html` | PCB设计 | 45 × 45 头像徽章作业 |
| `9.html` | 激光切割 | 90 × 60 安装板，DXF 已解析 |
| `10.html` | **设计思维** | 共情 / 定义 / 构思 / 原型 / 测试，用匀膜台走一遍 |
| `11.html` | 期末创新项目 | 匀膜台 SpinCoat Mini + **附：半导体制造工艺讲座与企业参观** |
| `style.css` | 全站样式 | 响应式、图集、表格、代码块 |
| `assets/` | 图片 | 无人机 8 张、PCB 3 张、焊接 3 张、3D 打印 2 张、DXF 预览等 |
| `doc/` | 附件 | 琛光 E1 Mini 复刻总结报告（docx） |
| `期末项目/` | **期末项目资料全集** | 终版报告、最终接线方案、6 套程序、今日总结、烧录脚本 |

### 结构说明（从 JD 14 页改成 COM 12 页时做的合并）

- 原「6 C语言入门」+「7 嵌入式计算」+「8 电机项目」→ 合并为现在的 `6.html`
- 原「9 中期创客项目」→ 现在的 `7.html`
- 原「10 PCB设计」→ 现在的 `8.html`
- 原「12 激光切割」→ 现在的 `9.html`
- **新增**「10 设计思维」（COM 模板有、JD 模板没有的页面）
- 原「11 讲座参观」→ 并入现在的 `11.html`（期末创新项目末尾）
- 原「13 期末创新项目」→ 现在的 `11.html`

旧版（JD 14 页）备份在 `../site_jd_backup/`，需要回退时可以用。

## 上线三步

```bash
cd site
git init
git add .
git commit -m "init: html log"
git branch -M main
git remote add origin https://github.com/<用户名>/<仓库名>.git
git push -u origin main
```

仓库 → `Settings` → `Pages` → Source 选 `Deploy from a branch` →
`main` / `/ (root)` → Save → 等 1–2 分钟 → 访问 `https://<用户名>.github.io/<仓库名>/`。

不想用 GitHub：把整个 `site` 文件夹拖到 <https://app.netlify.com/drop>，30 秒出链接。

> Gitee Pages 已于 2024 年下线，不要指望它。用 Netlify 做在线预览。

## 要填的地方（全局搜索）

| 标记 | 含义 |
|---|---|
| `（填写）` | 字段未写 |
| `（姓名）` | 团队成员 |
| `<div class="ph">…</div>` | 照片占位 |
| `（填写仓库链接）` | 仓库地址 |

## 写日志的三条原则

1. **写失败**：被否掉的方案、装反的桨、打歪的件，比成功更有信息量
2. **写时间**：填真实日期，评委据此判断过程是否连续
3. **写自己**：个人页面的贡献描述必须能区分「我」和「我们」
