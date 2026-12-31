# Fights the next career fight, reads the bill, and leaves with HOME. Build with -DLL_EASY to win, without to lose (the player stands still).
# IDLE=1: does not swing.
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from drive import run
from menus import press,shot,A,dn
from duel import swings
if __name__=='__main__':
    idle=os.environ.get('IDLE'); walk=[] if idle=='1' else [('hold','D_UP',1)]    # IDLE=2 walks into the sword
    f=walk+([('wait',44)] if idle else swings(3,7))+[('hold','D_UP',0),('wait',.5)]
    try: run([('wait',2.5)]+A+shot('c0')+A+[('wait',2)]+f+shot('c1')+[('wait',1)]+A+shot('c2')+[('wait',2.5)]+shot('c3')+A+[('wait',.6)]+shot('c4')
        +([] if idle else f+[('wait',1)]+A+[('wait',4)]+shot('c5')+A+shot('c6')+press('L')+[('wait',.1)]),'p1')
    except BrokenPipeError: print('the game has quit')
