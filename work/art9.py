from PIL import Image,ImageDraw,ImageFont
from math import *
from pathlib import Path
import re,random,json,base64,io
runs=re.findall(r'\{(\d+),(\d+),(\d+)\}',Path('studio8_oled/pig.h').read_text().split('};')[0])
def font(n,name='msyhbd.ttc'):return ImageFont.truetype('C:/Windows/Fonts/'+name,n)
def line(p,c=1,w=1):d.line(p,c,w)
def rect(x,y,a,b,c=1,r=0,f=True):d.rounded_rectangle((x,y,a,b),r,fill=c if f else None,outline=c)
def cir(x,y,r,c=1,f=False):d.ellipse((x-r,y-r,x+r,y+r),fill=c if f else None,outline=c)
def text(x,y,s,n=12,c=1,anchor='m',face='simsun.ttc'):
 f=font(n,face)
 b=f.getbbox(s);w=b[2]-b[0];h=b[3]-b[1]
 tile=Image.new('1',(w+4,h+4));ImageDraw.Draw(tile).text((2-b[0],2-b[1]),s,1,font=f)
 pos=(x-{'m':w//2,'r':w,'l':0}[anchor]-2,y-h//2-2)
 im.paste(c,pos+(pos[0]+w+4,pos[1]+h+4),tile)
def en(x,y,s,n=11,c=1,a='m'):text(x,y,s,n,c,a,'consola.ttf' if n<14 else 'consolab.ttf')
def star(x,y,r=2,c=1):
 line([x-r,y,x+r,y],c);line([x,y-r,x,y+r],c)
 if r>=3:rect(x-1,y-1,x+1,y+1,c)
def heart(x,y,c=1):
 for j,k in enumerate([54,127,127,127,62,28,8]):
  for i in range(7):
   if k>>i&1:d.point((x+i-3,y+j-3),c)
def pig(x,y,k=0):
 for a,b,j in runs:line([x+int(a),y+int(j),x+int(b),y+int(j)])
 for i in (13,27):
  if k in (6,7):line([x+i-2,y+24,x+i,y+22,x+i+2,y+24])
  else:rect(x+i,y+23,x+i+1,y+25)
 line([x+29,y+30,x+31,y+30])
 ty=y+38+k%2
 line([x+46,ty,x+49,ty,x+49,ty-3,x+52,ty-3,x+52,ty+2,x+49,ty+2,x+48,ty+1])
def head(s,b):
 text(1,6,s,12,1,'l');en(127,6,b,11,1,'r')
def planet(x,y,r,c):
 cir(x,y,r,c)
 line([x-r-3,y+3,x-r-5,y+6,x-r-1,y+6,x+r+3,y-3,x+r+5,y-6,x+r+2,y-6],c)
 line([x-r+3,y-2,x-3,y-r+3,x-1,y-r+3],c)
def icon(i,x,y,c=1):
 if i==0:planet(x,y,9,c);star(x+11,y-9,1,c)
 if i==1:
  cir(x,y,10,c);line([x,y-6,x,y,x+5,y+3],c,2)
  for j in range(4):d.point((x+round(8*cos(j*pi/2)),y+round(8*sin(j*pi/2))),c)
 if i==2:
  rect(x-10,y-7,x+10,y+9,c,7,False)
  line([x-9,y-4,x-11,y-10,x-4,y-7],c);line([x+9,y-4,x+11,y-10,x+4,y-7],c)
  rect(x-5,y+1,x+5,y+6,c,2,False)
  for a in [-1,1]:line([x+a*5,y-3,x+a*5,y-2],c);line([x+a*2,y+3,x+a*2,y+4],c)
 if i==3:
  for j,t in enumerate([-5,5,0]):
   u=y-7+j*7;line([x-10,u,x+10,u],c);cir(x+t,u,3,1-c,True);cir(x+t,u,3,c)
 if i==4:
  line([x-5,y-10,x+5,y-10],c,2);line([x-3,y-9,x-3,y-3,x-10,y+8,x-9,y+10,x+9,y+10,x+10,y+8,x+3,y-3,x+3,y-9],c)
  line([x-6,y+2,x+6,y+2],c);cir(x,y+6,1,c);star(x+9,y-7,2,c)
 if i==5:
  for j in range(8):
   t=j*pi/4;line([x+round(7*cos(t)),y+round(7*sin(t)),x+round(11*cos(t)),y+round(11*sin(t))],c,3)
  cir(x,y,8,c);cir(x,y,4,c)
apps=['星光画廊','随身工具','草帽小猪','控件工坊','系统实验','桌面设置']
def desk(i):
 star(4,4,3);en(12,5,'LittlePie',12,1,'l');en(126,5,'0%d / 06'%(i+1),10,1,'r')
 icon((i-1)%6,16,31);icon((i+1)%6,111,31)
 rect(44,13,83,47,1,8);icon(i,64,30,0)
 for x,m in [(36,-1),(91,1)]:line([x,27,x+m*3,30,x,33])
 text(64,56,apps[i],12)
 for j in range(3):
  line([3+10*j,56,8+10*j,56]);line([99+10*j,56,104+10*j,56])
def sky(k=0):
 for x,y,r in [(5,16,1),(12,6,0),(22,12,2),(48,3,1),(58,16,0),(80,6,0),(118,21,2),(98,14,0),(74,20,1),(5,32,0),(36,5,0),(120,5,0)]:star(x,y,r)
 cir(106,10,6,1,True);cir(109,8,5,0,True)
 for x,y in [(0,51),(11,54),(114,53),(123,49)]:
  for j in range(3):d.polygon([(x,y-18+j*5),(x-3-j,y-11+j*5),(x+3+j,y-11+j*5)],fill=1)
  line([x,y,x,y+4])
 line([0,54,11,56,23,59,43,60,73,60,108,57,127,52])
def app(j,k):
 global im,d
 im=Image.new('1',(128,64));d=ImageDraw.Draw(im);t=k*pi/6
 if j==0:
  sky();en(63,31,'LittlePie',19);rect(30,47,97,51,1,2,False);line([32,49,32+int(63*(k+1)/12),49])
 elif 1<=j<=6:desk(j-1)
 elif j==7:
  head('星光画廊','0%d / 04'%(k+1))
  for i in range(4):
   x=16+i*32
   if i==k:rect(1+32*i,17,30+32*i,46,1,6)
   c=int(i!=k)
   if i==0:line([x-9,27,x,22,x+9,27,x+9,37,x,42,x-9,37,x-9,27,x,32,x+9,27],c);line([x,32,x,42],c)
   if i==1:star(x,31,5,c);star(x+8,23,2,c);star(x-8,39,1,c)
   if i==2:
    for a in range(6):cir(x+round(5*cos(a*pi/3)),31+round(5*sin(a*pi/3)),5,c)
   if i==3:
    for z in range(3):line([(u,round(27+5*z+3*sin((u-x)/4))) for u in range(x-11,x+12)],c)
  text(64,56,['旋转立方体','星际穿梭','几何花','日落波浪'][k])
 elif j==8:
  en(1,5,'3D',11,1,'l');en(127,58,'01/04',10,1,'r')
  for x,y in [(18,20),(107,15),(27,49),(94,42)]:star(x,y,2)
  pts=[]
  for i in range(8):
   a,b,z=[15 if i&(1<<u) else -15 for u in range(3)];u=t+.45
   x,z=a*cos(u)-z*sin(u),a*sin(u)+z*cos(u);y=b*.866-z*.5
   pts.append((round(64+x),round(32+y)))
  for i,p in enumerate(pts):
   for m in (1,2,4):
    if i&m:line([p,pts[i^m]])
   cir(*p,1,1,True)
 elif j==9:
  rng=random.Random(44)
  for i in range(88):
   a=rng.random()*2*pi;r=6+((rng.random()+k/12)%1)**2*73
   def at(r):return round(64+cos(a)*r),round(32+.7*sin(a)*r)
   line([at(r),at(r+r*r/270)])
  planet(64,32,10,1)
 elif j==10:
  for h in range(10):
   u=h*pi/5+t/10
   line([(round(64+29*cos(a)*cos(u)-8*sin(a)*sin(u)),round(32+29*cos(a)*sin(u)+8*sin(a)*cos(u))) for a in [v*pi/90 for v in range(181)]])
  for x in [14,114]:star(x,31,3);star(x+6,22,1)
 elif j==11:
  cir(64,24,13,1,True)
  for y in range(23,38,3):line([50,y,78,y],0)
  for i in range(5):line([(x,round(36+i*6+4*sin(x*.086+t+i*.6)+2*sin(x*.17+t))) for x in range(128)])
  for x,y in [(13,9),(31,18),(111,14),(88,7),(9,24)]:star(x,y,1+x%2)
  for x,y in [(37,8),(44,13),(96,20)]:line([x-3,y,x,y+2,x+3,y])
 elif j==12:
  head('随身工具','0%d / 03'%(k+1))
  for i,s in enumerate(['时钟','秒表','计算器']):
   x=21+43*i
   if i==k:rect(43*i+4,16,43*i+38,46,1,6,False)
   if not i:icon(1,x,31,1)
   if i==1:cir(x,33,9);line([x-3,20,x+3,20],1,2);line([x,21,x,24]);line([x,33,x+4,29])
   if i==2:
    rect(x-8,20,x+8,42,1,2,False);rect(x-5,23,x+5,27)
    for a in range(3):
     for b in range(2):rect(x-6+a*5,30+b*5,x-4+a*5,32+b*5)
   text(x,56,s)
 elif j==13:
  cir(30,31,28);cir(30,31,2,1,True)
  def clock(a,r):return (30+round(r*sin(a)),31-round(r*cos(a)))
  for i in range(12):line([clock(i*pi/6,21 if i%3==0 else 23),clock(i*pi/6,25)])
  for a,r,w in [(-.98,14,2),(.84,20,2),((35+k)*pi/30,22,1)]:line([(30,31),clock(a,r)],1,w)
  en(94,15,'MON  12/28',11);en(94,34,'10:08',21);line([70,47,118,47]);en(94,56,'AM   :%02d'%(35+k))
 elif j==14:
  head('秒表','RUN');en(64,30,'02:36.%02d'%(k*8),24)
  rect(3,49,59,63,1,4);text(31,56,'计次',12,0);rect(68,49,124,63,1,4,False);text(96,56,'暂停')
 elif j==15:
  en(3,8,'36 x 7',12,1,'l');en(125,8,'252',18,1,'r');line([2,18,125,18])
  for i,s in enumerate('789/<C456x.-123+0='):
   x=11+i%6*21;y=27+i//6*14
   if False:rect(x-9,y-6,x+9,y+6,1,3)
   en(x,y,s,13,1)
 elif j==16:
  sky();rect(26,1,96,56,0);pig(40,4-round(3*sin(t)),k)
  heart(30,24-round(4*sin(t)));heart(101,28)
  line([23,48,23,44,25,43,27,44,30,43,32,44,32,48,30,51,25,51,23,48]);line([27,43,28,40,31,40])
 elif j==17:
  head('控件工坊','DEMO')
  text(1,26,'开关',12,1,'l');rect(91,19,125,33,1,7);cir(117,26,5,0,True)
  text(1,46,'滑杆',12,1,'l');en(125,45,'65%',13,1,'r')
  rect(2,56,125,60,1,2,False);rect(3,57,81,59);cir(81,58,5,1,True);cir(81,58,2,0,True)
 elif j==18:
  head('系统实验','0%d / 06'%(k+1))
  for i,s in enumerate([['刷新对比','任务轨迹','队列压测'],['内存仪表','原版实验','自动验收']][k//3]):
   y=23+i*16
   if i==k%3:rect(0,y-7,127,y+7,1,3)
   en(11,y,'0'+str(i+1+k//3*3),11,int(i!=k%3));text(27,y,s,12,int(i!=k%3),'l');line([118,y-3,121,y,118,y+3],int(i!=k%3))
 elif j==19:
  head('内存仪表','LVGL')
  for i in range(37):
   a=pi*(1+i/36)
   line([(39+round(r*cos(a)),54+round(r*sin(a))) for r in (26 if i<16 else 32,35)])
  line([39,54,33,32],1,2);cir(39,54,3,1,True)
  en(104,35,'42%',22);en(104,54,'12 KiB',12)
 elif j==20:
  head('刷新对比','ms / FRAME')
  for i,(s,w,v) in enumerate([('全屏',55,'30.60'),('单段',9,'4.83'),('自动',5,'2.22')]):
   y=23+i*16;text(0,y,s,12,1,'l');rect(30,y-3,30+w,y+3,1,1);en(126,y,v,11,1,'r')
 elif j==21:
  head('任务轨迹','7.5 SEC')
  for i,s in enumerate(['GUI','F2','F1']):
   y=23+i*16;en(0,y,s,11,1,'l')
   line([26,y+4,126,y+4])
   for a in range(25):
    if ((a+k)*13%19)<[14,3,8][i]:rect(27+4*a,y-4,28+4*a,y+3)
 elif j==22:
  head('队列压测','AUTO')
  for i in range(8):rect(2+i*16,20,13+i*16,36,1,2,i<5)
  text(2,52,'接收',12,1,'l');en(32,52,'263/s',11,1,'l');text(73,52,'失败',12,1,'l');en(124,52,'0%',12,1,'r')
 elif j==23:
  head('桌面设置','0%d / 03'%(k+1))
  for i,(s,v) in enumerate([('对比度','75%'),('动效','ON'),('返回桌面','<')]):
   y=23+16*i
   if i==k:rect(0,y-7,127,y+7,1,3)
   text(5,y,s,12,int(i!=k),'l');en(122,y,v,12,int(i!=k),'r')
 return im
# Flash-resident 1-bit backgrounds. Clear all mock values before export.
art=[]
def add(j,k=0):
 f=app(j,k)
 if j==0:rect(32,49,95,49,0)
 if j==13:rect(61,0,127,63,0);cir(30,31,21,0,True);en(93,9,'TIME',11)
 if j==14:rect(0,0,127,63,0);head('秒表','');en(15,54,'LAP',11)
 if j==15:rect(0,0,127,17,0)
 if j==17:rect(80,14,127,63,0);rect(0,53,127,63,0)
 if j==19:rect(0,14,127,63,0);en(119,56,'B',11)
 if j==20:rect(26,14,127,63,0)
 if j==21:rect(22,14,127,63,0)
 if j==22:rect(0,14,127,63,0);rect(80,0,127,14,0);en(105,55,'ms',11)
 if j==23:
  for i in range(2):rect(80,17+i*16,126,29+i*16,int(i==k))
 art.append(f)
for j in range(7):add(j)
for k in range(4):add(7,k)
for j in range(8,12):
 for k in range(12):add(j,k)
for k in range(3):add(12,k)
for j in [13,14,15,17]:add(j)
for k in range(6):add(18,k)
for j in [19,20,21,22]:add(j)
for k in range(3):add(23,k)
im=Image.new('1',(128,64));d=ImageDraw.Draw(im);sky();rect(24,0,99,56,0);art.append(im)
assert len(art)==80
# Small fixed-width readouts
def array(f):
 data=f.tobytes()
 return '{'+',\n'.join(','.join(map(str,data[i:i+32])) for i in range(0,len(data),32))+'}'
out='static const unsigned char scenes[][1024]={\n'+',\n'.join(map(array,art))+'};\n'
out+='static const unsigned char digits[][12]={\n'
for c in "0123456789.:+-x/=CE%<> ":
 im=Image.new('1',(8,12));d=ImageDraw.Draw(im);en(4,9 if c=="." else 6,c,12)
 out+=array(im)+',\n'
Path('studio8_oled/scenes.h').write_bytes((out+'};\n').encode())
