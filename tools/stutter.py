"""Late frames and what they waited for, from a log made with XBE_PERF=1. usage: stutter.py <log> <from s> <to s>"""
import re, sys
lo, hi = float(sys.argv[2]), float(sys.argv[3])
own, cap, fps, screen, render, titles, steps = [], 0, [], [], 0, [], []
for l in open(sys.argv[1], encoding='utf-8', errors='replace'):
    m = re.match(r'\[ *([\d.]+)\]', l)
    if not m or not lo <= float(m[1]) <= hi: continue
    if 'late title' in l: titles.append(l.split('late title frame: ')[1].strip())
    elif 'late frame:' in l: render += 1
    elif "title's own time" in l: own.append(l.split('time ')[1].strip())
    elif 'perf: step' in l: steps.append([float(x) for x in re.findall(r'([\d.]+) ms', l)])
    elif 'on screen for' in l:
        for a, n in re.findall(r'(\d+)ms x(\d+)', l): screen += [int(a)] * int(n)
    elif (f := re.search(r'perf: ([\d.]+) fps', l)): fps.append(float(f[1]))
ms = sorted((float(t.split(' ')[0]) for t in titles), reverse=True)
print(f'{sys.argv[1]}: {sum(fps) / max(1, len(fps)):.1f} fps (lowest second {min(fps, default=0):.0f}), late title frames {len(ms)}, over 30 ms {sum(x > 30 for x in ms)}, worst {ms[:1]}, late renders {render}')
if screen: print('  on screen ms:', ' '.join(f'{k}x{screen.count(k)}' for k in sorted(set(screen))))
if own: print('  ', own[len(own) // 2])
if steps: print(f'   step {sum(s[0] for s in steps) / len(steps):.2f} ms, changes by {sum(s[1] for s in steps) / len(steps):.2f} ms from frame to frame')
if '-v' in sys.argv: print('\n'.join('   ' + t for t in titles))
