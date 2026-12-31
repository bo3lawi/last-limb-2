import math,time,sys,subprocess
from math import sin,cos,radians as R
def mul(a,b):
    ax,ay,az,aw=a;bx,by,bz,bw=b
    return (aw*bx+ax*bw+ay*bz-az*by, aw*by-ax*bz+ay*bw+az*bx, aw*bz+ax*by-ay*bx+az*bw, aw*bw-ax*bx-ay*by-az*bz)
conj=lambda q:(-q[0],-q[1],-q[2],q[3])
def rot(q,v): r=mul(mul(q,(*v,0)),conj(q)); return r[:3]
def ypr(y,p,r):
    y,p,r=R(y)/2,R(p)/2,R(r)/2
    return mul(mul((0,sin(y),0,cos(y)),(sin(p),0,0,cos(p))),(0,0,sin(r),cos(r)))
def log(q):
    if q[3]<0:q=tuple(-c for c in q)
    s=math.sqrt(sum(c*c for c in q[:3])); k=2 if s<1e-6 else 2*math.atan2(s,q[3])/s
    return tuple(c*k for c in q[:3])
# script: list of ('to',yaw,pitch,roll,secs) ('wait',s) ('btn',name) ('shot',file) ('hold',btn,on)
BIAS=(0,0,0)
SLOW=float(__import__("os").environ.get("SLOW","1"))
def run(script,pipe='p1'):
    f=open(__import__('os').environ['RIG']+'/emu/Pipes/'+pipe,'w',buffering=1)
    cur=(0,0,0); dt=1/200; q=ypr(*cur); t=time.time(); after=[]
    def step(ang,push=0):
        nonlocal q,t
        n=ypr(*ang); w=log(mul(conj(q),n)); q=n
        w=[c/dt for c in w]; a=[c*9.81 for c in rot(conj(q),(0,1,0))]; a[2]-=push
        w=[w[k]+BIAS[k] for k in range(3)]; W=(-w[0],w[2],w[1]); A=(-a[0],a[2],a[1])
        u=lambda v,s:min(1,max(0,.5+v/(2*s)))
        f.write("SET MAIN %.5f %.5f\nSET C %.5f %.5f\nSET L %.5f\nSET R %.5f\n"%(u(W[0],20),u(W[1],20),u(W[2],20),u(A[0],40),A[1]/40,A[2]/40))
        t+=dt*SLOW; d=t-time.time()
        if d>0: time.sleep(d)
        elif d<-.1: t=time.time()
    for c in script:
        if c[0]=='to':
            n=max(1,int(c[4]/dt)); s0=cur
            for i in range(1,n+1):
                x=i/n; x=x*x*(3-2*x) if len(c)<6 else x
                step(tuple(s0[k]+(c[1+k]-s0[k])*x for k in range(3)))
            cur=c[1:4]
        elif c[0]=='zero': cur=(0,0,0); q=ypr(0,0,0)
        elif c[0]=='wait':
            for i in range(int(c[1]/dt)): step(cur)
        elif c[0]=='push': # secs, m/s2: forward, and stopped again
            n=max(2,int(c[1]/dt))
            for i in range(n): step(cur,c[2]*sin(2*math.pi*i/n))
        elif c[0]=='btn':
            f.write("PRESS %s\n"%c[1])
            for i in range(14): step(cur)
            f.write("RELEASE %s\n"%c[1])
            for i in range(10): step(cur)
        elif c[0]=='hold': f.write("%s %s\n"%("PRESS" if c[2] else "RELEASE",c[1]))
        elif c[0]=='shot': subprocess.Popen(['ffmpeg','-loglevel','error','-y','-f','x11grab','-video_size','1280x720','-i',__import__('os').environ['DISPLAY']+'.0+0,0','-frames:v','1',__import__('os').environ['RIG']+'/'+c[1].split('/')[-1].replace('.png','')+'.png'])
