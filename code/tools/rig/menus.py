# Walks through all menus: title, remotes, practice, pause, career, armoury. Build with EXTRA=-DLL_RUNG=3 to have gold to spend.
import sys; sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from drive import run
def press(b): return [('hold',b,1),('wait',.22),('hold',b,0),('wait',.3)]     # long enough for a slow emulator, too short to repeat
dn=press('D_DOWN'); up=press('D_UP'); A=press('A'); B=press('B'); ONE=press('X')
def shot(n): return [('wait',.2),('shot',n),('wait',.3)]
if __name__=='__main__':
    run([('wait',2.5)]+shot('m1')+dn*6+A+shot('m2')+B                                      # title, remotes and back
        +up+A+[('wait',1)]+shot('m3')+ONE+dn*2+A+shot('m4')+B+[('wait',.5)]+shot('m5')+ONE+dn*3+A   # practice, pause, camera, title
        +up*6+A+dn+A+shot('m6')+dn+A+shot('m7')+dn+A+dn*2+shot('m8')+A+shot('m9')+B+shot('m10')     # career, armoury
        +dn+A+shot('m11')+B+up*2+A+shot('m12')+[('wait',1.6)]+shot('m13')+ONE+shot('m14')+dn*3+A+shot('m15')+B+shot('m16'),'p1')
