"""Puts the tablet's upright window sizes back to the ones read before slidekeep.py ran (2026-11-29): each line dragged
until its window is within 2 px of its size before. restoreup.py <serial>. Each line its own part (est 60 s)."""
import sys, subprocess, time
sys.argv = ['x', sys.argv[1], 'restore']
exec(open('slidekeep.py', encoding='utf8').read().split('\nROT = (adb(')[0])
W, H = d.window_size()
top = lambda: back_to_main()
wfr = lambda: up_reach('js8_waterfall_view', bottom=H - 300)
ibr = lambda: up_reach('js8_inbox_reply_row')
# (line neighbours, window id, width or height, size before px, +1: dragging right/down makes it bigger, reach)
GOAL = [((True, 'js8_band_activity', 'js8_call_activity'), 'js8_call_activity', 0, 409, -1, top),
        ((False, 'js8_lists_row', 'js8_message_window'), 'js8_lists_row', 1, 611, 1, top),
        ((False, 'js8_message_window', 'js8_typing_box'), 'js8_message_window', 1, 206, 1, top),
        ((False, 'js8_status_scroll', 'js8_waterfall_view'), 'js8_waterfall_view', 1, 391, -1, wfr),
        ((False, 'js8_inbox_table', 'js8_inbox_message'), 'js8_inbox_table', 1, 240, 1, ibr),
        ((False, 'js8_inbox_message', 'js8_inbox_reply_row'), 'js8_inbox_message', 1, 120, 1, ibr),
        ((False, 'js8_scroll', None), 'js8_inbox_reply_row', 1, 90, 1, ibr)]
adb('shell', 'cmd', 'window', 'user-rotation', 'lock', '0'); time.sleep(3)
try:
    for key, vid, ax, goal, sign, reach in GOAL:
        with part(f'restore {vid}', 60, [vid], res, mark):
            for _ in range(3):
                cur = measure()[(vid, 0)][ax]
                if abs(cur - goal) <= 2:
                    break
                reach()
                x = d.dump_hierarchy(compressed=False)
                hit = [b for b in handles(x) if neighbours(b, x) == key]
                if not hit:
                    continue
                b = hit[0]
                x0, y0 = ((b[0] + b[2]) // 2, (b[1] + b[3]) // 2) if key[0] else (b[0] + int(30 * DENSITY), (b[1] + b[3]) // 2)
                dd = sign * (goal - cur)
                x1, y1 = (x0 + dd, y0) if key[0] else (x0, y0 + dd)
                adb('shell', 'input', 'swipe', str(x0), str(y0), str(x1), str(y1), '150'); time.sleep(1.5)
            cur = measure()[(vid, 0)][ax]
            mark(vid, abs(cur - goal) <= 2, f'{cur} px, before the test {goal} px')
finally:
    back_to_main()
    adb('shell', 'cmd', 'window', 'user-rotation', 'free')
    adb('shell', 'settings', 'put', 'system', 'accelerometer_rotation', '1')
    print('rotation', adb('shell', 'settings', 'get', 'system', 'accelerometer_rotation').decode().strip(), flush=True)
