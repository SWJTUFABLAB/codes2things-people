# 第十一周 课程记录
## 上课内容
本周课程的主题是激光雕刻切割机的软件与设备基础实操。课上老师首先带领我们下载并安装 xTool Studio 软件，依次介绍软件的界面分区、基础功能与操作逻辑，包括文件导入、图形绘制、图片处理、参数设置、预览排版等基础操作。老师同时对激光切割设备进行了讲解，介绍设备的结构组成、安全规范、工作原理，着重强调了激光加工的安全注意事项：加工时不能开盖、加工区域不能放置易燃物品、加工完成后确认材料和机器冷却，避免起火风险。

老师说明本次练习任务：在 xTool Studio 的素材库中挑选一个自己喜欢的图案，下载素材，在软件内完成排版、尺寸调整、加工参数配置，最后使用激光切割机雕刻或者切割成型，体验激光加工的完整流程。老师还区分了切割和雕刻两种模式的区别：切割是把材料完全切断，雕刻是在材料表面留下深浅不一的纹路，二者对应的功率、速度参数不一样，需要根据自己选用的材料（木板、亚克力等）进行修改，参数不合适会出现切不透、烧焦发黑、图案模糊等问题。

## 过程
按照老师的要求，我们先在电脑上完成 xTool Studio 的安装，打开软件熟悉菜单栏、素材库、画布、预览窗口。进入素材库浏览各式各样的图案，挑选自己喜欢的样式，点击下载素材到本地工程。素材加载完成之后，先调整图案的大小，对齐画布，保证图案在机器的有效加工范围之内。

接着我们学习调整加工属性：选中图形，区分线条是切割轮廓还是雕刻填充。如果是外轮廓，设置为切割模式；图案内部填充纹样设置为雕刻模式。之后参考老师给出的参考参数，根据板材类型调整激光功率、运行速度。设置完成后，使用软件的预览功能，模拟加工路径，检查图案有没有错位、线条重复、超出加工画布的情况。

确认软件内排版和参数无误之后，我们把材料平整放到激光切割机的工作台，关好机盖，在软件里连接设备，再次预览加工路径，确认加工位置和图案位置匹配。全部检查完毕，启动机器开始加工。加工过程中我们在一旁观察机器运行状态，留意板材有没有异常冒烟。等待机器走完全部加工路径，加工结束，等板材稍微冷却之后，再打开机盖取出成品。拿到成品之后对比软件里的效果图，观察雕刻纹路、切割边缘的效果。

在操作过程里也遇到一些小问题，比如素材下载后尺寸过大，超出工作台范围；雕刻参数功率偏高，图案局部发黑；线条重复，机器重复走刀。我们回到软件里重新缩放尺寸、降低雕刻功率、清理多余线条，反复调整预览，直到效果符合预期。

## 结果
通过本节课的学习，我们掌握了 xTool Studio 的基础使用方法，了解了激光雕刻切割机的基本结构、安全规范以及切割、雕刻两种加工模式的区别。成功在素材库选取并下载喜欢的图案，在软件中完成尺寸调整、加工模式分配、参数设置与路径预览，最后使用激光设备完成加工，得到实物成品。

本次课程让我们熟悉了从数字图形到实物加工的流程，体会到数字制造的过程，也建立起激光加工的安全意识。软件工程文件、加工前后的成品照片整理保存，准备上传到 Git 仓库，作为学习记录留存。

![素材图片](https://raw.giteeusercontent.com/songtiantian1/my-project/raw/master/assets/%E5%B1%8F%E5%B9%95%E6%88%AA%E5%9B%BE%202026-12-09%20185826.png?signature=a4uoqzm7etCnPsBihZeXBQ85Df3m8A_RkZNmiBHv8-z9Pkc-H_9ECVn80pTodF36t9EyRtH-XEYiTsqya3_FxgV-2dR9c2rXqqq-_QEtHynTXiqNRz-FtMFZLL5SAPjabmi10dRhB8pAJ2-u90iPQy--nXLsyLUGtWCi8_dYE767DuBu_HxWV4K6MS2xB597PaUMG1OzgeZ-hbqk_C7RdroalFBv3UMV75xNH_xkugHhHwqVZN1ahBIHkJOQv7zD7vnJyw2AgRzg-4BCAH90TgrYYwli6cKM-fSqyZkbcAKj1RzQBHlxHV8i-3TpLa7hQFZ2esOub-o5r4ooHwypGThzhy7Uv5UQ)
![雕刻完成图片](https://raw.giteeusercontent.com/songtiantian1/my-project/raw/master/assets/%E5%BE%AE%E4%BF%A1%E5%9B%BE%E7%89%87_20261209185537_640_2.jpg?signature=gm0Pr2T1ztu8W-M6IbeNAjXUwT8bMp9aMEy-zbf0Uc8bY9kWB-DPfUUW-CBS7w1K9Q6IH7UZg4Lx499oRJSecBcsQfQo6FuffvcuFrVoGSzn6bCEH79a5kfzRRt3lNlnvWubznZpqY5VAbDIbJsy1vlTk7EyBOPb2fVqGQU_XndDXV8RTdZixEm5kZeLN5iIl6vP4s054NjnN5S28u3ovy2g7PPslyvM_bFGe0v1ugD-Pr4HC6iHxPb-Y4meoWVANHHMfxtWzIU5h8_ux7hME0LWeh3QciKulfP6AdvQyahL35v8NtP5jcVRQIbAo2lkViJAPshVKJ7FoiFQp7MU-xk4IE1WdEi7kTNJ)

## 踩坑记录
1. 下载的素材原始尺寸太大，超出机器工作台加工范围，需要重新缩放调整大小。
2. 雕刻参数功率设置过高，材料表面出现发黑烧焦的情况，下调功率、适当提高速度后改善。
3. 部分素材自带多余重叠线条，导致机器重复走刀，雕刻效果杂乱，需要删除冗余线条。
4. 放置板材时没有放平，加工出来的图案深浅不均匀，重新摆正板材再加工。
5. 没有区分切割和雕刻图层，把轮廓误设成雕刻，无法切断板材，修改图层加工模式后正常切割。
