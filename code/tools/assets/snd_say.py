"""The announcer: a deep, dark voice that carries through a hall (Silas of ElevenLabs, see snd_eleven.py; Kokoro where there is no take).  /tmp/snd/v/bin/python tools/assets/snd_say.py [from to]"""
import subprocess, sys
from snd_lib import *
from snd_tts import say
from snd_eleven import announcer
from snd_new import says

VOICE = 'bm_george'
# file: what he says (spelled for the ear where the model needs it), speed
LINES = {
    'welcome': 'Welcome, to the arena!', 'fight': 'Fight!', 'begin': 'Begin!',
    'round1': 'The first round!', 'round2': 'Round two!', 'round3': 'Round three!', 'round4': 'Round four!', 'round5': 'Round five!', 'final_round': 'The final round!',
    'wave1': 'The first wave!', 'wave2': 'The second wave!', 'wave3': 'The third wave!', 'wave4': 'The fourth wave!', 'wave5': 'The fifth wave!',
    'wave6': 'The sixth wave!', 'wave7': 'The seventh wave!', 'wave8': 'The eighth wave!', 'wave9': 'The ninth wave!', 'wave10': 'The tenth wave!',
    'next_wave': 'The next wave!', 'last_wave': 'The last wave!', 'they_come': 'Here, they come!',
    'decapitated': 'Decapitated!', 'head_off': 'Off with his head!', 'dismembered': 'Dismembered!', 'disarmed': 'He is disarmed!', 'legless': 'Not a leg to stand on!',
    'clean_cut': 'A clean cut!', 'cut_in_half': 'Cut in half!', 'impaled': 'Impaled!',
    'double_kill': 'Two at once!', 'triple_kill': 'Three at once!', 'massacre': 'Massacre!', 'butcher': 'Butcher!', 'flawless': 'Flawless!', 'finish_him': 'Finish him!',
    'perfect_parry': 'A perfect parry!', 'untouchable': 'Untouchable!', 'brutal': 'Brutal!',
    'crowd_loves': 'The crowd loves you!', 'crowd_more': 'They want more!', 'crowd_bored': 'The crowd grows bored!',
    'dead': 'You are dead!', 'victory': 'Victory!', 'champion': 'Champion, of the arena!', 'last_standing': 'The last man standing!',
    'red_wins': 'Red wins!', 'blue_wins': 'Blue wins!', 'white_wins': 'White wins!', 'draw': 'It is a draw!',
    'headsman': 'The Headsman', 'twins': 'The Twins', 'morcant': 'Sir Morcant.', 'jester': 'The Jester', 'bone_king': 'The Bone King', 'mad_king': 'The Mad King',
    'enters': 'enters the arena!', 'enter': 'enter the arena!',
    'new_weapon': 'A new weapon!', 'choose_weapon': 'Choose your weapon!', 'boon': 'Choose your boon!', 'challenge_done': 'Challenge complete!',
    'challenge_failed': 'Challenge failed!', 'record': 'A new record!', 'time_up': 'Time is up!', 'get_up': 'Get up!',
}
SPEED = {'morcant': .95}
def voiced(x):
    """deeper, thicker, louder, and the walls answer"""
    x = pitch(x, -2.6)
    double = pitch(x, -.22)                  # a hair lower underneath, for size
    y = mix((x, 0), (double, -11, .012))
    y = hp(y, 60); y = low(y, 190, 5); y = eq(y, 420, -2.5, 1.0); y = eq(y, 2700, 4, .9); y = high(y, 7000, 2)
    y = comp(y, -20, 4, .003, .09); y = drive(y, 2.0); y = comp(y, -12, 3, .002, .12)
    seed('hall'); y = room(pad(y, .05), .85, .16, 3200, .045)
    return fade(y[:int(np.max(np.nonzero(np.abs(y) > np.abs(y).max() * .012)) + 1)], .004, .12)

def deep(x, semi):
    """lower without getting slower"""
    y = pitch(x, -semi); f = 2 ** (semi / 12)
    p = subprocess.run(['ffmpeg', '-v', 'error', '-f', 'f32le', '-ar', str(SR), '-ac', '1', '-i', '-', '-af', 'atempo=%.4f' % f, '-f', 'f32le', '-'], input=y.astype(np.float32).tobytes(), capture_output=True, check=True)
    return np.frombuffer(p.stdout, np.float32).astype('float64')
def hall(x):
    """chosen by ear: one voice, no growl, no double"""
    y = hp(deep(x, 1), 55); y = low(y, 170, 4); y = eq(y, 420, -2.5, 1); y = eq(y, 2600, 4, .9); y = high(y, 7000, 1.5)
    y = comp(y, -20, 4, .003, .09); y = drive(y, 1.4); y = comp(y, -12, 2.5, .002, .12)
    seed('hall'); y = room(pad(y, .4), 1.1, .13, 3400, .045)
    return fade(y[:int(np.max(np.nonzero(np.abs(y) > np.abs(y).max() * .02)) + 1)], .003, .15)

if __name__ == '__main__':
    names = list(LINES)
    if len(sys.argv) > 2: names = names[int(sys.argv[1]):int(sys.argv[2])]
    for n in names:
        put('say/' + n, [lambda: hall(announcer(n)) if announcer(n) is not None else voiced(say(LINES[n], VOICE, SPEED.get(n, 1.12)))] + [lambda x=x: hall(trim(x, -34, .008)) for x in says(n)], 32000, -12)
    done()
