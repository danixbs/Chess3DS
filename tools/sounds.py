"""Synthesize original WAVs and embed mono PCM16 for the 3DS (Python standard library)."""
import argparse
from array import array
import math
from pathlib import Path
import random
import sys
import wave

ROOT = Path(__file__).resolve().parents[1]
FOLDER = ROOT / 'assets' / 'sounds'
RATE = 22050
NAMES = ('move', 'capture', 'check', 'castle', 'promotion', 'mate', 'win',
         'loss', 'draw', 'warning', 'start', 'menu', 'test')
PEAK = dict(zip(NAMES, (.53, .67, .37, .52, .43, .56, .48, .43, .38, .36, .34, .24, .45)))

def smooth(t):
    t = min(1.0, max(0.0, t))
    return t * t * (3 - 2 * t)

def strike(seconds, modes, seed, noise=0.0, attack=.002):
    """Sum damped resonances and a short, band-limited contact transient."""
    rng = random.Random(seed)
    smoothed = 0.0
    data = []
    for i in range(round(seconds * RATE)):
        t = i / RATE
        smoothed += .34 * (rng.uniform(-1, 1) - smoothed)
        sample = noise * smoothed * math.exp(-t / .003)
        sample += sum(gain * math.exp(-t / decay) * math.sin(math.tau * freq * t)
                      for freq, gain, decay in modes)
        data.append(sample * smooth(t / attack) * smooth((seconds - t) / .012))
    return data

def wood(low=False, seed=13):
    base = 205 if low else 333
    return strike(.105 if low else .080, [(base * ratio, gain, decay)
                  for ratio, gain, decay in [(1,.8,.019),(1.72,.38,.012),
                                             (3.15,.22,.006),(5.4,.15,.003)]],
                  seed, noise=.70)

def bell(freq, seconds, seed):
    return strike(seconds, [(freq, 1, seconds*.24), (freq*2, .14, seconds*.14),
                            (freq*2.99, .07, seconds*.06)], seed, attack=.009)

def mix(*clips):
    out = [0.0] * max(round(at * RATE) + len(buf) for at, buf, _ in clips)
    for at, buf, gain in clips:
        offset = round(at * RATE)
        for i, sample in enumerate(buf):
            out[offset + i] += sample * gain
    return out

def sequence(*notes):
    return mix(*[(start, bell(freq, length, i), gain)
                 for i, (start, freq, length, gain) in enumerate(notes)])

def create():
    effects = {
        'move': wood(),
        'capture': wood(True),
        'castle': mix((0,wood(seed=23),1),(.055,wood(True,31),.82)),
        'check': sequence((0,523,.135,1),(.046,659,.12,.43)),
        'promotion': sequence((0,440,.145,.69),(.062,659,.155,1)),
        'mate': sequence((0,262,.22,1),(.060,392,.16,.66),(.115,523,.18,.72)),
        'win': sequence((0,392,.15,.70),(.073,494,.155,.78),(.145,659,.21,1)),
        'loss': sequence((0,440,.18,.78),(.09,349,.21,.9),(.18,294,.19,.72)),
        'draw': sequence((0,349,.19,.72),(.068,523,.18,.68)),
        'warning': sequence((0,554,.12,1),(.106,554,.10,.72)),
        'start': sequence((0,330,.17,.80),(.085,440,.155,1)),
        'menu': strike(.049, [(480,.8,.011),(920,.28,.006)], 16, .08),
        'test': sequence((0,523,.12,.82),(.10,659,.16,1)),
    }
    FOLDER.mkdir(parents=True, exist_ok=True)
    for name in NAMES:
        samples = effects[name]
        gain = 32767 * PEAK[name] / max(map(abs, samples))
        pcm = array('h', (round(gain*x) for x in samples))
        if sys.byteorder != 'little':
            pcm.byteswap()
        with wave.open(str(FOLDER / (name + '.wav')), 'wb') as out:
            out.setparams((1, 2, RATE, 0, 'NONE', 'not compressed'))
            out.writeframes(pcm.tobytes())

def load(name):
    with wave.open(str(FOLDER / (name + '.wav')), 'rb') as wav:
        if (wav.getnchannels(), wav.getsampwidth(), wav.getframerate()) != (1, 2, RATE):
            raise ValueError(f'{name}.wav must be mono PCM16 at {RATE} Hz')
        if not 0 < wav.getnframes() <= RATE:
            raise ValueError(f'{name}.wav must be at most one second')
        samples = array('h', wav.readframes(wav.getnframes()))
    if sys.byteorder != 'little':
        samples.byteswap()
    if not any(samples) or max(map(abs, samples)) >= 32767:
        raise ValueError(f'{name}.wav is silent or at clipping level')
    if max(abs(samples[0]), abs(samples[-1])) > 64:
        raise ValueError(f'{name}.wav requires short fades at both ends')
    return samples

def header():
    lines = ['// Generated from assets/sounds by tools/sounds.py.', '#pragma once',
             '#include <cstdint>', 'namespace audio_assets {', f'constexpr int rate={RATE};',
             'struct Clip {const int16_t* data; unsigned count; const char* name;};',
             'enum class Effect { ' + ', '.join(n.title() for n in NAMES) + ', Count };']
    for name in NAMES:
        samples = load(name)
        lines.append(f'constexpr int16_t {name}[]={{')
        for i in range(0, len(samples), 24):
            lines.append('    ' + ','.join(map(str, samples[i:i+24])) + ',')
        lines.append('};')
    lines += ['constexpr Clip clips[]={'] + [
        '    {%s, sizeof(%s)/sizeof(int16_t), "%s"},' % (name, name, name)
        for name in NAMES] + ['};', '}', '']
    return '\n'.join(lines)

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--synthesize', action='store_true', help='overwrite WAVs with the original sound designs')
    mode.add_argument('--check', action='store_true', help='verify WAVs match the embedded data')
    args = parser.parse_args()
    if args.synthesize:
        create()
    path = ROOT / 'source' / 'sounds.hpp'
    generated = header()
    if args.check:
        if path.read_text() != generated:
            raise SystemExit('WAVs and sounds.hpp differ. Run tools/sounds.py.')
        print(f'{len(NAMES)} WAVs verified against the embedded PCM')
    else:
        path.write_text(generated, encoding='ascii', newline='\n')
