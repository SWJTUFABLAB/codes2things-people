# 第十二周 课程记录
## 上课内容
本周课程主题为设计思维，任务要求使用 Rust 编程语言，为同学设计一款实用工具。老师在课上讲解了设计思维的基本思路：要先找准使用者的真实需求，站在使用者角度思考痛点，再确定工具功能，最后用代码实现。课程强调，工具不是越复杂越好，优先保证好用、贴合目标人群的日常使用场景。

本次任务面向同学群体，大学生日常开销零散，外卖、奶茶、文具、交通支出多，很容易不清楚钱花在了哪里，缺少简单方便的记账方式。因此我选择设计一款记账工具，帮助同学记录收支、查看预算、统计消费情况。老师同时提醒，做工具时要考虑数据保存、分类统计、界面简洁这些要点，保证同学可以轻松上手。

## 过程
确定需求之后，我先规划记账工具的核心功能：记录收入与支出、自定义消费分类、设置月度预算、查看当月财务概览、浏览账单明细、查看最近七日支出统计，并且数据保存在本地，不需要联网。工具名称定为小金库（PennyBook）。

技术上选用 Rust 进行开发，依托 Rust 安全稳定的特性处理数据读写，保证账单数据不会轻易丢失。在功能规划完成后，我搭建程序基础框架，定义账单数据结构，包含金额、收支类型、分类、时间、备注等字段。接着实现数据持久化功能，把每一笔账单保存到本地文件，程序打开时自动加载历史记录。

随后实现各个业务模块：新增一笔收支、按月份统计收入和支出、预算消耗进度计算、最近七天支出汇总。之后搭建界面，分区布局：侧边栏放置导航菜单，包含财务首页、记一笔、账单明细、预算与存钱、数据管理；主页面展示累计余额、当月收支、消费分类、预算进度、近七日支出。配色选用柔和的淡紫色，界面清爽，适合学生日常使用。

开发过程中我不断站在同学的角度测试：测试新增账单、修改预算、查看统计、数据导出导入等操作，调整交互逻辑。比如预算进度条要直观展示剩余额度，首页一眼就能看到余额，账单列表清晰展示时间和分类。遇到的问题包括日期解析出错、重复记账、统计计算偏差，我逐一调试代码逻辑，修正计算公式，完善异常判断。

## 结果
最终完成了面向同学的 Rust 记账工具「小金库 PennyBook」。工具支持离线本地记账，能够记录收支、自动汇总当月财务情况、展示预算使用进度、统计近七日支出，同时可以查看全部账单明细，管理预算和本地数据。界面简洁直观，操作门槛低，适合同学记录日常生活费。

本次任务将设计思维落实到了代码开发中，从发现同学记账的痛点，到需求分析、功能设计、Rust 代码实现、界面打磨，完成了从想法到可用工具的完整流程。源码、工程文件、程序截图全部整理保存，提交到 Git 仓库作为学习记录。

![记账工具图片1](https://raw.giteeusercontent.com/songtiantian1/my-project/raw/master/assets/%E5%B1%8F%E5%B9%95%E6%88%AA%E5%9B%BE%202026-12-09%20190958.png?signature=MoT9yJ3ZJWGifNOwJtGVdUeoqW03ylQqd64lR7E5QZ6Jz_GqE2W6Ukwdlnrbd6-qWiy3uemRzWa-Hmg5THelR7qEePMK55eV_qSXaRogFDdaa4lHPSmemlIfcGAuaXR8Pqz4yyPSJyxI3qEoH9eW0s7Ro0ofpH0llTKSEcYc-7xIJkFPrrKHgIRXoMX6b7rXF0xE0drs-4D2iTqdiBe21wJ4oZ2eL3sK91JyeVIDEIM3swftv4u3ZjpUH6X956h-yoqACqmtuq5tDAro0IPfwBD18wyNEVbBhwskp_IDa13QSXa8IOP8kUrDgU24SJ9nV1U_Q_N_hQZyy4bhA6T_zn21eqUD2IEj)
![记账工具图片2](https://raw.giteeusercontent.com/songtiantian1/my-project/raw/master/assets/%E5%B1%8F%E5%B9%95%E6%88%AA%E5%9B%BE%202026-12-09%20191328.png?signature=PCUHuKMNSiAPwQCbwzzr-kdcw9SXcWmVJXzSO_f9kZEJiXd7bDJ1c9MqT3Vp0qnHpFDPDFww7v5VLReN4jgdN7vfWINQquYwJR2ofZmc1qojFzhah2bfwhxTo2nM8hkUx5xhXGXFuc5qcHSlrAcMP64mgu-LWt2lzIuvNhg_ssoHnsB2mK3QxiXCS172bz5BFAjGvmwMs12n0BIquQ9NbxL9MtwrfmJpyxHHAJNrFBiTqo39GaHSNxLHBUcu5ziKDKIVL4of3_hR8BT5quLEy87vZNpTLGOUaOdJfdD2Xdf4gbr1XjVmZQxOIH1zOliKik-PEeO8NkF7Q1Jn3mli4DwAr0eENk0I)

## 踩坑记录
1. 本地文件读写时，没有做好异常捕获，文件损坏时程序直接崩溃，增加异常处理，保证程序可以正常启动。
2. 日期处理逻辑有漏洞，跨月统计时账单归类错误，修正日期筛选逻辑，按月份正确统计收支。
3. 预算计算逻辑一开始只统计支出，没有区分收入，调整公式，余额 = 累计收入 − 累计支出。
4. 界面布局在缩放时元素错位，调整布局方式，保证页面排版稳定。
5. 消费分类没有做校验，输入空分类时统计出现异常，增加输入校验，过滤无效内容。
