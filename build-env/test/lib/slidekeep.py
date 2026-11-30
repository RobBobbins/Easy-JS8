"""Every draggable line keeps its place (Rob, 2026-11-29: the upright Call Activity went back to its default width).
slidekeep.py <serial> <tag>. On each screen every line on screen is dragged about 100 px, then the window sizes are
read (unclipped, from dumpsys activity top) after: Settings and back, Home and the app again, the app stopped and
started. Every size must match what it was right after the drags (3 px).
W269 upright (main page and the upright Message Inbox), W270 Pages (Activity and Inbox tabs), W271 PC main,
W272 PC menu bar > Inbox screen, W273 FT8Call (js8_clock not compared: its text width changes with the time).
W274 a slow drag (20 px over 1.5 s) moves the upright Call Activity line at least 16 px. Each row also fails if a line moved nothing.
The app's settings file, rotation and dark mode are put back. Each part has an estimate and a limit 10% over."""
import sys, time, re
from parts import part

SER, TAG = sys.argv[1], sys.argv[2]
exec(open('inboxlook.py', encoding='utf8').read().split('\nROT = (')[0]
     .replace("open(f'shots/inboxlook.{TAG}.{t}.png', 'wb')", "open(f'shots/slidekeep.{TAG}.{t}.png', 'wb')"))

STRIP = 24 * DENSITY
W, H = d.window_size()


def measure():
    """{(id, n): (width, height)} for the visible views with js8_ ids, n = the how-many-th view with that id."""
    out = adb('shell', 'dumpsys', 'activity', 'top').decode('utf8', 'replace')
    seen, sizes = {}, {}
    for m in re.finditer(r'\{[0-9a-f]+ (\S)\S* \S+ (-?\d+),(-?\d+)-(-?\d+),(-?\d+)[^}]*app:id/(js8_[a-z0-9_]+)\}', out):
        vis, l, t, r, b, name = m.group(1), *map(int, m.group(2, 3, 4, 5)), m.group(6)
        k = (name, seen.get(name, 0)); seen[name] = k[1] + 1
        if vis == 'V':
            sizes[k] = (r - l, b - t)
    return sizes


def changed(a, b, tol=3):
    return sorted(f'{k[0]}#{k[1]} {a.get(k)}->{b.get(k)}' for k in set(a) & set(b)
                  if 'js8_clock' not in k and max(abs(a[k][0] - b[k][0]), abs(a[k][1] - b[k][1])) > tol)


def handles(x=None):
    """Line strips on screen: empty android.view.View nodes one strip thick (not cut by the screen edge)."""
    hs = []
    for n in re.findall(r'<node [^>]*>', x or d.dump_hierarchy(compressed=False)):
        if 'class="android.view.View"' in n and 'resource-id=""' in n and ' text=""' in n and f'package="{PKG}"' in n:
            b = bnd(n); w, h = b[2] - b[0], b[3] - b[1]
            # PC and FT8Call scale their window: on the tablet a strip is about twice 24 dp thick
            if 0.6 * STRIP <= min(w, h) <= 2.4 * STRIP and max(w, h) > 60 * DENSITY:
                hs.append(b)
    return hs


def neighbours(b, x=None):
    """A line is known by the windows on either side of it: the id'd views nearest its middle, before and after."""
    side = (b[3] - b[1]) > (b[2] - b[0])
    cx, cy = (b[0] + b[2]) // 2, (b[1] + b[3]) // 2
    px_ = b[0] + int(30 * DENSITY)
    before, after = (None, -1e9), (None, 1e9)
    for n in re.findall(r'<node [^>]*>', x or d.dump_hierarchy(compressed=False)):
        m = re.search(rf'resource-id="{PKG}:id/(js8_[a-z0-9_]+)"', n)
        if not m:
            continue
        v = bnd(n)
        if side and v[1] <= cy <= v[3]:
            if v[2] <= cx + STRIP and v[2] > before[1]: before = (m.group(1), v[2])
            if v[0] >= cx - STRIP and v[0] < after[1]: after = (m.group(1), v[0])
        if not side and v[0] <= px_ <= v[2]:
            if v[3] <= cy + STRIP and v[3] > before[1]: before = (m.group(1), v[3])
            if v[1] >= cy - STRIP and v[1] < after[1]: after = (m.group(1), v[1])
    return side, before[0], after[0]


