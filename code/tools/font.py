from PIL import Image,ImageDraw,ImageFont
import struct
out=b''
for path,sz in(('fonts/AlegreyaSansSC-Bold.ttf',33),('fonts/PirataOne-Regular.ttf',37)):
    f=ImageFont.truetype(path,sz); im=Image.new('L',(512,256),0); d=ImageDraw.Draw(im); w=[]
    for i in range(96):
        c=chr(32+i); x=(i%16)*32; y=(i//16)*42
        l=d.textlength(c,font=f); w.append(max(1,min(32,round(l))))
        # keep wide letters inside their cell
        t=Image.new('L',(64,42),0); ImageDraw.Draw(t).text((1,33),c,font=f,fill=255,anchor='ls')
        if l>30: t=t.resize((int(64*30/l),42)); w[-1]=30
        im.paste(t.crop((0,0,31,42)),(x,y))
    b=im.tobytes(); tiled=bytearray()
    for ty in range(0,256,4):
        for tx in range(0,512,8):
            for r in range(4): tiled+=b[(ty+r)*512+tx:(ty+r)*512+tx+8]
    out+=bytes(w)+bytes(tiled)
    im.save('/tmp/font_%d.png'%sz)
open('data/font.bin','wb').write(out)
