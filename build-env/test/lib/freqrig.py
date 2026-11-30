"""W275-W277: a frequency picked in the app goes to the radio (Rob, 2026-11-30: tablet + IC-7300, Settings > Frequency
changed nothing; the app saved the pick and the next rig read put the radio's frequency back).
S22-Fresh upright, debug build, Hamlib NET rigctl (model 2) to the stand-in rig fakes.py on the PC (10.0.2.2:4599),
which must be running. freqrig.py <serial>. Each part has its own estimate and a limit 10% over (parts.py)."""
import sys, time, subprocess, re, html, socket
import uiautomator2
from parts import part, TimedOut

SER = sys.argv[1]
ADB = r'C:\Users\Robert\AppData\Local\Android\Sdk\platform-tools\adb.exe'
PKG = 'com.easyjs8.app'
PREFS = f'shared_prefs/{PKG}_preferences.xml'
d = uiautomator2.connect(SER)
res = []


def adb(*a):
    return subprocess.run([ADB, '-s', SER, *a], capture_output=True, timeout=30).stdout


def mark(i, ok, note=''):
    print(i, 'PASS' if ok else 'FAIL', note, flush=True); res.append((i, bool(ok)))


def rig(cmd):
    """One command to the stand-in rig, as rigctld; its reply."""
    s = socket.create_connection(('127.0.0.1', 4599), 3); s.settimeout(3)
    s.send((cmd + '\n').encode()); time.sleep(.3)
    r = s.recv(200).decode().strip(); s.close()
    return r


def flog():
    return open('fakes.log', encoding='utf8', errors='replace').read().splitlines()


def sets(base):
    """F commands the rig got since line [base] of fakes.log."""
    return [l.split(' ', 2)[2] for l in flog()[base:] if ' rigctl F ' in l]


def reads(base):
    return sum(l.endswith(' rigctl f') for l in flog()[base:])


def pref(k):
    m = re.search(r'name="%s"[^>]*>([^<]*)<' % k, adb('shell', f'run-as {PKG} cat {PREFS}').decode())
    return m.group(1) if m else None


def set_prefs(**kv):
    adb('shell', 'am', 'force-stop', PKG)
    x = adb('shell', f'run-as {PKG} cat {PREFS}').decode()
    for k, v in kv.items():
        x = re.sub(r'\s*<[a-z]+ name="%s"[^>]*?(/>|>.*?</string>)' % re.escape(k), '', x, flags=re.S)
        e = f'<boolean name="{k}" value="{str(v).lower()}" />' if isinstance(v, bool) else f'<string name="{k}">{html.escape(str(v))}</string>'
        x = x.replace('</map>', f'    {e}\n</map>')
    tmp = '/data/local/tmp/p.xml'
    subprocess.run([ADB, '-s', SER, 'shell', f'cat > {tmp}'], input=x.encode(), timeout=30)
    adb('shell', f'run-as {PKG} sh -c "cat {tmp} > {PREFS}"'); adb('shell', 'rm', tmp)
    adb('shell', 'am', 'start', '-n', f'{PKG}/com.js8call.example.MainActivity')


def pick_frequency(label):
    """Settings > Frequency, then the list entry starting with [label]; back to the main screen."""
    d(text='Settings').click(); time.sleep(2.5)
    for _ in range(8):
        d.swipe(540, 700, 540, 1900, 0.2)
    time.sleep(1)
    d(textMatches=r'^\d+c?m - .*MHz$').click(); time.sleep(1.5)  # the row's value line ("Frequency" is also the heading)
    d(textStartsWith=label).click(); time.sleep(1)
    d.press('back'); time.sleep(1.5)


RIG = dict(rig_control_enabled=True, rig_type='hamlib_usb', rig_hamlib_model='2', rigctld_host='10.0.2.2', rigctld_port='4599',
           js8cfg_cat_poll_interval='1', js8cfg_ptt_method='vox', js8cfg_split='none', js8cfg_monitor_last_used=False,
           last_frequency='14078000', js8_rx_wanted=True)
assert adb('emu', 'avd', 'name').decode().split()[0] == 'S22-Fresh'

try:
    with part('setup', 35):
        rig('F 14078000')
        set_prefs(**RIG); base = len(flog()); time.sleep(14)
        print('rig reads in 14 s:', reads(base), flush=True)
except TimedOut:
    print('setup timed out', flush=True)

try:
    with part('W275', 30, ('W275',), res, mark):
        base = len(flog())
        pick_frequency('40m - 7.078')
        time.sleep(5)
        f = sets(base); now = rig('f'); p = pref('last_frequency')
        d.screenshot('shots/freqrig.w275.png')
        mark('W275', any(float(c.split()[1]) == 7078000 for c in f) and now == '7078000' and p == '7078000',
             f'F commands {f}; rig now {now}; app last_frequency {p}')
except TimedOut:
    pass

try:
    with part('W276', 20, ('W276',), res, mark):
        rig('F 10136000'); base = len(flog()); time.sleep(6)
        f = sets(base); p = pref('last_frequency')
        mark('W276', f == [] and p == '10136000', f'radio turned to 10.136: app last_frequency {p}; F sent back {f}')
except TimedOut:
    pass

try:
    with part('W277', 40, ('W277',), res, mark):
        set_prefs(**{**RIG, 'rig_control_enabled': False, 'rig_type': 'none'}); time.sleep(8)
        base = len(flog())
        pick_frequency('20m - 14.078')
        time.sleep(3)
        x = html.unescape(d.dump_hierarchy()); p = pref('last_frequency')
        d.screenshot('shots/freqrig.w277.png')
        err = 'Rig control' in x
        mark('W277', p == '14078000' and not err and sets(base) == [], f'Rig None: last_frequency {p}; error shown {err}; F to rig {sets(base)}')
except TimedOut:
    pass

print('RESULT', ' '.join(f'{i}:{"PASS" if ok else "FAIL"}' for i, ok in res), flush=True)
