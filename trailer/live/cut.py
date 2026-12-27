"""Editorial cut. The desktop frames come exclusively from the live Win32 recording."""
from PIL import Image,ImageDraw,ImageFont,ImageFilter
import math,sys,subprocess as sp, functools, os
import numpy as np
from pathlib import Path
ff=sys.argv[1]
W,H=1920,1080
fps=60
paper='#f2f0e9'; black='#17191c'; red='#da3227'; ash='#827f79'
def ease(x):
    x=min(1.,max(0.,x))
    return x*x*(3-2*x)
def lerp(a,b,f):return a+(b-a)*f
@functools.lru_cache(maxsize=256)
def font(n,k):
    return ImageFont.truetype('C:/Windows/Fonts/'+{'R':'msyh.ttc','B':'msyhbd.ttc','L':'msyhl.ttc','E':'bahnschrift.ttf','M':'consolab.ttf','S':'simsun.ttc','A':'arialbd.ttf'}[k],n)
def text(d,xy,string,n,ink=black,k='B',a='lm',**kw):
    d.text(tuple(map(round,xy)),string,font=font(n,k),fill=ink,anchor=a,**kw)
def sign(d,x,y,unit,ink):
    # A pointer cut in two. The two halves are trying to get away.
    def p(path):d.polygon([(round(x+u*unit),round(y+v*unit)) for u,v in path],fill=ink)
    p([(0,0),(0,1.05),(.26,.8),(.07,.38),(.65,.97),(.8,.87)])
    p([(.38,.47),(.95,1.04),(.66,1.04),(.86,1.47),(.62,1.56),(.43,1.12),(.23,1.32),(.23,.82)])
def mast(d,section,light=False):
    ink=paper if light else black
    sign(d,111,76,33,ink)
    text(d,(170,104),'反人类科技有限公司',30,ink)
    text(d,(1808,103),section,26,ink,'E','rm')
    d.line((110,154,1810,154),fill=ink,width=2)
def stamp(label):
    im=Image.new('RGBA',(480,220))
    d=ImageDraw.Draw(im)
    d.rounded_rectangle((14,14,465,202),14,outline=red,width=9)
    d.rounded_rectangle((29,29,450,187),7,outline=red,width=3)
    text(d,(240,100),label,91,red,'B','mm')
    a=np.asarray(im).copy()
    a[:,:,3]=(a[:,:,3]*np.random.default_rng(22).uniform(.55,1,a.shape[:2])).astype('uint8')
    return Image.fromarray(a).rotate(11,expand=True,resample=Image.Resampling.BICUBIC)
seal=stamp('即日生效')
def center(im,item,x,y,scale=1):
    if scale<.03:return
    if scale!=1:item=item.resize((round(item.width*scale),round(item.height*scale)),Image.Resampling.BILINEAR)
    im.paste(item,(round(x-item.width/2),round(y-item.height/2)),item)
@functools.lru_cache(None)
def still(name):
    im=Image.new('RGB',(W,H),black if name=='close' else red if name=='stop' else paper)
    d=ImageDraw.Draw(im)
    if name=='memo':
        mast(d,'INTERNAL MEMO     /     002')
        text(d,(110,266),'关于准时下班的决定',76)
        text(d,(1808,278),'致全体员工',34,ash,'R','rm')
        text(d,(119,846),'下 班 时 间',38,red,'B')
        d.line((110,917,1810,917),fill=black,width=2)
        text(d,(110,981),'工作日适用',29,black,'R')
        text(d,(1807,981),'HUMAN RESOURCES     /     01',25,black,'E','rm')
    elif name=='stop':
        mast(d,'PREVENTION     /     001',True)
        text(d,(960,362),'为 杜 绝 加 班',53,paper,'R','mm')
        text(d,(960,604),'让他上不了班。',194,paper,'B','mm')
        d.line((110,917,1810,917),fill=paper,width=2)
        text(d,(110,979),'经研究，一致通过。',32,paper,'R')
        text(d,(1808,979),'APPROVED',29,paper,'E','rm')
    elif name=='controls':
        mast(d,'PREFERENCES     /     002')
        text(d,(123,314),'自主选择',35,red)
        text(d,(115,470),'按需添乱。',124)
        text(d,(124,658),'一项就够？',52,black,'R')
        text(d,(124,757),'也可以两项全开。',52,black,'R')
        text(d,(121,978),'右键托盘里的红头巾，随时关掉。',33,ash,'R')
    elif name=='absent':
        mast(d,'ATTENDANCE     /     006')
        text(d,(960,347),'本 日 唯 一 缺 勤 人 员',46,black,'R','mm')
        text(d,(960,630),'您。',278,red,'B','mm')
        d.line((110,917,1810,917),fill=black,width=2)
        text(d,(110,979),'考勤结果',32)
        text(d,(1808,979),'火柴人出勤率    100%',32,black,'B','rm')
    elif name=='close':
        sign(d,910,158,96,red)
        text(d,(953,450),'捣乱 Windows',137,paper,'B','mm')
        text(d,(960,611),'胆小图标   /   赛博强盗',45,paper,'R','mm')
        text(d,(960,816),'反人类科技有限公司',39,paper,'B','mm')
        text(d,(960,916),'github.com/newbeefsama/ShyIcons',33,'#bbbcbf','E','mm')
    return im
