from PIL import Image,ImageFont,ImageDraw
from pathlib import Path
with Path(__file__).with_name('Glyphs.h').open('w') as out:
 for name,labels,w,h,size in [('state','待机 延时 加速 恒速 减速 完成 已停 断联 离线'.split(),38,18,16),('caption',['模拟','剩余','秒','RPM'],28,14,12),('digit','0123456789-',16,26,26)]:
  f=ImageFont.truetype('C:/Windows/Fonts/msyhbd.ttc',size)
  print('const uint8_t '+name+'Bits[]['+str((w*h+7)//8)+']={',file=out)
  for label in labels:
   im=Image.new('L',(w,h))
   d=ImageDraw.Draw(im);x,y,a,b=d.textbbox((0,0),label,font=f)
   d.text(((w-x-a)//2,(h-y-b)//2),label,font=f,fill=255)
   z=bytearray((w*h+7)//8)
   for i,v in enumerate(im.get_flattened_data()):
    if v>=95:z[i//8]|=1<<(i%8)
   print('{'+','.join(map(str,z))+'},',file=out)
  print('};',file=out)
