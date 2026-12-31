# Plays one of the challenges through the menu with real presses: trial.sh <id> <number> "tools/rig/challenge.py <number>" "c1 c2 ..."
import sys; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from drive import run
def press(b): return [('hold',b,1),('wait',.22),('hold',b,0),('wait',.3)]
def shot(n): return [('shot',n),('wait',.1)]
A=press('A'); D=press('D_DOWN'); w=lambda s:[('wait',s)]
R=[('to',-80,8,90,.28),('to',70,-2,90,.20),('wait',.10)]; L=[('to',80,8,-90,.28),('to',-70,-2,-90,.20),('wait',.10)]     # flat cuts to the right and to the left
CH=[('to',0,95,0,.30),('to',0,-45,0,.18),('wait',.10)]; REST=[('to',0,30,0,.25)]                                          # chop
SR=[('to',-55,70,-45,.3),('to',50,-40,-45,.2),('wait',.1)]; SL=[('to',55,70,45,.3),('to',-50,-40,45,.2),('wait',.1)]      # slants
games={0:shot('c1')+w(3.6)+shot('c2')+(R+w(.35)+L+w(.35)+CH+REST+w(.3))*3+R+shot('c3')+(L+w(.3)+R+w(.3))*3+shot('c4')+(CH+R+L+w(.2))*4+shot('c5')+(R+w(.2)+L+w(.2))*10+shot('c6')+(R+w(.2)+L+w(.2))*8+w(4)+shot('c7')+w(2)+shot('c8'),
 'm':shot('c1')+D+w(.4)+shot('c2')+D*2+w(.4)+shot('c3')+D*5+w(.4)+shot('c4')+A+w(.5)+shot('c5')}
def ready():                                                                                              # a busy machine starts slowly
    import os,time
    log=os.environ['RIG']+'/emu/Logs/dolphin.log'
    for i in range(300):
        if os.path.exists(log) and b'LL title' in open(log,'rb').read(): return
        time.sleep(.2)
if __name__=='__main__': ready(); run(games[int(sys.argv[1]) if sys.argv[1].isdigit() else sys.argv[1]],'p1')
