# Python 3, numpy, Pillow. Run at repo root with trace.exe and ffmpeg.
from PIL import Image,ImageDraw,ImageFilter,ImageFont
import os,subprocess,sys,wave,random,functools
import numpy as np
from math import sin,cos,pi
random.seed(23)
W,H=1920,1080
def clamp(t):return min(1,max(0,t))
def ease(t):return (1-cos(pi*clamp(t)))/2
def smooth(t):return 1-(1-clamp(t))**4
@functools.lru_cache(None)
def font(size,f):
 return ImageFont.truetype('C:/Windows/Fonts/'+f+'.ttf',size)
def txt(d,x,y,s,size,col='#f4f7ff',f='Deng',a='mm'):
 d.text((round(x),round(y)),s,font=font(size,f),fill=col,anchor=a)
def put(im,p,x,y):
 im.paste(p,(round(x-p.width*.5),round(y-p.height*.5)),p)
def rgb(a):return Image.fromarray(np.uint8(np.clip(a,0,255)))
def sky():
 y,x=np.mgrid[:H,:W].astype('f');x=(x-W/2)/W;y=(y-H/2)/H
 r=y-.28-1.32*x*x+.22*x
 light=np.exp(-((x-.12)/.35)**2)
 base=np.zeros((H,W,3),'f')+[3,5,13]
 for w,c in [(.29,[10,26,56]),(.081,[18,45,95]),(.018,[36,76,138]),(.003,[175,207,250])]:
  base+=np.exp(-abs(r[:,:,None])/w)*light[:,:,None]*c
 base+=np.exp(-((x+.41)**2+(y+.13)**2)[:,:,None]*9)*[24,14,54]
 base[r>0]*=np.exp(-r[r>0,None]*37)
 base+=np.random.default_rng(42).normal(0,.92,(H,W,1))
 im=rgb(base);d=ImageDraw.Draw(im)
 for i in range(2400):
  a=random.randrange(W);b=random.randrange(H)
  if r[b,a]<0:
   v=int(random.random()**5*170+32);d.point((a,b),(v,v,min(255,v+34)))
 for i in range(3):
  d.arc((-800,260+i*12,2750,1430+i*12),192,337,['#203556','#132646','#102039'][i],1)
 return im
bg=sky()
fade=Image.new('RGBA',(1920,1080),(2,5,13,0))
fade.putalpha(rgb(np.tile(np.interp(np.arange(1080),[0,80,150,850,951,1080],[205,134,0,0,225,230])[:,None],(1,1920))))
stars=[(random.randrange(W),random.randrange(790)) for i in range(85)]
palette=[[.36,.63,1],[.85,.94,1],[.47,.38,1],[.25,.87,.96],[.82,.57,1]]
# Rounded glass shell, with a moving strip-light reflection and recessed visor.
def face(n,hue=0,yaw=0,blink=1):
 y,x=np.mgrid[:n,:n].astype('f')/(n-1)*2.48-1.24
 x=x/(1-.09*abs(yaw));x+=.045*yaw
 def box(x,y,a,b,r):
  u=abs(x)-a+r;v=abs(y)-b+r
  return np.hypot(u.clip(0),v.clip(0))+np.minimum(np.maximum(u,v),0)-r
 dist=box(x,y,1,1,.48)
 dy,dx=np.gradient(dist);a=np.arctan2(dy,dx)
 shade=np.clip(1+dist/.29,0,1)**2
 nx=np.cos(a)*shade+.11*x;ny=np.sin(a)*shade+.11*y
 nz=np.sqrt((1-nx**2-ny**2).clip(0,1))
 c=np.array(palette[hue],'f');t=nx*.62+ny*.77
 glow=np.exp(-abs(dist+.065)*32)
 strip=np.exp(-((t+.58-.45*yaw)*10)**2)
 shell=(.16+.42*(1-y)/2+.24*nx-.23*ny+.09*np.cos(7*t)+.18*glow)[:,:,None]*c
 shell+=(strip*.58+np.exp(-((t-.72)*19)**2)*.44+(.75*(1-nz)**2)+.55*glow)[:,:,None]
 shell+=np.exp(-((x+y*.52+.52-yaw)*5)**2)[:,:,None]*[.28,.32,.38]
 u=x-.21*yaw;v=y+.05
 glass=box(u,v,.827,.633,.407)
 visor=(.025+.09*(1-v)+.23*np.exp(-abs(glass)*18))[:,:,None]*[.29,.49,.93]
 visor+=np.exp(-((u+.58*v+.79-yaw)*4)**2)[:,:,None]*[.12,.15,.19]
 visor+=np.exp(-abs(glass+.016)*115)[:,:,None]*[.35,.49,.63]
 shell*=1-.8*np.exp(-abs(glass-.017)*58)[:,:,None]
 shell=np.where((glass<0)[:,:,None],visor,shell)
 eyes=box(abs(u-.07*yaw)-.308,v,.087,.225*blink+.018,min(.084,.19*blink+.01))
 shell+=np.exp(-np.maximum(0,eyes*13))[:,:,None]*[.19,.42,.65]
 shell[eyes<0]=[.86,1,1]
 pic=rgb(shell*255);pic.putalpha(rgb((.5-dist*n/2.48)*255))
 return pic