menus=[Image.open(f'm-{n}.png').convert('RGB').resize((752,638),Image.Resampling.LANCZOS) for n in ('single','both')]
shadow=Image.new('RGBA',(920,810));sd=ImageDraw.Draw(shadow);sd.rectangle((80,92,840,730),fill=(0,0,0,59))
shadow=shadow.filter(ImageFilter.GaussianBlur(34))
def card(t):
    if t<4.02:
        im=still('memo').copy();d=ImageDraw.Draw(im)
        text(d,(87,554),'17:59' if t<2.59 else '18:00',394,black,'E')
        dx=105+font(394,'E').getlength('17:59' if t<2.59 else '18:00')
        text(d,(dx,610),str(57+int(t/.865)).zfill(2) if t<2.59 else '00',72,ash,'E','lm')
        if t>=2.61:center(im,seal,1490,606,1.35-.45*ease((t-2.61)/.135)+.04*ease((t-2.75)/.08))
    elif t<10.55:im=still('stop').copy()
    elif t<48:
        im=still('controls').copy();d=ImageDraw.Draw(im)
        both=t>=46.21
        x=985;y=235+round(36*(1-ease((t-42.56)/.3)))
        im.paste(shadow,(x-84,y-80),shadow)
        im.paste(menus[int(both)],(x,y))
        if t>43.43:
            f=ease((t-43.4)/.48)
            d.rounded_rectangle((x+14,y+11,x+14+int(710*f),y+75),12,outline=red,width=5)
        if both:d.rectangle((119,708,713,812),fill=paper);text(d,(124,757),'全开。',73,red)
    elif t<56.6:im=still('absent').copy()
    else:im=still('close').copy()
    return im
def frame_at(sec):
    data=sp.check_output([ff,'-v','error','-ss',str(sec),'-i','take1.mp4','-frames:v','1','-pix_fmt','rgb24','-f','rawvideo','-'])
    return Image.frombytes('RGB',(W,H),data)
def view(im,z,x,y):
    if z<1.002:return im
    k=1./z
    x=min(W-W*k/2,max(W*k/2,x));y=min(H-H*k/2,max(H*k/2,y))
    box=(max(0,x-W*k*.5),max(0,y-H*k*.5),min(W,x+W*k*.5),min(H,y+H*k*.5))
    return im.resize((W,H),Image.Resampling.BILINEAR,box=box)
def cam(t):
    if t<8.15:
        k=ease((t-4.1)/3.45);return 1+2.42*k,696,387
    if t<14.86:
        k=ease((t-10.55)/2.05);return 1.18+1.23*k,410,160
    if t<18.5:
        k=ease((t-14.86)/2.65);return 2.41-.94*k,438,158+386*k
    if t<24.68:
        k=ease((t-18.5)/4.3);return 1.44-.44*k,508,502
    if t<28.16:
        k=ease((t-24.65)/3);return 1+.97*k,1180,496
    if t<29.86:return 3.65+.25*ease((t-28.16)/1.7),930,432
    if t<30.98:return 3.78+.22*ease((t-29.86)/1.12),1510,580
    if t<32.28:return 4.15+.22*ease((t-30.98)/1.3),1264,475
    if t<35.5:return 1.95-.85*ease((t-32.28)/2.84),1210,505
    if t<42.56:return 1.12+.41*ease((t-35.5)/3.4)-.29*ease((t-40.64)/.7),1170+118*ease((t-38)/1.9),490
    if t<54.72:return 1+.29*ease((t-47.6)/3.8),738,477
    return 1,960,540

