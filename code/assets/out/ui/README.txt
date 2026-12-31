Interface pictures of Last Limb 2. Forged iron, parchment, blood red. Made by tools/assets/ui_*.py (all: tools/assets/ui_all.sh).
All sizes and positions are dots of the texture from the upper left. The screen sizes are proposals for 640 x 480.
tools/assets/ui_check.py puts everything together from the finished .tex files; copy its numbers if in doubt. It is a drawing on the PC, not the game.

Alpha: plain "source alpha" blending (SRCALPHA, INVSRCALPHA), texture times colour (MODULATE). The colours are NOT multiplied with alpha.
glow is different: grey only, no alpha: add it (SRCALPHA, ONE or ONE, ONE) times a colour.
cards, weapons, things, map are CMPR: alpha is 0 or 1. No small levels anywhere, so do not draw a picture smaller than half its size.
All are clamped. In an atlas stay half a dot inside the cell when you magnify.

ATLASES: ui/<name>.txt has a line for every picture: name x y w h, for bars also the window x0 y0 x1 y1 inside the picture
  icons    512 x 512   48 signs of 64, 8 per row, white with grey facets and dark rim: tint them. After the numbers: what each may stand for
  buttons  512 x 256   32 of 64: a b c z 1 2 plus minus, pad (pad_up ... pad_sides pad_updown), home, stick (stick_up ... stick_any), arrows, lock, done, no, place marks
  motions  512 x 256   8 of 128: left right up down stab raise tilt (remote), nunchuk (raise the shield)
  weapons  1024 x 512  26 of 168 x 84, 6 per row (not 128 x 64: larger cells hide the hard rim of CMPR). Draw 2 : 1. "flail" is the whole flail
  things   512 x 256   24 of 64: 7 shields, items, candle, powder barrel (barrel_boom), pumpkin
  signs    512 x 256   8 heraldic signs of 128, white, to be tinted; armsword is the sign of the game
  cards    1024 x 512  common rare epic legendary, 256 x 384 each, and seal_common ... seal_legendary, 64 each
  bars     256 x 256   see below

NINE PATCHES: border b in the texture, c on the screen
  panel  128 x 128  b 40  c 20 to 30   dark plate, iron corners. Text from c - 6 inwards
  paper  128 x 128  b 40  c 20 to 34   torn parchment. Dark text, e.g. (61, 33, 23), headings (107, 18, 13)
  glow   128 x 128  b 48  c 30 to 36   the bright line lies 36 dots inside the texture: put the box larger than the thing by 0.75 c on each side, and draw it first
BUTTONS: button, button_on (chosen), 256 x 64: ends of 44 dots keep their shape, the middle is stretched. 48 high on the screen: ends 33 wide

BARS (texture bars): frames keep their ends, the middle is stretched. End widths: health 60, breath 24, fury 24 (texture dots, scaled with the height)
  Draw the frame, then the fill into the window: cut it to the length, do not squeeze it. fill_lost behind the fill shows what was just lost.
  health has a round field on the left, middle 25, 28, radius 17: room for an icon or sign of 36
  slot, slot_gold, slot_red: round frames for icons of 24 to 36; charge_off, charge_on: small stones for counted things

CARDS, inside 256 x 384: icon middle 128, 104, size 72 to 76 · name middle 128, 174, room 200 x 24 · text 40, 204 to 216, 338 (dark on parchment)
  proposed size 168 x 252, the chosen one 184 x 276 with a glow behind it. Colours for the icon: rare (204,237,255) epic (255,191,178) legendary (255,230,153)

MAP, 1024 x 512: ui/map.txt has "place number name x y meaning" (middle of the drawing) and "road from to x,y x,y ...": the red line, for a marker that travels.
  Marks (buttons): place, place_next, place_done, place_shut, place_boss; put them about 34 dots above the place. No writing is on the map.

CREST 256 x 128: left the white field of a shield, right its iron rim. Draw field (tinted), sign (tinted, at 14% inside, 72% of the size), rim (white).
LOGO 512 x 256 with alpha and its own shadow.