small=[face(160,h).resize((96,96),Image.Resampling.LANCZOS) for h in range(5)]
@functools.lru_cache(1024)
def sprite(i,angle):
 return small[i].rotate(angle,Image.Resampling.BICUBIC,expand=True)
def halo(w,h,c):
 y,x=np.mgrid[:h,:w].astype('f')
 a=np.exp(-(((x/w-.5)*4.6)**2+((y/h-.5)*4.6)**2))
 im=Image.new('RGBA',(w,h),c);im.putalpha(rgb(a*c[3]));return im
blue=halo(800,760,(61,128,255,140));shadow=halo(134,94,(0,0,8,198))
cursor=Image.new('RGBA',(180,220));dc=ImageDraw.Draw(cursor)
pts=[(10+4*i,10+4*j) for i,j in [(0,0),(4,42),(14,32),(22,49),(30,45),(22,28),(37,27)]]
dc.polygon(pts,'white');dc.line(pts+[pts[0]],'#0b1021',9,joint='curve')
pointer=cursor.resize((63,77),Image.Resampling.LANCZOS)
def path(t):
 if t<5 or t>=19:return -900,-900,-1
 if t<11:return 80+1070*ease((t-5)/2.6)-1060*ease((t-7.8)/2.8),315+118*sin(3*(t-2)),1
 if t<16:
  u=t-11
  return 60+580*ease(u/.85)+355*sin(2.4*u)*ease(u/1.1),310+165*sin(3*u),2
 return 100+590*ease((t-16)/1.4),325+53*ease((t-16)/1.4),-1 if t>=16.73 else 1
paths=[path(k/60) for k in range(1440)]
trace=subprocess.check_output(['./trace.exe'],input=''.join('%d %d %d\n'%v for v in paths).encode())
data=np.fromstring(trace.decode(),sep=' ').reshape(1440,32,3)
names='听歌 剪辑 云盘 天气 日历 浏览器 闹钟 邮箱 笔记 游戏 画板 时钟 商店 代码 终端 词典 计算器 音乐 工具 聊天 摸鱼 直播 相册 桌宠 录屏 播放器 书架 会议 翻译 文档 便签 下载'.split()
labels=[]
for name in names:
 label=Image.new('RGBA',(136,38));dl=ImageDraw.Draw(label)
 dl.text((68,17),name,font=font(21,'Deng'),fill='white',anchor='mm',stroke_width=2,stroke_fill='#0a1229')
 labels.append(label)