caption=[
(4.10,7.66,'我们决定，从源头解决加班问题。'),
(11.18,14.73,'以前，打开软件只需双击。'),
(15.15,17.92,'现在，您得先追上它。'),
(20.24,24.19,'如果您手速够快，我们也有应急预案。'),
(24.68,27.75,'这是我们新招的五位同事。'),
(28.18,29.88,'平时，他们放哨。'),(29.88,30.98,'串门。'),(30.98,32.20,'轮流午休。'),
(32.3,35.65,'一旦发现有人试图工作……'),
(36.00,37.98,'他们就会齐心协力，'),(38.0,40.13,'拉住您的鼠标。'),
(40.21,42.38,'用力一甩，就能挣脱。'),
(48.16,51.57,'现在，六个人共用一台电脑。'),
(51.79,54.49,'五个人，都在认真工作。')]
@functools.lru_cache(None)
def sub(s):
    f=font(49,'B')
    layer=Image.new('RGBA',(round(f.getlength(s))+84,100))
    d=ImageDraw.Draw(layer)
    d.rounded_rectangle((1,2,layer.width-1,96),radius=15,fill=(9,14,23,199))
    text(d,(layer.width/2,46),s,49,'#ffffff','B','mm')
    return layer
def label(im,t):
    d=ImageDraw.Draw(im)
    if t<8: tag='00    加班申请'
    elif t<14.86:tag='01    正常桌面'
    elif t<24.61:tag='02    胆小图标'
    elif t<42.5: tag='03    赛博强盗'
    else:tag='04    两项全开'
    # Keep identification away from the action in each shot.
    tx=1500 if (t<24.61 or 47<t) else 70
    if 28.16<=t<32.28:tx=70
    d.rounded_rectangle((tx,59,tx+344,120),radius=7,fill=black)
    d.rectangle((tx+13,76,tx+19,103),fill=red)
    text(d,(tx+39,88),tag,30,'white','B')
    text(d,(tx+326,89),'REC',20,'#ff7468','M','rm')
    for start,end,string in caption:
        if start<=t<end:
            center(im,sub(string),960,959+round((1-ease((t-start)/.1))*10))
            break
    if 12.9<t<14.7:
        for tick in (13.58,13.82):
            k=(t-tick)/.49
            if 0<k<1:
                z=cam(t)[0];x,y=410*z,101*z
                rr=round(34+82*k)
                d.ellipse((x-rr,y-rr,x+rr,y+rr),outline='white',width=round(7*(1-k))+1)
    if 48.26<t<54.58:
        count=6 if t<51.76 else 5
        text(d,(1663,352),str(count).zfill(2),203,'white','E','mm',stroke_width=2,stroke_fill='#132542')
        text(d,(1663,505),'共用电脑' if count==6 else '在岗人数',46,'white','B','mm',stroke_width=2,stroke_fill='#132542')
    return im
def edit(t,im):
    if t<4.02 or 8.15<=t<10.55 or 42.56<=t<47.57 or t>=54.72:return card(t)
    return label(view(im,*cam(t)),t)
def contact():
    snaps=[3.4,6.8,9,13.65,16.3,21.5,26.8,28.83,30.1,31.7,36.8,39,41,43.6,46.6,49.5,52.4,55.2,57.4,59.7]
    out=Image.new('RGB',(4*512,5*288))
    for j,t in enumerate(snaps):
        item=edit(t,frame_at(t));out.paste(item.resize((512,288)),(j%4*512,j//4*288))
    out.save('contact.jpg',quality=94)
def render():
    rd=sp.Popen([ff,'-v','error','-i','take1.mp4','-pix_fmt','rgb24','-f','rawvideo','-'],stdout=sp.PIPE)
    wr=sp.Popen([ff,'-v','error','-y','-f','rawvideo','-pix_fmt','rgb24','-s','1920x1080','-r','60','-i','-','-an','-c:v','h264_nvenc','-preset','p5','-cq','18','-b:v','0','-pix_fmt','yuv420p','-movflags','+faststart','cut.mp4'],stdin=sp.PIPE)
    for i in range(3600):
        raw=rd.stdout.read(W*H*3)
        f=edit(i/60,Image.frombytes('RGB',(W,H),raw))
        wr.stdin.write(f.tobytes())
        if i%300==0:print('seconds rendered',i//60,flush=True)
    rd.stdout.close();rd.terminate();rd.wait()
    wr.stdin.close()
    assert wr.wait()==0
if __name__=='__main__':
    if sys.argv[2]=='check':contact()
    else:render()
