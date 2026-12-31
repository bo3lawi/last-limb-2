"""The broom of the cleaner: item/broom. The hand is at 0, the bristles point along +y (-z in the game). /tmp/bl/v/bin/python tools/assets/broom.py"""
import random
from props_parts import *
def broom():
    random.seed(4); WOOD = (.40, .29, .18); TWIG = (.46, .35, .19); DARK = (.30, .22, .12)
    b = tube([(0, -.46, 0), (.004, 0, .003), (-.003, .55, 0), (0, .92, .002)], [.013, .0145, .014, .013], 7, 'p_wood', WOOD)
    b + tube([(0, .84, 0), (0, .90, 0)], [.027, .030], 9, 'p_soft', DARK) + tube([(0, .93, 0), (0, .97, 0)], [.034, .037], 9, 'p_soft', DARK)
    for i in range(26):
        a = 2 * pi * i / 26 + random.uniform(-.1, .1); r = .012 + .016 * (i % 3) / 2; e = r * random.uniform(2.9, 3.9); l = random.uniform(1.24, 1.34)
        b + tube([(r * cos(a), .80, r * sin(a)), (r * 1.1 * cos(a), .97, r * 1.1 * sin(a)), (e * cos(a), l, e * .75 * sin(a))], [.007, .0075, .0035], 4, 'p_soft', TWIG if i % 2 else (.52, .41, .23))
    return b
if __name__ == '__main__': ship('item/broom', broom(), ao=.05, strength=.6); sheet('broom.png', cols=1, size=(900, 380), angle=(60, 30))
