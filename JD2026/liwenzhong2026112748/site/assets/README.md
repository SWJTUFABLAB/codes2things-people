# assets 素材目录

图片等素材统一放这里，命名用「章节号-序号」，扩展名小写：

    0-1.jpg    第 0 页（个人简介）第 1 张
    4-1.jpg    第 4 页（3D 打印）第 1 张
    8-2.mp4    第 8 页（电机项目）第 2 个演示视频

页面里这样引用：

    <figure>
      <img src="assets/4-1.jpg" alt="3D 打印成品">
      <figcaption>图 1 手机支架打印完成</figcaption>
    </figure>

视频（体积大，建议上传后在页面里给链接，别直接塞进仓库）：

    <p>演示视频：<a href="https://www.bilibili.com/video/xxx">B 站链接</a></p>

建议：单张图片压到 1600px 宽、300KB 以内，仓库不会变臃肿。
