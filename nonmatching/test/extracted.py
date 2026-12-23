#!/usr/bin/env python3
"""
Do edited assets reach the game?  Edits files of tools/assets.py, builds the ROM, runs it in the
emulator and measures the sound (wav) and the screen (shot).

  extracted.py          tune, sound effect, text and logo of the USA build, about 20 seconds
"""
import os, sys, struct, subprocess, tempfile, wave
from concurrent.futures import ThreadPoolExecutor
import numpy as np
from PIL import Image

TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
RATE = 32768
MENU = ['run 600'] + ['tap A 4 90'] * 7                                     # to the main menu


def tool(tmp, *a):
    subprocess.run([sys.executable, TOP + '/tools/assets.py', *a], check=True, stdout=subprocess.DEVNULL, env=dict(os.environ, BP_ASSETS=tmp))


def play(rom, *cmds):
    subprocess.run([TOP + '/build/emu/bprun', rom], input='\n'.join(MENU + list(cmds)) + '\n', text=True, check=True, stdout=subprocess.DEVNULL)


def sound(f):
    w = wave.open(f)
    return np.frombuffer(w.readframes(w.getnframes()), '<i2').reshape(-1, 2).mean(1)


def starts(x, loud, step=.005):
    """times at which the sound comes back after silence, and the time it is heard at all"""
    k = int(step * RATE)
    e = np.array([np.sqrt((x[i:i + k] ** 2).mean()) for i in range(0, len(x) - k, k)])
    on = np.nonzero(e > loud)[0]
    return [t * step for t in on if t == 0 or not (e[max(0, t - 4):t] > loud).any()], (on[-1] - on[0] + 1) * step


def songs(d, first):
    """all songs empty but for the first track"""
    for f in os.listdir(d + '/audio/songs'):
        open(d + '/audio/songs/' + f, 'w').write(first if f.endswith('track_00.txt') else 'end\n')


def tune(tmp):
    """C E G C on one instrument, half a second each"""
    tool(tmp, 'extract', 'usa')
    notes = (60, 64, 67, 72)
    songs(tmp + '/usa', 'tempo 500000\nprog 1 5\nctrl 1 7 127\nctrl 1 10 64\n' + 'wait 960\n' * 2
          + (''.join('on 1 %d 110\nwait 440\noff 1 %d 0\nwait 40\n' % (n, n) for n in notes) + 'wait 960\n') * 8 + 'end\n')
    tool(tmp, 'build', 'usa', tmp + '/a.gba')
    play(tmp + '/a.gba', 'wav %s/a.wav' % tmp, 'run 480', 'wav off')
    x = sound(tmp + '/a.wav')
    on = [t for t in starts(x, 60)[0] if t > .1]
    first = next(t for t in on if not (np.abs(x[int((t - .7) * RATE):int((t - .1) * RATE)]) > 100).any())

    def spectrum(t):                                                         # in quarters of half tones
        s = x[int(t * RATE):int((t + .3) * RATE)]
        m = np.abs(np.fft.rfft(s * np.hanning(len(s)), 1 << 17))
        v = np.interp(110 * 2 ** (np.arange(336) / 48), np.arange(len(m)) * RATE / (1 << 17), np.log(m + 1))
        return v - v.mean()
    a, up = spectrum(first + .08), []
    for k in range(1, 4):
        b = spectrum(first + .5 * k + .08)
        up.append(float(np.argmax([(a[:len(a) - i] * b[i:]).sum() / np.sqrt((a[:len(a) - i] ** 2).sum() * (b[i:] ** 2).sum()) for i in range(72)]) / 4))
    return up == [4, 7, 12], 'tune: %s half tones up, written 4, 7, 12' % up


def effect(tmp):
    """the sound of the menu becomes a tone four times as long"""
    tool(tmp, 'extract', 'usa')
    songs(tmp + '/usa', 'end\n')
    f = tmp + '/usa/audio/samples/124_11025hz.wav'
    b = open(f, 'rb').read()
    n = (len(b) - 44) * 4
    open(f, 'wb').write(b[:4] + struct.pack('<I', 36 + n) + b[8:40] + struct.pack('<I', n)
                        + (128 + 90 * np.sin(np.arange(n) * np.pi / 8)).astype('u1').tobytes())
    tool(tmp, 'build', 'usa', tmp + '/a.gba')
    play(tmp + '/a.gba', 'run 100', 'wav %s/a.wav' % tmp, 'run 30', 'tap DOWN 4 200', 'wav off')
    x = sound(tmp + '/a.wav')
    on, long = starts(x, 60)
    s = x[int((on[0] + .03) * RATE):int((on[0] + .13) * RATE)]
    hz = np.abs(np.fft.rfft(s * np.hanning(len(s)), 1 << 18)).argmax() * RATE / (1 << 18)
    return abs(hz - 11025 / 16) < 1 and abs(long - n / 11025) < .06, \
        'sound: %.1f Hz for %.2f s, written %.1f Hz for %.2f s' % (hz, long, 11025 / 16, n / 11025)


def screen(tmp):
    """a longer menu text and a logo without its left half; the rest of the screen stays"""
    tool(tmp, 'extract', 'usa')
    f = tmp + '/usa/text/english.txt'
    s = open(f, encoding='utf-8').read()
    open(f, 'w', encoding='utf-8').write(s.replace('| SINGLE PLAYER\n', '| FLY WITH A FRIEND\n', 1))
    res = tmp + '/usa/frontend/res/'
    logo = [g for g in sorted(os.listdir(res)) if g.startswith('1_') and g.endswith('.png') and Image.open(res + g).size[0] in range(190, 215)
            and Image.open(res + g).size[1] in range(60, 80)]
    im = Image.open(res + logo[0])
    im.paste(0, (0, 0, im.width // 2, im.height))
    im.save(res + logo[0], transparency=0)
    tool(tmp, 'build', 'usa', tmp + '/a.gba')
    play(tmp + '/a.gba', 'shot %s/a.png' % tmp)
    play(TOP + '/baserom_usa.gba', 'shot %s/b.png' % tmp)
    a, b = (np.array(Image.open(tmp + '/%s.png' % k).convert('RGB')).astype(int) for k in 'ab')
    d = (a != b).any(2)
    part = [int(d[y0:y1, x0:x1].sum()) for y0, y1, x0, x1 in ((0, 80, 0, 118), (0, 80, 124, 240), (88, 110, 0, 240), (112, 160, 0, 240))]
    return part[0] > 1000 and part[1] == 0 and part[2] > 300 and part[3] == 0, \
        'screen: %d pixels changed in the left of the logo, %d in the right, %d in the first line, %d in the others' % tuple(part)


def run(f):
    with tempfile.TemporaryDirectory() as tmp:
        return f(tmp)


if __name__ == '__main__':
    bad = 0
    with ThreadPoolExecutor(3) as ex:
        for ok, t in ex.map(run, (tune, effect, screen)):
            print('ok   ' if ok else 'WRONG', t)
            bad += not ok
    sys.exit(bad > 0)