def render(k):
 t=k/60;im=bg.copy();d=ImageDraw.Draw(im)
 for a,b in stars:
  u=(a-6*t)%1920;r=.7+.65*sin(3*t+a)
  d.ellipse((u-r,b-r,u+r,b+r),'#cbdcff')
 if t<5 or t>=19:
  intro=t<5;u=t if intro else t-19
  yaw=.63*sin(u*1.6-.6)
  x=1370+54*sin(u*1.6)+147*ease((u-3.52)/.36) if intro else 1390+24*sin(u*1.6)
  y=480+18*sin(u*3.1)-120*sin(pi*clamp((u-3.52)/.53))
  size=int(650+1170*(1-ease(u/2.1))) if intro else int(655+38*smooth(u))
  put(im,blue,x,y)
  blink=1-.94*max(0,1-abs(u-2.55)*9)
  hero=face(344,0,yaw,blink).resize((size,size),Image.Resampling.BICUBIC)
  put(im,hero.rotate(-7*sin(1.6*u)-14*sin(pi*clamp((u-3.52)/.53)),Image.Resampling.BICUBIC,expand=True),x,y)
  if intro:
   if t>.5:
    a=smooth((u-.5)/1.0);xx=155-55*(1-a)
    txt(d,xx,367,'S H Y I C O N S    /    0 1',24,'#8dc6ff','segoeui','lm')
    txt(d,xx,484,'我们赋予了快捷方式',76,'#eef5ff','Dengl','lm')
    if t>2.43:txt(d,xx,615,'求生本能。',98,'#a0d4ff','Dengb','lm')
   if t>2.78:put(im,cursor,875+441*ease((t-2.78)/1.15),1260-624*ease((t-2.78)/1.15))
  else:
   xx=136+34*smooth(u)
   txt(d,xx,313,'胆 小 图 标     /     W I N D O W S',31,'#a7d6ff','Deng','lm')
   txt(d,xx,466,'ShyIcons',166,'#f1f8ff','segoeuisl','lm')
   if u>.61:txt(d,xx,660,'让打开软件，变得更难。',60,'#f2f6ff','Deng','lm')
   if u>1.3:txt(d,xx,785,'github.com/newbeefsama/ShyIcons',35,'#9ccfff','segoeui','lm')
 else:
  x,y,mode=paths[k]
  zoom=1+.34*(1-ease((t-5)/1.65))+.21*sin(pi*clamp((t-7.9)/2.8))+.21*ease((t-16)/2.0)
  ox=(1-zoom)*max(465,min(815,x))*1.5;oy=(1-zoom)*465
  for i,(u,v,ang) in enumerate(data[k]):
   a=u*1.5;b=v*1.5
   put(im,shadow,a,b+31)
   put(im,sprite((i*3+i//8)%5,round(-ang)),a,b)
   put(im,labels[i],a,b+56)
  if zoom>1.001:
   im=im.transform((W,H),Image.Transform.AFFINE,(1/zoom,0,-ox/zoom,0,1/zoom,-oy/zoom),Image.Resampling.BILINEAR);d=ImageDraw.Draw(im)
  a=x*1.5*zoom+ox;b=y*1.5*zoom+oy
  im.paste(pointer,(round(a-4),round(b-4)),pointer)
  if t>=16.73:
   d.rounded_rectangle((a+56,b+65,a+225,b+129),16,'#e1f4ff')
   txt(d,a+141,b+97,'⇧  Shift',32,'#07162d','segoeui')
  im.paste(fade,(0,0),fade)
  phrase='靠近，便会让路。' if t<11 else '再靠近，全员出逃。' if t<16 else '按住 Shift，恢复劳动关系。'
  txt(d,960,971,phrase,45,'#f3f7ff','Deng')
  txt(d,960,60,['0 1     /     R I P P L E','0 2     /     S T A M P E D E','0 3     /     S H I F T'][int(t>=11)+int(t>=16)],24,'#aacffa','segoeui')
 if t<.42 or t>23.65:im=Image.blend(Image.new('RGB',im.size),im,min(ease(t/.42),ease((24-t)/.35)))
 return im
if 'proof' in sys.argv:
 sheet=Image.new('RGB',(960,810))
 for j,k in enumerate([99,236,415,745,1061,1320]):
  sheet.paste(render(k).resize((480,270)),(j%2*480,j//2*270))
 sheet.save('proof.jpg',quality=94);sys.exit()
sr=48000
song=np.zeros((sr*24,2))
rng=np.random.default_rng(2026)
def tone(at,f,dur,vol,bend=0,pan=0,attack=.008,air=False):
 i=int(at*sr);z=np.arange(min(int(dur*sr),len(song)-i))/sr
 env=np.minimum(1,z/attack)*np.exp(-3.9*z/dur)*np.minimum(1,(dur-z)/.055)
 phase=2*pi*(f*z+bend*z*z/2)
 sig=np.sin(phase)+.16*np.sin(phase*2.002)+.085*np.sin(phase*3)
 if air:sig=np.convolve(rng.normal(size=len(z)),np.ones(27)/12,'same')
 song[i:i+len(z)]+=(sig*env*vol)[:,None]*np.sqrt([1-pan,1+pan])
for i,root in enumerate([73.416,55,61.735,49,73.416,55,61.735,49,73.416,55,73.416,73.416]):
 for j,r in enumerate([1,2,3,4,6,9]):
  tone(2*i+.018*j,root*r,4,.119/(1+j*.29),.25,(-1)**j*.47,.45)
for i in range(46):
 t=5+i*.25
 tone(t,[293.66,440,587.33,659.26,739.99,880,659.26,440][i%8],.44,.069,0,sin(i)*.67)
 if i%2==0:
  tone(t,98,.24,.24,-325)
  tone(t+.004,48,.43,.15)
 if t>=11:
  tone(t+.125,[1174.66,880,1318.51][i%3],.16,.045,0,sin(i*1.6)*.8)
  tone(t+.125,0,.085,.064,air=True)
for t in [2.43,5,11,16.73,19,19.61]:
 tone(t,67,.94,.24,-35);tone(t,146.83,1.3,.14)
 tone(t-.33,0,.84,.105,attack=.34,air=True)
for t in [3.52,6.32,8.85,11.45,12.67,14.23,15.54]:
 tone(t,540,.28,.085,1590,-.6)
 tone(t+.07,850,.23,.074,-1900,.6)
for t in [16.73,16.79]:
 tone(t,0,.072,.29,air=True);tone(t,320,.078,.115,-1300)
for i,f in enumerate([587.33,880,1174.66]):
 tone(20.3+i*.18,f,2.1,.12,0,i*.45-.45)
for n in (7400,13600,21300):song[n:]+=.13*song[:-n,::-1]
song[-24000:]*=np.linspace(1,0,24000)[:,None]
with wave.open('score.wav','wb') as out:
 out.setparams((2,2,sr,0,'NONE',''));out.writeframes((np.tanh(song*1.88)*30000).astype('<i2').tobytes())
ff=os.environ.get('FFMPEG','ffmpeg')
proc=subprocess.Popen([ff,'-v','error','-y','-f','rawvideo','-pix_fmt','rgb24','-s','1920x1080','-r','60','-i','-','-i','score.wav','-c:v','libx264','-preset','veryfast','-crf','16','-pix_fmt','yuv420p','-movflags','+faststart','-c:a','aac','-b:a','192k','media/ShyIcons.mp4'],stdin=subprocess.PIPE)
for k in range(1440):
 frame=render(k)
 if k==1320:frame.save('media/cover.jpg',quality=95)
 proc.stdin.write(frame.tobytes())
proc.stdin.close()
if proc.wait():raise RuntimeError('ffmpeg')