MOVES = []
SMALL = False  # Rob's own device: 40 px right / down, so no window reaches its smallest size and dragging back is exact


def undo(reaches):
    """Without run-as (a release build, Rob's own settings): each line dragged back by what it was dragged, last
    first. [reaches]: ways to bring lines on screen (upright: page top, waterfall, inbox; Pages: the two tabs)."""
    for key, dx, dy in reversed(MOVES):
        for go in reaches:
            go()
            x = d.dump_hierarchy(compressed=False)
            hit = [b for b in handles(x) if neighbours(b, x) == key]
            if hit:
                b = hit[0]
                x0, y0 = ((b[0] + b[2]) // 2, (b[1] + b[3]) // 2) if key[0] else (b[0] + int(30 * DENSITY), (b[1] + b[3]) // 2)
                adb('shell', 'input', 'swipe', str(x0), str(y0), str(x0 - dx), str(y0 - dy), '700'); time.sleep(1.5)
                break
        else:
            print(f'  undo: line {key[1]} | {key[2]} not found', flush=True)
    MOVES.clear()


def drag_all(t, done):
    """Drag each line on screen not dragged yet, the screen read again after every drag."""
    fails = []
    while True:
        x = d.dump_hierarchy(compressed=False)
        todo = [(b, neighbours(b, x)) for b in handles(x)]
        todo = [(b, k) for b, k in todo if k not in done]
        if not todo:
            return fails
        b, key = todo[0]
        done.add(key)
        side = key[0]
        before = measure()
        if side:
            x0, y0 = (b[0] + b[2]) // 2, (b[1] + b[3]) // 2
            x1, y1 = (x0 + 40, y0) if SMALL else (x0 + (-100 if x0 > W // 2 else 100), y0)
        else:
            x0, y0 = b[0] + int(30 * DENSITY), (b[1] + b[3]) // 2
            x1, y1 = (x0, y0 + 40) if SMALL else (x0, y0 + (-100 if y0 > H // 2 else 100))
        adb('shell', 'input', 'swipe', str(x0), str(y0), str(x1), str(y1), '700'); time.sleep(1.5)
        MOVES.append((key, x1 - x0, y1 - y0))
        moved = changed(before, measure())
        print(f'  {t} line {key[1]} | {key[2]} {b}: {moved[:4]}', flush=True)
        if not moved:
            fails.append(f'{key[1]} | {key[2]}')


def back_to_main():
    """The main screen with the Settings button on screen (upright: the page scrolled back to the top)."""
    for _ in range(10):
        if by_id('js8_btn_settings')[0]:
            return
        if by_id('js8_pager')[0]:  # Pages: Settings is on the Header tab
            clicktext('Header'); time.sleep(2)
            continue
        if by_id('js8_scroll')[0]:
            grips = [bnd(n) for n in nodes() if any(f' text="{g}"' in n for g in GRIPS)]
            grips = [g for g in grips if 200 < (g[1] + g[3]) // 2 < H - 240]
            if grips:
                g = grips[0]; x, y = (g[0] + g[2]) // 2, (g[1] + g[3]) // 2
                adb('shell', 'input', 'swipe', str(x), str(y), str(x), str(min(H - 200, y + H // 2)), '200'); time.sleep(1.2)
                continue
        d.press('back'); time.sleep(1.5)


def leave_and_check(t, row, after, views=(('', lambda: None),)):
    """Sizes right after the drags against: Settings and back, Home and the app again, the app stopped and started.
    [views]: (name, open it) for each screen or tab whose sizes are read; sizes of views not built are not compared."""
    def read():
        out = {}
        for name, go in views:
            go(); time.sleep(1.5)
            out.update({(name,) + k: v for k, v in measure().items()})
        return out
    s1 = read(); shot(f'{t}_dragged')
    diffs = []
    back_to_main(); clickid('js8_btn_settings'); time.sleep(2.5); d.press('back'); time.sleep(2.5)
    diffs.append(('Settings and back', changed(s1, read())))
    adb('shell', 'input', 'keyevent', 'KEYCODE_HOME'); time.sleep(2)
    adb('shell', 'am', 'start', '-n', f'{PKG}/com.js8call.example.MainActivity'); time.sleep(3)
    diffs.append(('Home and back', changed(s1, read())))
    adb('shell', 'am', 'force-stop', PKG)
    adb('shell', 'am', 'start', '-n', f'{PKG}/com.js8call.example.MainActivity')
    for _ in range(25):
        if any(f'{PKG}:id/{i}' in d.dump_hierarchy() for i in ('js8_btn_settings', 'js8_pager')):
            break
        time.sleep(1)
    time.sleep(2)
    s4 = read(); shot(f'{t}_restarted')
    diffs.append(('app restarted', changed(s1, s4)))
    bad = [f'{w}: {c[:4]}' for w, c in diffs if c]
    mark(row, not bad and not after, f'{len(s1)} sizes read; lines that moved nothing {after}; ' + ('; '.join(bad) if bad else 'every size kept 3 ways'))

ROT = (adb('shell', 'settings', 'get', 'system', 'accelerometer_rotation').decode().strip(),
       adb('shell', 'settings', 'get', 'system', 'user_rotation').decode().strip())
NIGHT = adb('shell', 'cmd', 'uimode', 'night').decode().strip()
RUNAS = b'not debuggable' not in subprocess.run([ADB, '-s', SER, 'shell', f'run-as {PKG} ls'], capture_output=True, timeout=30).stderr
print('device rotation', ROT, '| dark mode:', NIGHT, '| density', DENSITY, '| screen', W, H, '| run-as', RUNAS, flush=True)


def start(rot):
    """Release build: the app as Rob left it, turned to [rot]; the main screen up."""
    adb('shell', 'am', 'start', '-n', f'{PKG}/com.js8call.example.MainActivity'); time.sleep(3)
    adb('shell', 'cmd', 'window', 'user-rotation', 'lock', str(rot)); time.sleep(3)
    for _ in range(20):
        x = d.dump_hierarchy()
        if any(f'{PKG}:id/{i}' in x for i in ('js8_btn_settings', 'js8_pager')):
            break
        time.sleep(1)
    time.sleep(1)


def kept(t, before):
    after = measure()
    c = changed(before, after)
    print(f'  {t} after dragging back: {len(c)} of {len(set(before) & set(after))} sizes differ from before the test {c[:6]}', flush=True)


if RUNAS:
    adb('shell', 'am', 'force-stop', PKG)
    adb('shell', f'run-as {PKG} cp {PREFS} files/slidekeep_copy.xml')
adb('shell', 'settings', 'put', 'system', 'accelerometer_rotation', '0')
try:
    if not RUNAS:
        SMALL = True
        with part('W269 upright', 420, ['W269'], res, mark):
            start(0)
            W, H = d.window_size()
            top = lambda: back_to_main()
            wfr = lambda: up_reach('js8_waterfall_view', bottom=H - 300)
            ibr = lambda: up_reach('js8_inbox_reply_row')
            s0 = measure()
            done = set(); bad = drag_all('up', done)
            wfr(); bad += drag_all('up', done)
            ibr(); bad += drag_all('up', done)
            print('  upright lines dragged:', len(done), flush=True)
            leave_and_check('up', 'W269', bad)
            undo([top, wfr, ibr]); back_to_main(); kept('up', s0)
        with part('sideways', 300, ['sideways'], res, mark):
            start(1)
            W, H = d.window_size()
            if by_id('js8_pager')[0]:
                act, ibx = (lambda: clicktext('Activity')), (lambda: clicktext('Inbox'))
                act(); time.sleep(2); s0 = measure()
                done = set(); bad = drag_all('pagesact', done)
                ibx(); time.sleep(2); bad += drag_all('pagesinbox', done)
                print('  Pages lines dragged:', len(done), flush=True)
                leave_and_check('pages', 'sideways', bad, (('act', act), ('inbox', ibx)))
                undo([act, ibx]); act(); time.sleep(2); kept('pages', s0)
            else:
                s0 = measure()
                done = set(); bad = drag_all('side', done)
                print('  sideways lines dragged:', len(done), flush=True)
                leave_and_check('side', 'sideways', bad)
                undo([lambda: None]); kept('side', s0)
    else:
        adb('shell', 'cmd', 'uimode', 'night', 'no')
        with part('W269 upright', 150, ['W269'], res, mark):
            set_layout('pc', 0)
            W, H = d.window_size()
            done = set(); bad = drag_all('up', done)
            up_reach('js8_waterfall_view', bottom=H - 300); bad += drag_all('up', done)
            up_reach('js8_inbox_reply_row'); bad += drag_all('up', done)
            print('  upright lines dragged:', len(done), flush=True)
            leave_and_check('up', 'W269', bad)
        with part('W274 slow drag', 40, ['W274'], res, mark):
            back_to_main()
            x = d.dump_hierarchy(compressed=False)
            b = [b for b in handles(x) if neighbours(b, x) == (True, 'js8_band_activity', 'js8_call_activity')][0]
            w0 = measure()[('js8_call_activity', 0)][0]
            x0, y0 = (b[0] + b[2]) // 2, (b[1] + b[3]) // 2
            adb('shell', 'input', 'swipe', str(x0), str(y0), str(x0 - 20), str(y0), '1500'); time.sleep(1.5)
            w1 = measure()[('js8_call_activity', 0)][0]
            mark('W274', w1 - w0 >= 16, f'20 px over 1.5 s: Call Activity width {w0} to {w1}')
        with part('W270 Pages', 130, ['W270'], res, mark):
            set_layout('swipe', 1)
            W, H = d.window_size()
            clicktext('Activity'); time.sleep(2)
            done = set(); bad = drag_all('pagesact', done)
            clicktext('Inbox'); time.sleep(2)
            bad += drag_all('pagesinbox', done)
            print('  Pages lines dragged:', len(done), flush=True)
            leave_and_check('pages', 'W270', bad, (('act', lambda: clicktext('Activity')), ('inbox', lambda: clicktext('Inbox'))))
        with part('W271 PC', 110, ['W271'], res, mark):
            set_layout('pc', 1)
            W, H = d.window_size()
            done = set(); bad = drag_all('pc', done)
            print('  PC lines dragged:', len(done), flush=True)
            leave_and_check('pc', 'W271', bad)
        with part('W272 PC Inbox screen', 120, ['W272'], res, mark):
            def inbox():
                if by_id('js8_inbox_table')[0]:
                    return
                back_to_main(); clickid('js8_menubar_inbox'); time.sleep(3)
            inbox()
            done = set(); bad = drag_all('pcinbox', done)
            print('  Inbox screen lines dragged:', len(done), flush=True)
            leave_and_check('pcinbox', 'W272', bad, (('inbox', inbox),))
        with part('W273 FT8Call', 110, ['W273'], res, mark):
            set_layout('ft8call', 1)
            W, H = d.window_size()
            done = set(); bad = drag_all('ft8call', done)
            print('  FT8Call lines dragged:', len(done), flush=True)
            leave_and_check('ft8call', 'W273', bad)
finally:
    with part('put back', 25):
        if RUNAS:
            adb('shell', 'cmd', 'uimode', 'night', 'yes' if 'yes' in NIGHT else 'no')
        if RUNAS:
            adb('shell', 'am', 'force-stop', PKG)
            adb('shell', f'run-as {PKG} cp files/slidekeep_copy.xml {PREFS}')
            adb('shell', f'run-as {PKG} rm files/slidekeep_copy.xml')
            adb('shell', 'input', 'keyevent', 'KEYCODE_HOME')
        adb('shell', 'cmd', 'window', 'user-rotation', 'free')
        adb('shell', 'settings', 'put', 'system', 'user_rotation', ROT[1])
        adb('shell', 'settings', 'put', 'system', 'accelerometer_rotation', ROT[0])
        print('put back: rotation', (adb('shell', 'settings', 'get', 'system', 'accelerometer_rotation').decode().strip(),
              adb('shell', 'settings', 'get', 'system', 'user_rotation').decode().strip()),
              '| dark mode:', adb('shell', 'cmd', 'uimode', 'night').decode().strip(),
              '|', ('copy left' if b'slidekeep_copy' in adb('shell', f'run-as {PKG} ls files') else 'no copy left') if RUNAS else 'app left open', flush=True)
print('RESULT', 'PASS' if res and all(r[1] for r in res) else 'FAIL', flush=True)
