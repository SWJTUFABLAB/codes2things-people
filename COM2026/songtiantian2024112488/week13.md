# 第十三周 课程记录
## 上课内容
本周继续推进中期项目——夜灯模型的迭代优化。上一轮打印出来的夜灯外壳实物装配测试时，发现数据线开孔存在问题，影响充电线接入。本节课的任务就是针对这个数据线孔进行调整，修改孔的尺寸、位置，优化结构，修改完成后导出文件，进行3D打印，验证新版夜灯外壳的实际使用效果。

## 过程
我打开夜灯三维模型，对照上一次打印好的外壳实物和充电模块、数据线插头进行排查。原来的数据线孔位置有点偏，插头放进去的时候会顶住外壳边缘；孔径偏小，数据线插头很难塞进去，强行插拔容易刮花外壳，也不方便充电。

根据数据线插头的实际外形尺寸，对数据线孔进行针对性调整：适当放大开孔尺寸，预留插头进出的余量，补偿打印收缩带来的公差；横向、纵向微调孔的位置，让开孔精准对准内部充电模块的接口；同时调整开孔周边的壁厚，避免孔离外壳边缘太近，提升外壳强度。调整完成后，多角度查看模型内部，确认数据线插入之后不会和灯板、电池发生干涉。

数据线孔修改完毕，整体预览夜灯外壳，确认没有破面、壁厚合理，导出新版STL文件。将文件导入切片软件，设置打印参数，重点预览数据线开孔位置，确认切片后孔洞没有断层、不会生成过多难清理的支撑。参数确认无误后，启动3D打印机打印夜灯外壳。

打印结束，取下夜灯外壳，剥离支撑、打磨开孔边缘毛刺。拿到实物之后立刻测试：把数据线插头从开孔位置插入，对接内部充电接口，测试插拔是否顺畅，对比上一版的使用感受，记录还可以继续优化的细节。

## 结果
本次完成中期项目夜灯外壳模型迭代优化，重点调整了数据线充电孔的尺寸与位置，解决了旧版数据线孔偏小、位置偏移，插头不好插入的问题，并且成功打印出新版夜灯外壳实物。实物测试显示，数据线可以顺畅插入，插头不会卡壳，能够正常对接内部充电模块，使用体验相比上一版改善很多。

这次迭代让我体会到，产品外壳上小小的接口孔也需要结合实物配件反复打磨，遵循“建模修改—打印验证—装配测试”的迭代流程。修改后的夜灯模型文件、切片文件、成品照片整理归档，上传至Git仓库保存。

![小夜灯底座打印图片](https://raw.giteeusercontent.com/songtiantian1/my-project/raw/master/assets/%E5%BE%AE%E4%BF%A1%E5%9B%BE%E7%89%87_20261209191922_641_2.jpg?signature=aZf1SdOVP1XZfpJbE1AJYHiazcDFLv4wBQWuHkDkYMStDGgIRTkAOkk7VX8rtQsQjCMfd6nfgN6Q8JubeHfcNp-0pGj0lTkG296wh4ykERev3I-S8b6Ez893copASwiaNpFmXtnYxAd4ZRXGW-D1lFqQesGXqRZeRlgRdwtzg67nkmakDYL8BImhe1vJwtx9AnsuB5H-bd9hof-qDUsklt5quh1OUEyPHrkPw4bpb0pJHnUYL7xA-affbgGcMKI6y_CYIRbTQ6rf7exKEZRLA_ueqHjd5n2dcp2ro-DtQkXenIH6waUMt6geWqKbxUOWNCOuh14plQFFNVZJrp1BwNzPcXhCwwzkdU0R)
![小夜灯顶盖打印图片](https://raw.giteeusercontent.com/songtiantian1/my-project/raw/master/assets/%E5%BE%AE%E4%BF%A1%E5%9B%BE%E7%89%87_20261209191923_642_2.jpg?signature=YUwIRBvgxr6bz1vzlY6GLtUPforXLyYkQB2ZjMuIY3ZRFOfClkzMkYHRDpRUMucErKVVWU256qI-J2HFAOV4vOhfHFZJ27Ay8nltksI5zTqDeFtS2O3SSfhk9aIOOQL3bwzmyaT_Tix1Yd44FhYUk2H_RKJxmiOJ76iU9X6BfT93DcEpFvxlm3oBmQsMeYl7WjJlpVqd8W_vCsw7570HXie0NOYpripQa8mioFoDMBd1wqX6O0ytbU7w4OsahRLzlAe0jQ_kSZon-GmclzxylARDD3JOIEgCcmRKhaOHm57mlUvzuqh7R17yqWG2jPmZBW0r_3YXgyIky9-EMKRM77eCYX_2hTjUS95f)

## 踩坑记录
1. 一开始孔径只放大一点点，插头依旧卡着不好进，放大后又太大，数据线容易晃动，反复调试到合适大小。
2. 调整数据线孔位置时，没有对照充电模块接口，改完之后孔和接口错位，重新对齐坐标。
3. 开孔靠近外壳薄壁，打印后边缘开裂，移动孔的位置，增加周边壁厚。
4. 修改模型后没有检查面片，导出STL存在破面，修复模型后才正常切片。
5. 数据线孔内部自动生成支撑，清理麻烦，旋转模型摆放角度，减少孔内支撑。
