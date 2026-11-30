# Easy JS8 — Handoff (2026-10-20, end of the third session)

## Next session starts here (2026-11-05): audit B sections 1-12 are fixed

**State 16:25, 2026-11-30: Easy JS8 1.1.1 (build 12) (Rob)**
- 1.1.1 = dragged window sizes kept (d0ec2ad6), frequency fix (0f074a3c), decoder JS8Core f28d30c. The Nov 25-27
  commits are in the 1.1.0 release (tag 1.1.0 = 440c6d42) but the CHANGES.md 1.1.0 entry doesn't list them (Rob
  not asked yet whether to add them).
- Decoder from `E:\new-w3bguru-websites\js8core-new` (fork/main f28d30c): `legacy_decoder.cpp` (CRLF, copied
  with cp: `git show` gives LF), `callsign_hints.hpp` (LF in this repo), `decoder_state.hpp` (JS8Core's
  149b046..f28d30c diff applied; this repo's own lines kept), `engine.cpp` hints_.note gets
  task.drift_ms_at_capture (CRLF; sed -i turns it LF, edit bytes instead).
- decchk.py f28d30c (W278): see TEST-CHECKLIST. Decode time on S22-Fresh up to 7.6 s (was 2.7 s at 149b046).
- Released 2026-11-30 16:40 (Rob): tag 1.1.1 = 59281c0d pushed to fork; GitHub release "Easy JS8 1.1.1" (Latest) with
  EasyJS8-1.1.1.apk (Rob's key) and version.txt "1.1.1" (1.1.0 had no version.txt, so 1.1.0 copies never saw an
  update). Play bundle `E:\new-w3bguru-websites\easy-js8-output\Easy-JS8-1.1.1.aab` (versionCode 12, Rob's key):
  Rob uploads it in Play Console. Copy of the APK beside it.
- Pushed 0f074a3c, 3a3dbc1f, 59281c0d to fork/easy-js8. Tablet SM-X210: 1.1.1 release installed 16:22, starts, RX
  on, 20m; 100 s of RX: 1 decode, longest decode call 0.7 s (too little traffic to measure the busy case).
- Tablet test at 15:40 (1.1.0 + frequency fix) transmitted on the radio: HB and AUTO were on, so while I had it on
  14.078 (20:40:33-20:41:47 UTC) it sent @HB HEARTBEAT (20:41:15) and a reply to WD4KAV (20:41:45), and my 40m pick
  at 20:41:47 went to the IC-7300 2 s into that transmission. At 20:42:17 the dial was 14.078 again; cause not
  known (logcat cleared at the 16:22 install). Before any frequency change on a real radio: HB and AUTO off, no
  transmission under way.

**State 15:45, 2026-11-30: a frequency picked in the app now changes the radio's frequency (Rob; committed 0f074a3c)**
- Rob, tablet + IC-7300: Settings > Frequency changed nothing. The app saved `last_frequency` but nothing sent it to
  the rig (only the band-hop schedule and the API did); the next rig read (1 s) put the radio's frequency back.
  Never worked in Easy JS8: O02 / W21 "frequency set" went through the API, QSY tests only checked the lists.
- Fix: JS8EngineService preference listener: a `last_frequency` that differs from `currentDialHz` goes to the rig
  (`setFrequency`) when rig control is connected. A value from a rig read already equals `currentDialHz`, so it is
  not sent back. Covers Settings > Frequency, menu bar Set Frequency..., QSY. Not connected / Rig None: stored only,
  no error box. A frequency set through the API is sent twice (its own intent too). Comment at Js8MainFragment qsy fixed.
- Test `build-env/test/lib/freqrig.py` (W275-W277) passed on S22-Fresh (fakes.py on 4599, Hamlib model 2).
- Tablet SM-X210: release build installed 15:39 (1.1.0 build 11, Rob's key); Settings > Frequency 20m tuned the
  IC-7300 to 14.078 (read back), then 40m 7.078 again. S22 Ultra: not installed, no wireless debugging found.

**State 16:05, 2026-11-29: dragged window sizes kept (Rob; uncommitted)**
- Rob, tablet upright: he widened the Call Activity and it went back narrow. `applyPanels()` (Js8MainFragment) put back a
  width it kept from the first time the screen opened (the 130 dp default) at every onResume and every View change.
  Now it reads the saved width each time: `Js8LineDividers.uprightCallWidthPx` (saved, else 130 dp as in
  fragment_js8_main.xml). The field `uprightCallWidth` is gone.
- Found by the test, same file: upright lines saved and moved from the laid-out size, which lags a drag's last moves
  (a size came back 4 px off). Now from the size last set (`wNow` / `hNow`).
- Found on the tablet: a slow drag barely moved an upright line (16 px moved it 2): each move under half a pixel was
  rounded away. Js8LineHandle now passes whole pixels and keeps the rest for the next move (all lines; Pages and PC
  were not affected but get the same steps).
- Test `build-env/test/lib/slidekeep.py` (W269-W274): every line on every screen dragged, then Settings and back, Home
  and back, app restarted. Passed on S22-Fresh; tablet upright and sideways PC passed. On a release build (no run-as)
  it drags each line 40 px right / down and back. `restoreup.py` there holds the tablet's sizes of 2026-11-29 (px).
- Tablet SM-X210 has a release build signed with Rob's key (installed 15:55; a debug build can't go over it without
  wiping its settings). Built with `./gradlew assembleDebug assembleRelease` in the build container; that build
  replaced `android/app/build/outputs/apk/release/EasyJS8-1.1.0.apk` (2026-11-27 17:11) with app-release.apk.
  The tablet's earlier 1.1.0 (build 10, Rob's key) copied off it to
  `E:\new-w3bguru-websites\easy-js8-output\Easy-JS8-1.1.0-build10-from-tablet.apk`.
- S22 Ultra: not installed, no wireless debugging port open.

**State 20:05, 2026-11-26: drag bars invisible everywhere, to try (Rob; uncommitted)**
- Js8LineHandle (Js8LineDividers.kt): `SHOW_BAR = false`, so onDraw draws nothing. The 24 dp touch strips are
  unchanged, so every line still drags. `SHOW_BAR = true` puts every grey bar back.
- The gaps now show what is behind them: the main page colour (light #F0F0F0, dark #1E1E1E; black on sideways PC in
  dark mode). The 2 px bar placement above the HB CQ row (2853e340) is not visible while the bars are off.
- Help not changed: sideways.html line 221 still says "The lines between the parts move".
- barchk.py measures the bar, so it has nothing to measure while SHOW_BAR is false.
- Test: `build-env/test/lib/barsoff.py` (W267-W268), emulator and tablet; judged on the screenshots.

**State 19:50, 2026-11-26: Message Inbox in the Android look (Rob; uncommitted)**
- All three Inbox views: menu bar > Inbox (fragment_js8_inbox.xml, Js8InboxFragment), the Pages Inbox tab
  (fragment_js8_swipe.xml page 4) and the upright Inbox (js8_inbox.xml).
- New list Js8InboxList.kt replaces Js8TableView there: one row per message, From (bold while unread) with the date
  "MMM d HH:mm" UTC at the right, the message on one line, "frequency · to CALL". The selected row is in
  colorSecondaryContainer. Tap, tap again, Select More and Select All work as the table's did.
- Gone: the column headers, sort by header, the column show/hide list, the ID and the ⚑ column. Call Activity's ⚑ for
  unread senders is not changed.
- Message and reply boxes: drawable js8_inbox_box.xml, the device's surface colour, a 1 dp outline, 4 dp corners; the
  outline turns colorPrimary and 2 dp while typing. Hints kept. No labels on the box borders.
- Send: a MaterialButton with the word Send (id js8_inbox_reply, so the click code is the same) beside the reply box
  in a row js8_inbox_reply_row. The old Reply button below is gone.
- PC screen: the Settings top bar (js8_inbox_top_bar, as the Map screen). Pages tab and upright: a "Message Inbox"
  heading at 18 sp. PC screen and Pages tab background colorSurface; upright keeps the main page's background.
- Js8LineDividers: the reply line works on js8_inbox_reply_row; upright keeps its third line (under the reply row)
  with an empty view js8_inbox_end below it. Saved line positions still apply.
- js8_inbox_pc.xml is not used anywhere (no include) and was left as it was.
- Help: upright.html INBOX (rows, Send), sideways.html Pages Inbox tab (Send). The screenshots inbox.jpg and
  pages-inbox.jpg show the old look.
- Test: `build-env/test/lib/inboxlook.py` (W259-W266). The old inboxlines.py and inboxup.py use the old ids
  (← Back, js8_inbox_reply under the reply box) and were not run.
- Emulator: S22-Fresh's adb port 5601 was not listed by adb after an adb server restart; `adb connect 127.0.0.1:5601`
  reached it. After an emulator restart it was listed as emulator-5600 again.

**State 18:25, 2026-11-26: Map screen top bar as Settings (Rob; uncommitted)**
- Menu bar > Map (fragment_js8_map.xml): "← Back" and "Map" in 14.3 dp text became the Settings top bar: the
  js8_pref_back arrow, 24 dp in a 48 dp button, Map at 22 sp beside it; the bar 48 dp tall sideways, 56 dp upright
  (Js8MapFragment). Frame colours kept (js8_frame_text, js8_frame_bg). The 6 dp page padding moved to the map.
- Not changed: the Inbox screen's header is still "← Back" and "Message Inbox" in 14.3 dp text.
- Test: `build-env/test/lib/mapbarchk.py` (W257-W258) passed on S22-Fresh, the tablet and the S22 Ultra (installed 18:20). The test
  picks the app's Back (packageName): the S22's navigation bar has its own "Back". On the tablet the title
  box measures 37.3 dp against Settings' 36.0 with the same text size on screen.

**State 18:10, 2026-11-26: grey bar under the lists, sideways PC and FT8Call (Rob; uncommitted)**
- The bar under the lists was drawn 3 dp above the lists' bottom, over them, with 1 dp of list showing below it.
  Now it starts `MAIN_BAR_BELOW_LISTS` = 2 dp below them, the same frame colour as each side of the Band Activity bar
  ((GAP_BAND - BAR) / 2), then 3 dp to the buttons. The Band Activity and Call Activity bars reach down to the
  middle of it, so they meet it flush (Js8PcSplitters.apply). Touch strips unchanged.
- Test: `build-env/test/lib/barchk.py` (W255-W256) passed on S22-Fresh, the tablet and the S22 Ultra (installed 18:12). The tablet rounds the scaled
  window: 3 px above the bar, 1 and 2 px either side of the Band Activity bar; the emulator shows 2 px everywhere.
- Not changed: the Call Activity bar has no frame colour on its Message Window side (GAP_CALL 6 dp).

**State 17:20, 2026-11-26: APRS items in the long-press Saved Messages... menus (Rob; uncommitted)**
- Rob found the long-press Saved Messages... menus lacked the Saved button's APRS EMAIL / TXT / GRID / MSG. Now all
  three have them after Save Current Message: Typing Box, Band Activity (both via `addSavedAndDirected`) and Call
  Activity (`showCallMenu`). Shared `APRS_ITEMS` and `aprsItem()` in Js8MainFragment; APRS GRID still sends at once.
- Help: upright.html, the three Saved Messages... mentions say "(the same items as the Saved button)".
- Test: `build-env/test/lib/aprsmenuchk.py` (W251-W254) passed on S22-Fresh, the tablet and the S22 Ultra. APRS GRID is not tapped.
  On the S22 Ultra the first run, just after unlocking, opened no menu on the Typing Box long press
  (shots/aprsmenu.s22.email_hold.png); the next run passed every row.
- Seen, not changed: on the emulator sideways PC, the Call Activity long-press menu on an empty list opens as a two-row
  box above the list and must be scrolled (anchored to the whole list). The S22 Ultra sideways shows the same
  (three rows); the tablet shows it full height. Rob asked about it 2026-11-26.

**State 16:10, 2026-11-26: Settings gear 32 dp (Rob; uncommitted)**
- Settings top bar gear (opens Station) was Android's standard 24 dp icon; now 32 dp inside the same 48 dp button
  (`iconButton(..., iconDp = 32)` in Js8SettingsFragment). The back arrow stays 24 dp. Bar height unchanged.
- The gear shape fills about 77% of its icon box: drawn 18.7 dp before, 24.7 dp now (emulator, density 3.0).
- Test: `build-env/test/lib/gearchk.py` (W249-W250) passed on S22-Fresh, the tablet and the S22 Ultra. Fixed in the test: a stored
  uiautomator2 `.exists` re-checks the screen at every bool(), so it is wrapped in bool() when taken.
- Installed 16:07 on the tablet and 16:12 on the S22 Ultra (back on adb over Wireless debugging).

**State 15:45, 2026-11-26: Settings > Log > Open Log Directory... (Rob; uncommitted, built 15:35)**
- Settings > Log: Open Log Directory... first, then Export Log... (`open_log_dir`, Js8SettingsSchema / Fragment).
- `openLogDirectory` moved to `Js8MainFragment` companion so the menu bar and Settings share it.
- Crash found and fixed: the old code added FLAG_GRANT_READ_URI_PERMISSION for the Download/JS8CallLogs document
  the app doesn't own; Android 14 threw SecurityException and the app stopped (menu bar Log > Open Log Directory...
  too, since before today). The flag is gone; any RuntimeException (no file app, no access) shows the where-message.
- If the file app is already open, it may come up at the place it was left (seen once on the emulator at Download);
  with it closed first, both buttons open JS8CallLogs.
- Test: `build-env/test/lib/logdirchk.py` (W246-W248) passed on S22-Fresh and the tablet (Samsung's file app).
- Installed 15:41 on the tablet. S22 Ultra still offline over adb.

**State 15:05, 2026-11-26: menu bar Log > Export Log... (Rob; uncommitted, built 14:56)**
- `showLogMenu`: Export Log... third, under Open Log Directory..., opens the Export Options page
  (`navigation_js8_export`), as Settings > Log > Export Log... does. PC and FT8Call layouts (both have the menu bar).
- Test: `build-env/test/lib/logmenu.py` (W244-W245) passed on S22-Fresh (PC and FT8Call) and the tablet (PC).
- Not changed: Settings > Log has no Open Log Directory..., so upright it can't be reached (told Rob).
- Installed 14:59 on the tablet. S22 Ultra still offline over adb.

**State 15:00, 2026-11-26: pull-down text size by device (Rob; uncommitted, built 14:44)**
- New dimen `js8_menu_text`: 9.5 dp in `values/js8_styles.xml` (phones), 14.3 dp in the new
  `values-sw600dp/js8_dimens.xml` (tablets, 600 dp and wider on the short side). `Js8PopupMenuText` uses it, and
  `Js8ModeMenuText` no longer sets its own 9.5 dp, so Mode matches every pull-down: menu bar, Saved, Mode, row menus,
  Message Window, Inbox, waterfall press-and-hold, Settings Configurations. Row heights unchanged (36 dp, Mode 32 dp).
  Waterfall drop-down lists (Offset and the rest) are not menus and are unchanged.
- Checked by eye: W241-W243 (emulator phone sideways and upright, tablet sideways). Tablet upright not checked.
- Installed 14:48 on the tablet. S22 Ultra still offline over adb (Wireless debugging off: no port open).

**State 14:25, 2026-11-26: Station > UI as Android rows (Rob; uncommitted, built 14:07, tested on S22-Fresh)**
- `colorButtons`: one `row` per colour (name, #RRGGBB under it) and per font (font · style · size, or "Screen's own
  font · N pt" when none is set), K1ABC chip at the right end (`chip()`); Received / Transmitted grey labels. Routed
  out of the padded frame.
- `pickColor`: Material dialog, K1ABC sample in the row's colours, the 24 `palette` colours (6 to a line, outlined),
  Red / Green / Blue Material sliders (no tick dots, no value bubble) with numbers. The box is capped at 560 dp wide:
  a slider takes all the width it is offered and the box filled a sideways tablet. Names / numbers are sized to
  "Green" / "255" in the device's text size (fixed widths wrapped on the tablet).
- `pickFont`: one dialog with Font / Style / Size drop-downs (`formChoice`) and a K1ABC sample; replaces the three
  chained boxes. Monospace checked: the sample is Droid Sans Mono (letter positions measured against the font file).
- Test: `build-env/test/lib/uichk.py` W234-W240 passed run 9 (emulator restarted first; runs 6-8 failed W238 when a
  drop-down was tapped under ~1 s after the previous pick: the list stays shut. With 1.5 s every tap opened, 6 of 6
  on the tablet and the emulator; the test now waits 1.5 s and retries).
- `website/help/station.html` UI bullets rewritten (Rob uploads it).
- Installed 14:09 on the tablet. S22 Ultra still offline over adb.

**State 13:30, 2026-11-26: Station > Saved Messages as Android rows (Rob; uncommitted, built 13:15, tested on S22-Fresh)**
- `savedMessages`: Add saved message row, one `row` per message with a ≡ handle (drawable `js8_pref_drag`,
  contentDescription "Move <message>"). Dragging the handle lifts the row (translationZ, colorSurfaceContainerHigh),
  the rows it passes slide out of its way, letting go saves the new order. Tap a row: `editSavedMessage` (Add / Edit
  Saved Message): one outlined Message box, same character filter, capitals on save, OK greyed while empty, Delete on
  edit. The old Add / box / Delete line and table (press-and-hold drag) are gone; out of the padded frame.
- Test: `build-env/test/lib/savedchk.py` W227-W233 passed run 1 (adds ZA / ZB test messages and deletes them again).
- `website/help/station.html` Saved Messages bullets rewritten (Rob uploads it).
- Installed 13:23 on the tablet: page looked at upright dark. S22 Ultra still offline over adb (port now 43927).

**State 13:15, 2026-11-26: Station > Frequencies as Android rows (Rob; uncommitted, built 12:50, tested on S22-Fresh)**
- `frequencyTable`: Add frequency row (+, `addRow`, drawable `js8_pref_add`), one `row` per frequency ("7.078 000 MHz
  (40m)", mode · region · description under it; "All" shows as "All regions"), then Load from file… / Save to file… /
  Merge from file… / Reset to default frequencies (same Yes/No boxes, now Material). Save to file… always saves the
  whole list (the PC's save-only-selected box is gone; Rob took that). Tap a row: `editFrequency` (Add / Edit
  Frequency): outlined Frequency (MHz), Description, IARU Region and Mode drop-downs (`formBox`, `formChoice`), OK
  greyed until the frequency is above 0, red text on a bad one (`boxProblem`), Delete on edit.
- `scheduleTable`: Add schedule row, one row per entry ("HH:MM to HH:MM UTC · description" under the frequency),
  all greyed while the switch is off. `editSchedule`: outlined boxes, OK greyed until frequency and both HH:MM are
  right, Delete and Switch to Frequency Now (hops at once, as before). Both tables out of the padded frame.
- Test: `build-env/test/lib/freqchk.py` W217-W226 passed run 5 (replaces ui9.py M35-M38, which still use the old
  buttons). A schedule entry whose window holds the current UTC time starts the app's Scheduled Frequency Change
  countdown as soon as the switch is on: the test uses times 3-4 h ahead.
- `website/help/station.html` Frequencies and Frequency Schedule bullets rewritten for the rows (Rob uploads it).
- Installed 13:10 on the tablet (port 35099): looked at sideways dark, rows and form right. S22 Ultra: its port moved
  to 35745 and adb shows it offline: not installed yet (needs pairing again).

**State 10:50, 2026-11-26: APRS Beacon GPS row and Status box in the Android look (Rob; uncommitted, built 10:14, tested on S22-Fresh)**
- `aprsGpsLine`: an Android row, GPS over the status (AprsBeacon.gpsLine without "GPS: ", first letter upper case;
  id `js8_aprs_gps` on the status text, 2 lines at most). `aprsStatusWindow`: "Status" 14 sp over a rounded box
  (colorSurfaceContainerHighest, 12 dp corners), Android font 14 sp, 10 lines, scrolls as before. Both no longer in
  the tables' padded frame. On S22-Fresh upright the fix line now fits on one line.
- Test scripts brought up to the 2026-11-24 settings (they still used the drop-down and OK): `onair2.beacon_on` (row +
  choice box, gear retry, ← to the list when Station opens on a page, list scroll), `gpschk.py` (`beacon_page`
  scrolls the list; `gps()` turns the row text back into "GPS: ..."; W175 now: full text, upright not shorter than
  sideways; ← Back text replaced by the back key), `rxkeep.py` (same GPS text), `beaconchk.py` (row + choice box,
  swipes inside the box's list, page scrolled so the Status box is in view before the drag).
- Passed: W166 (beaconchk run 206), W168 + W175 (gpschk run 205), W170 (rxkeep run 202), W216 by eye.
- Seen, not changed: upright Station opens on the page last shown sideways in Pages (e.g. General), not the list.
- `website/help/station.html` APRS Beacon bullet: GPS row and Status box (Rob uploads it).
- Installed 10:46 on the tablet and the S22 Ultra: both start, no crash. Tablet left on Station > APRS Beacon
  (upright). Emulator and adb stopped.

**State 10:05, 2026-11-26: Station > Notifications as Android rows (Rob; uncommitted, built 09:55, tested on S22-Fresh)**
- Rob (tablet sideways): not Android-like, Select / Test / Clear too far from their events. Now one row per event
  (`Js8SettingsFragment.notifications`, no longer inside the tables' padded frame): name, sound under it, a thin line,
  a switch at the right. Tapping the name opens `soundChoices`: Phone's notification sound (was Clear; now leaves the
  switch as it is, Rob took the proposal) / Choose a sound file… (Select) / Play sound (Test). The box has no Cancel:
  sideways on a phone it pushed Play sound below the box's edge. Same keys as before.
- Tests: `build-env/test/lib/notifchk.py` W210-W215 passed run 3. Looked at on the tablet sideways (dark): rows right.
- Installed 10:00 on the tablet SM-X210 (paired again 09:40, connect port 35099; it had 1.0.5) and the S22 Ultra: both
  start, no crash. Tablet left open on Station > Notifications. Emulator and adb stopped.
- `website/help/station.html` Notifications bullets rewritten for the rows (not in git); Rob uploads it.

**State 09:30, 2026-11-26: APRS EMAIL / TXT / MSG forms in the Android look (Rob; uncommitted, built 09:13, tested on S22-Fresh)**
- Rob: like the other settings windows. `Js8AprsFragment.kt` rewritten: top bar ← (`js8_pref_back`) + title 22 sp + **Insert**
  (text button, id `js8_aprs_insert`, Rob picked the word and the top bar) greyed until the form is valid. Insert
  only fills the Typing Box, as OK did (Rob: keep it inserting, not sending). Outlined boxes (TextInputLayout): To
  (email address) / Phone number / To callsign / Grid, Message. Problem text red under the box once something is typed
  (same wording as the old pop-ups; an empty form opens with no red). The 67 count is the Message box's counter
  (counts the email address / phone number too). Removed: ← Back text, OK / Cancel bar, the problem pop-up.
- Tests: `build-env/test/lib/aprsform.py`, W204-W209 passed run 4 (TEST-CHECKLIST). `ui1.py` H18-H21 only check the
  Saved menu items: unchanged. Trap: uiautomator2's element click on ← (`d(description='Back').click()`) missed 3 of 3
  on APRS MSG with the keyboard up; adb input tap and coordinate clicks closed it 8 of 8 (test taps the centre now).
- Installed 09:26 on the S22 Ultra (10.0.0.35:45109): started, no crash. Not looked at on the phone.
- Emulator and adb stopped.

**State 18:15, 2026-11-25: Google Play build: Android 16 target, 16 KB engine files, screen-edge padding (Rob; uncommitted, built 18:05, tested on S22-Fresh and S22-A16)**
- Play Console: app record created on Rob's personal account "Carson VA3OSO" (package `com.easyjs8.app`, free); its
  Dashboard requires a closed test (12 testers opted in 14 days) before production. Rob keeps the website APK too.
  Not done: release signing key (Rob makes it; Play and the website APK share it), Play Console forms, version number.
- Build: AGP 8.2.2 → 8.10.1, Gradle 8.2 → 8.11.1, compileSdk/targetSdk 34 → 36, Docker image gains platform 36 and
  build-tools 35/36 (`build-env/Dockerfile`; rebuild the image once). Kotlin 1.9.22 kept.
- Engine for 16 KB memory pages (Play rule; 1.0.5 crashes at start on a 16 KB phone: "program alignment (4096)
  cannot be smaller than system page size (16384)", seen on S22-A16): `ndkVersion` 27.3.13750724 in both modules,
  `-DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON`, oboe 1.8.0 → 1.9.3. All three arm64 `.so` LOAD-aligned 16384 in the
  APK and the AAB. NDK r28 (28.2.13676358) was tried first: same decodes, but about 3 times slower decode passes on
  S22-Fresh (3.4-3.6 s against 1.0-1.3 s for 1.0.5 run back to back; r27 1.4-2.0 s). Emulator only (ARM code
  translated). S22 Ultra, 18:31-18:42 (median decode pass, 2 min each, JS8 Tactical also running): Normal 242 ms
  1.0.5 website APK against 378 ms r27; Fast 148/160, Turbo 80/82, Slow 550/714, 0x10 49/53. NDK 25 and 26 can't
  be used: their libc++_shared.so is 4 KB aligned (0x1000). Second r27 sample lost (phone left Wi-Fi). Rob, 2026-11-25: the slower
  decode is fine, keep r27. Second r27 sample 19:01: Normal 400 ms, Slow 704 ms (same as the first).
  S22 Ultra screen edges, 19:04 (`shots/edge.phone.{up,up_kb,side}.png`): upright clear of status and navigation
  bars, keyboard pushes the Typing Box up, sideways PC layout clear of the camera side and navigation bar. Phone's
  auto-rotate put back (1, 0); no Easy JS8 setting changed. The app module needs `ndkVersion` too, or the engine ships with
  debug symbols ("Unable to strip").
- Screen edges: `MainActivity.keepClearOfSystemBars()` (decor no longer fits system windows; `android.R.id.content`
  padded by status bar + navigation bar + cutout, bottom = max(bars, keyboard)); manifest `adjustResize`.
  Before/after screenshots (`shots/edge.{before,after,a16}.*.png`, side-by-sides `edge.cmp.*.png`): S22-Fresh
  before/after within 0.5 % of pixels (clock text); keyboard pushes the Typing Box up as before. Android 16 difference:
  the camera-cutout strip (sideways left, Fullscreen top) shows the light window background where Android 14 shows black.
- Release build: lint stopped it on `js8_intro.png` (only -port/-land copies, MissingDefaultResource); added
  `res/drawable-nodpi/js8_intro.png` (copy of the upright one, 87 KB). Release APK and `app-release.aab` build;
  test copy signed with the debug key (`build-env/test/out/release-test.apk`) passes install / engine start / Settings /
  sideways Map on both emulators (scratchpad `relsmoke.py`).
- New AVD **S22-A16** (port 5602): Android 16, 16 KB pages (`system-images;android-36.1;google_apis_ps16k;x86_64`),
  same 1080×2340 480 dpi screen. Its home screen is locked upright: open the app first, then turn the screen.
- S22 Ultra: Android 16, 4 KB pages; build installed 18:09; not checked yet (screen was locked).

**Next session starts here (2026-11-24, 21:00)**
- All app work below is committed and pushed to fork/easy-js8: 826bcb78 (Android-style settings, Inbox and Map in the
  PC and FT8Call menu bar, waterfall gear tab, inbox lines) and 4c6b0d86 (Keep / Reset tied). Working tree: only
  untracked test scripts, `website/`, `screenshots/`, `GPL-FREE-ROADMAP.md`, a screen recording.
- Installed: tablet SM-X210 has 4c6b0d86 (20:40). The S22 Ultra has 826bcb78's build (19:29), not 4c6b0d86: its
  wireless debugging port was closed (no port open 30000-50000); Rob: "just the tablet is fine for now".
- Rob's to-do: upload `website/help/station.html` and `settings.html` (rewritten for the new windows) and take new
  Station / Settings screenshots (he does all screenshots; never ask about them).
- Open, not decided: help bullets still bare (@ALLCALL, Operator Callsign, Hide messages, Enable Notifications,
  Automatically switch bands); N3FJP / N1MM help bullets list starting values; app row text "Find this phone's grid"
  (Acquire GPS) says "phone" where Rob's help rule says "device"; `build-env/gen_pc_layout.py` is out of date with the
  hand-edited PC / FT8Call layouts; old settings test scripts (`settop.py`, `ui3.py`, ...) tap OK / Cancel.
- Emulator, adb test processes, build container and the test web server are stopped.

**State 20:45, 2026-11-24: Keep decoded messages after restart tied to Reset ... at startup (Rob; committed 4c6b0d86, built 20:36, tested on S22-Fresh)**
- Rob: Band Activity, Call Activity and the Message Window are either kept on restart or cleared; kept by default.
  Station > Phone > Keep decoded messages after restart and General > Reset the Band Activity, Call Activity, and RX
  history at startup are one setting shown both ways round (`Js8SettingsSchema.resetActivity` / `keepActivity`,
  `activityKept`): the stored value is `js8cfg_reset_activity`; each switch writes both keys. `DecodeViewModel` (the
  old JS8Android decode list, no Easy JS8 screen) follows `activityKept`. `Js8ActivityViewModel` unchanged.
- `website/help/station.html` rewritten for the Android-style windows (Rob uploads it with `settings.html`).
- W201-W203 passed (`build-env/test/lib/keepreset.py` run 1). The restart itself (activity kept or cleared) was not
  retested: that code did not change.

**State 19:30, 2026-11-24: Inbox and Map in the PC and FT8Call menu bar (Rob; committed 826bcb78, built 19:23, tested on S22-Fresh)**
- Menu bar now "File Configurations Mode Log View Control Inbox Map Help" in `fragment_js8_pc.xml` and
  `fragment_js8_ft8call.xml` (ids `js8_menubar_inbox`, `js8_menubar_map`; Help moved to 655). Added by hand:
  `build-env/gen_pc_layout.py` no longer matches the layouts (running it drops the waterfall gear tab, `js8_pc_header`
  and `js8_pc_statusbar` ids); only its `MENU` list was updated.
- Inbox → `openInbox()` (Message Inbox screen, as View > Show Message Inbox..., which stays). Map → new screen
  `navigation_js8_map` (`Js8MapFragment.kt`, `fragment_js8_map.xml`): ← Back, title Map, the map with ⚙ + − Fit,
  shared map options, own zoom, dial frequency from `last_frequency`; tab bar hidden (`MainActivity`).
- W198-W200 passed (`build-env/test/lib/menuinmap.py` run 2). The emulator ignores the sideways lock after a fresh
  boot; the script now also calls `d.set_orientation('left')`.
- Installed 19:29 on the S22 Ultra (SM-S908W) and the tablet SM-X210 (10.0.0.105:35099): both start, no crash.
  Emulator and test processes stopped.

**State 18:45, 2026-11-24: Station and Settings windows look and work like Android settings (Rob; committed 826bcb78, built 18:31, tested on S22-Fresh)**
- Rob: both windows, both layouts, saving instant like Android, checks on the fly; Radio changes save at once but the
  radio reconnects only when the Radio page is left; **Test CAT** / **Test PTT** try them earlier. No OK / Cancel /
  Save anywhere now (replaces the 17:40 `barOnTop` bar and the About change).
- `Js8SettingsFragment.kt` rewritten above `diagnostics()`: top bar (← title, gear on the Settings window opens
  Station); Station = page list with icons and summaries (`PAGE_ICONS`, `pageSummary`), upright list then page,
  sideways 2 panes (list 34 %, page right); Settings window = one scrolling page, a coloured heading per section,
  Frequency first. Rows 56 dp: switch rows, text / number / choice popups (MaterialAlertDialog, outline box), OK
  greyed while the PC check fails (`problem()`: callsign, grid, EOT, groups, auto whitelist, CQ message). Field names
  lose their trailing colon. Removed: `renderThreeAcross`, `renderSidewaysPage`, `okBar`, `onOk`, `onCancel` and the
  old sideways layout code.
- Saving: `Js8SettingsSchema.Draft.values.put` → `onChange` → `scheduleCommit()` → `commit()` (also in `onPause`).
  The first change on a fresh install writes the PC defaults for fields never stored, as OK used to.
- Radio hold: pref `js8_radio_hold` (`JS8EngineService.PREF_RADIO_HOLD`) is true while the Station Radio page is
  open; the engine marks `radioPending` and reconnects once when the hold clears. Cleared in the engine's `onCreate`.
- Sideways, the keyboard is full screen (Android's normal on a short screen): the red message and greyed OK show
  after **DONE**. `IME_FLAG_NO_EXTRACT_UI` was tried and dropped (the popup shrank to its title).
- 13 new drawables `res/drawable/js8_pref_*.xml` (Material icons).
- Tests: `build-env/test/lib/droidset.py` (`U`, `P`, `D`), W183-W193, W195-W197 passed (TEST-CHECKLIST.md). Out of
  date, they tap OK / Cancel: `settop.py`, `ui3.py` and the older settings scripts.
- Not done: `website/help/settings.html` and `station.html` describe OK / Cancel and old names; they need new text
  and Rob's screenshots.
- Installed 18:39 on the S22 Ultra (SM-S908W): starts, no crash. Installed 19:07 on the tablet
  SM-X210 (10.0.0.105:35099, same port as before): process running, no crash; its screen was asleep, not looked at. Emulator, adb test
  processes and the build container stopped.

**State 17:40, 2026-11-24: gear tab, About, inbox lines, sideways buttons on top (Rob; uncommitted, built 17:20)**
- Last commit 53b01d88 (Station Settings list centred). Everything below is uncommitted on `easy-js8`. Installed 17:23
  (1.0.5) on the S22 Ultra (10.0.0.35:35107) and the tablet SM-X210 (10.0.0.105:35099). The tablet does not announce
  wireless debugging over mdns: find its port by scanning 10.0.0.105 ports 30000-50000, then `adb connect`.
- **Waterfall gear tab** (PC and Pages sideways): `js8_wf_ruler_gear` (`fragment_js8_pc.xml`, `fragment_js8_swipe.xml`)
  left of the Control tab, over the ruler's right end; tap = `js8cfg_show_waterfall_controls` (View > Show Waterfall
  Controls). Drawables `js8_tab_gear.xml` (line top and left, open bottom, square corners), `js8_tab_selected_square.xml`,
  `js8_groupbox_square_tl.xml`; `Js8WaterfallControls.gearTab`; `Js8PcSplitters` places it (`GEAR_W/H`, 1 px higher);
  `Js8LineHandle.skipTopPx`. **Rob: "don't touch it"** — the gear tab's own square top-left corner and the PC 1 px
  shift were done without his asking (his screenshot only showed the Control tab's top-left corner); leave both as
  they are. Control tab top-right corner still round (not asked). `wfgear.py` passed (runs 7-10, light and dark).
- **About:** no OK / Cancel in any layout (`renderStationPage`, `okBar`). OK there used to save other pages' unsaved
  changes; OK on any other page still does. `aboutpages.py` run 2 passed.
- **Inbox lines** (`Js8LineDividers`): Pages Inbox page and the Message Inbox screen (`Js8InboxFragment` →
  `setUpInboxScreen`): list | right column and message / reply, weights, 60 dp min, own prefs
  (`js8cfg_sw_split_inbox_*`, `js8cfg_ib_split_*`). Upright Message Inbox (`setUpUprightInbox`): a line under the list,
  message box and reply box, dp heights 40-1200 (`js8cfg_up_split_inbox_*`). All reset by Settings > View > Reset
  Window Sizes, not by PC View > Reset Frame Sizes. A page-scroll swipe starting on an upright line moves the line.
  `inboxlines.py` run 7, `inboxup.py` run 3 passed.
- **Sideways Settings and Station windows:** Save/OK and Cancel at the right of the ← Back row (`barOnTop`).
  `settop.py` run 1 passed.
- **Proposed to Rob, not started:** PC menu bar "… Control  Inbox  Map  Help" (FT8Call unchanged).
  Inbox opens the Message Inbox screen; Map opens a new full-screen map screen (`fragment_js8_map.xml`,
  `Js8MapFragment.kt`, nav destination, bottom bar hidden in `MainActivity`): ← Back, title Map, ⚙ + − Fit, own zoom,
  shared map options, `activityVm` for stations. Rob then asked how Android settings usually save (answered: instantly,
  no Save button; Material full-screen forms put Save top right); no change decided.
- Emulator, adb and the build container stopped.

**State 13:40, 2026-11-24: upright header band opens Settings (Rob; uncommitted, built 13:32, tested on S22-Fresh)**
- Tap on the band in "VA3OSO   20m   JS8" (`js8_callsign_band`) opens the Settings window (`openSettings`), Frequency
  first; the callsign already opened Station > General. JS8 still does nothing. W182 passed.
- `website/help/upright.html` (not in git), Band and mode: one line on the tap. Rob uploads it.
- S22-Fresh left on 14.078 MHz. Emulator and adb stopped; no test process left.

**State 13:20, 2026-11-24: old decoder files deleted, About credits (Rob; uncommitted, built 13:17, tested on S22-Fresh)**
- Deleted (git rm) `core/src/decoder/FrequencyTracker.cpp`, `FrequencyTracker.h`, `whitening_processor.h`,
  `soft_combiner.h`, `ldpc_feedback.h`: nothing used them after eb960bd4. Old versions in git history (4d4ed6af).
- About Credits, under ft8_lib (`Js8SettingsFragment.renderAbout`): "js8core-plus (JS8 decoder): Kelly-Shane Fuller,
  VA3OSO, MIT licence", "pocketfft: Max-Planck-Society, BSD licence". W181 passed upright and PC sideways.
- Emulator and adb stopped; no test process left.
- Committed 6831de05, pushed to fork/easy-js8. Installed 13:23 on the S22 Ultra (SM-S908W, now 10.0.0.35, wireless
  debugging connect port 43671; Rob paired it again, typed the code): engine started, "Decoder: deep=off hints
  call=VA3OSO", no crash; a quiet Normal decode pass took 155 ms. No radio connected, no on-air decodes seen.

**State 13:10, 2026-11-24: js8core-plus decoder in Easy JS8 (commit eb960bd4, pushed) (Rob; uncommitted, built 12:31, tested on S22-Fresh)**
- Rob: replace the old decoder outright (no switch), callsign hints on, Deep as a Settings option only.
- `core/src/decoder/legacy_decoder.cpp` is now js8core-plus (RobBobbins/JS8Core commit `6012b1e`, folder
  `E:\new-w3bguru-websites\js8core-new`), with `ldpc.cpp`, `ldpc.hpp`, `decoder_tables.hpp`, `JS8CORE-LICENSE.txt`
  (MIT), `vendor/pocketfft/pocketfft_hdronly.h` (BSD). Same `legacy_decode` / `legacy_encode` entry points, so the
  engine is unchanged apart from Deep and hints. The 2026-10-31 PC 3.0.3 stages (`FrequencyTracker.*`,
  `whitening_processor.h`, `soft_combiner.h`, `ldpc_feedback.h`) are out of the build; the files are still on disk.
- `compat/numbers.hpp`: alias `js8core::compat::numbers` (the plus decoder's name). `decoder_state.hpp`: `params.deep`,
  `hint_own_call`, `hint_heard_calls`. `engine.hpp/.cpp`: `set_deep_decoding`, `set_my_call`,
  `core/src/engine/callsign_hints.hpp` (from plus) filled before each decode, fed by each decode.
- JNI `nativeSetDeepDecoding`, `nativeSetMyCall`; `JS8Engine.setDeepDecoding / setMyCall`;
  `JS8EngineService.applyDecoderSettings` at engine start and on `js8cfg_deep_decoding` / `callsign` changes
  (log line "Decoder: deep=… hints call=…").
- Settings window > Operation, under MULTI: **Enable Deep Decoding (+2% decodes, more errors, 2x decode time)**
  (`Js8SettingsSchema.DEEP_DECODING_KEY` = `js8cfg_deep_decoding`, off). Not in the speed button menu, no +DEEP (Rob).
  Upright the label wraps to 2 lines. `website/help/settings.html` has the measured figures; Rob uploads it.
- Tests W177-W180 (`build-env/test/lib/decchk.py`, results `decchk.{old,new,deep}.json`): see TEST-CHECKLIST.
  Old against new on the same made-up signals: -20 dB 4 → 23 of 24, -21 dB 1 → 4, -22 dB 0 → 5, 0 wrong; Deep
  -21 dB 12 of 24. Longest Normal decode pass on the emulator: old 0.9 s, new 1.9 s, Deep 2.7 s. Not tried on a
  phone, real HF audio or a radio. Hints decoding a weak frame to the own call not tested.
- S22-Fresh left with Deep off. Emulator and adb stopped; no test process left.

**State 16:45, 2026-11-23: Hold PTT greyed when it can't work (Easy JS8 only, Rob; uncommitted, built 16:35, tested on S22-Fresh)**
- Station > Radio > Rig Options > Advanced, **Hold PTT between frames**: greyed (keeps its tick) with Rig None, or a
  Hamlib rig with PTT Method VOX (`active` on `js8cfg_hold_ptt` in `Js8SettingsSchema`). RTS PTT, truSDX, QMX and
  UV-Pro key PTT themselves even on VOX (`setRigPtt`), so it stays usable there. The PC never greys it. Rob asked
  after finding it had no effect on VOX.
- `website/help/station.html` line 230: one line on when it is greyed. Rob uploads it.
- Tests: `holdptt.py` (new) W176 PASS upright run 2, PC sideways run 3; `ui3.py` M24 now sets Rig RTS PTT, run 90
  PASS (`ui3.90.json` may have overwritten an older run 90 file). S22-Fresh left on Rig None, VOX, Hold PTT off.
- Emulator and adb stopped; no test process left.

**State 15:05, 2026-11-23: boxes round labelled signals, map call signs spread out (Rob; tested on S22-Fresh)**
- Waterfall, Label decoded signals on: a white 1 dp box round each decoded frame, offset to offset + width
  (FT8 +50 Hz), signal start row (slot + start delay, `signalStartMs`; FT8 slot + 0.5 s) to end row. Glow 3 dp
  drawn `BOX_GLOW_PASSES` = 4 times (half the text's 8).
- Levels, bottom to top (Rob): waterfall, cycle lines and their time, box glow, box lines, label glow, label letters.
  A box drawn later leaves out the letters of labels already shown (`clipOutRect`, API 24-25 `Region.Op.DIFFERENCE`).
- Found: decodes arrive with their end time ~12 s ahead of the newest row (the UTC is one period late), so `addLabel`
  pins the end to the top row; the box start moves up by the same amount so the box keeps the frame's length
  (the first build drew a sliver).
- Map (`Js8MapView.drawCalls`): call signs glow 3 dp x 8 (was 2 dp once). Placed mine first, then most recently
  heard: up-right, down-right, up-left, down-left of the dot; all taken (by a call sign, another dot, off the map,
  under the title): the closest free spot in any direction (Rob: "spread out"), with a thin white line from the dot.
  A dot off the map keeps its usual spot. Spot offsets cached per width (`spreadOffsets`): 49 stations draw in
  ~3 ms (first version 97 ms).
- Tests: `wflabel.py` run 8 W162-W171 PASS (emulator mic off with `adb emu avd hostmicoff`: live WebSDR audio made
  W164 and the FT8 rows pass on their own in run 7); `mapchk.py` run 13 W148-W159, W165 PASS. Busy map looked at
  with 40 injected stations T00XA-T39XD (4 per grid square), left in S22-Fresh's Call Activity.
- Call signs under the map's gear / + / − / Fit buttons (16:20, Rob): Fit and the automatic fit frame the dots in the
  area left of the button column (44 dp + 8 dp each side = 60 dp), with room for the longest call sign on the
  right, 20 dp on the left (Rob; full call sign width there used half the upright map), a text line top and bottom,
  and the title strip clear. After a drag or zoom, call signs (and dots) can still go under the buttons.
- `mapchk.py` run 15 (mic off): W148-W150, W152-W154, W156, W158, W159, W165 PASS; W151 (blank screen), W155, W157
  (timed out) failed with the emulator slow after 3.5 h (System UI 2 s frames, load 5); emulator restarted, run 16
  W151, W155, W157 PASS (W157 49 s, est 45). Run 14 failed W154/W156 with the mic on; cause not proven.

**State 13:10, 2026-11-23: dark glow behind the white waterfall text (Rob; built 13:0x, looked at on S22-Fresh)**
- Decode labels and the cycle line's time text get `setShadowLayer(3 dp, black)` and are drawn `GLOW_PASSES` = 8
  times (`glowText` in `WaterfallRenderer`), so the glows stack dark. One pass was too faint, 3 passes still faint
  over yellow (Rob: "darker"); 8 passes Rob: "the glow is good now". Screenshots `shots/glow_9_crop.png` (3),
  `shots/glow_11_crop.png` (8), live WebSDR 7.078 FT8 audio.
- Seen, Rob: leave it: a label can sit on top of the cycle line's time text (`glow_9_crop.png`, bottom left).
- No test script run for this; looked at by eye only.

**State 11:40, 2026-11-23: labels stack downward, a redraw removes them (Rob; uncommitted, built 11:27, tested on S22-Fresh)**
- Rob's choices: a label that would touch one already drawn moves down one text line (`fontSpacing`) until clear
  (`Label.line`, first decoded keeps its place); every waterfall redraw (`replotNow`: Start, Bins Per Pixel, Gain,
  Zero, Flatten, Palette, size) removes all labels, new decodes label again. The 23:35 notes below on "redrawn on
  every replot" no longer hold.
- `addLabel` clamps a signal end not reached yet (injected test decodes) to the top row's time, so the overlap check
  matches where the label is drawn (run 3 drew an injected label over an FT8 one without it).
- `wflabel.py` run 4: W162-W170 PASS, W171 FAIL (engine took no audio on that start, RX grey, "decoding ft8.wav"
  with no result in 32 s; emulator slow frames); W171 alone (run 5) PASS. FT8 check now reads logcat (the Pages
  Waterfall page has no Message Window). Screenshots: busy FT8 stacked and readable in all four layouts; injected
  K4TYP/N1MM stack; Start up clears, the next decode labels, Start down clears.
- Seen: labels past the right edge (not visible) still take space, so a visible label near the edge can sit several
  lines lower with empty lines above it (Pages, `wl_G_ft8_4.png`). Rob: leave it. Labels draw over the cycle
  line's time text.
- Still open, Rob's decision: labels cut at the right edge.
- Emulator and adb stopped; no test process left.

**State 23:35, 2026-11-22: Label decoded signals on the waterfall (Easy JS8 only, Rob; uncommitted, built 23:29, tested on S22-Fresh)**
- Waterfall Controls > Display > Waterfall group, under Display Decode Attempts: checkbox **Label decoded signals**
  (`js8_wf_decode_labels`, pref `js8cfg_wf_decode_labels`, off by default; `wrap()` in `Js8WaterfallControls`
  centres it). Unticking clears every label. Not in JS8Call.
- Each decoded frame's own text, cut to 10 characters then "…", white, 10 dp, no box, 3 dp right of the signal's
  right edge (JS8 offset + speed bandwidth; FT8 offset + 50 Hz), level with the row where the signal ends (decode
  UTC slot + start delay + 79 symbols, `Js8MainFragment.signalEndMs`; FT8 slot + 13.14 s). FT8 decodes start
  "FT8: " (Rob). Receiver `labelReceiver` in `Js8MainFragment` (ACTION_DECODE, ACTION_FT8_DECODED).
- `WaterfallRenderer`: `Line` carries its time `t`; labels kept in `labels` (400 at most) and redrawn on every
  replot from `rowsSince(endMs)`, dropped once older than the oldest kept line. `addLabel`, `clearLabels`, `slotMs`.
- Tests `build-env/test/lib/wflabel.py` W162-W171 all passed (run 1: W162/W167/W168 timed out on the test, the
  checkbox is below Scroll Speed upright and needs a page scroll; run 2 passed them). Screenshots checked: off = no
  labels; real JS8 audio at 1500 Hz labelled level with the signal's end and scrolling with it; replot (Start up
  and back) keeps them in place; PC, Pages, FT8Call layouts show them.
- **Open, Rob's decision:** (1) many decodes in one slot close together overlap into unreadable text (the busy
  FT8 WAV: about 20 labels on one row); (2) a label near the right edge is cut off (upright shows about
  500-1750 Hz; Pages sideways about 500-1000 Hz).
- Seen once, not repeated (`wlprobe.py`): in run 2 the upright scale changed between W164 and W165 (1000 Hz from
  x 555 to x 620); a probe with the same steps kept Bins Per Pixel 6 and the scale. Cause not known.
- Emulator stopped; no test process left.

**State 22:00, 2026-11-22: "IS TYPING..." notice (Easy JS8 only, Rob; uncommitted, built 21:33, tested on S22-Fresh)**
- Settings > General > Behavior, end of the Behavior group: **Send "IS TYPING..." while replying:** Off (default) /
  Once / Every 30 / 45 / 60 seconds (`Js8SettingsSchema.TYPING_NOTICE_KEY` = `js8cfg_typing_notice`: off, once, 30,
  45, 60). Not in JS8Call.
- Sends `IS TYPING...` as one undirected data frame, no callsign (`EXTRA_TX_FORCE_DATA` + new
  `EXTRA_TX_TYPING_NOTICE`; 44 JSC bits, fits every speed). Only with a callsign selected and the reply typed in
  the Typing Box: keys, pastes and word suggestions count; text the app puts in (Saved, Directed, Reply, CQ, API,
  Restore, Relay via) does not (`Js8MainFragment.appEdit`). First key sends one; a repeat goes that long after the
  last one went on air, queued 2 s early (first slot at or after it: TURBO 45 = 48 s, SLOW 45 = 60 s), only if a
  key was pressed since it went out. Send, an empty box, another or no selection, Halt, TX off, SWL end it
  (`typingNoticeTick`, once a second). No waiting for the other station (Rob).
- Not the last message: AGN?, Restore Previous Message and API currentMessage keep the real one; not shown in the
  Typing Box (`txTypingNotice` in the service). It shows in the Message Window as a sent line. While it waits or
  goes out the buttons stay usable (`TransmitViewModel.isBusyIgnoringTypingNotice`); a reply sent then goes after
  it. Send's label shows Ready / Sending for it, as for any transmission. Receiving: a normal line (Rob).
- Tests: `build-env/test/lib/typenote.py` W148-W161 all passed once (W161 failed first on the test: TX off has to be
  set with **Transmitter (TX) off at startup**, startup overwrites `js8cfg_tx_enabled`). Settings drop-down and the
  Message Window line checked on screenshots. Not tried on a phone, tablet or radio; iOS not changed (Rob: Android only).
- **Trap:** `debug_spot_host` is no longer set on S22-Fresh (seen 2026-11-22); typenote.py turns spotting off.
  Emulator stopped; no test process left.

**State 21:00, 2026-11-22: Waterfall Controls open and close upright, as the iOS app (uncommitted, built 20:53, tested on S22-Fresh)**
- Upright only (Rob): a tab opens the settings under the tabs; the tab already shown, tapped while open, closes
  them; a gear right of Timing (`js8_wf_gear`, `js8_map_gear` drawable tinted `js8_frame_text`) does either.
  Remembered in `js8_wf_settings_open`, closed on a new install (Rob: "Start closed"). PC, FT8Call
  (`js8_pc_window`) and Pages sideways (`js8_tabs`): always open, gear GONE (Rob: "no gear, always on sideways
  pages"; in Pages the three tabs filled the column, tabs end x 2137 of 2145, no room for the gear).
  `Js8WaterfallControls.setUpTabs / showTab / setOpen / showPages`; `js8_waterfall_controls.xml` tab row now
  match_parent with a spacer.
- Tests (scratchpad `wfgear.py`, gear counted only when over 60 px wide): 15 of 15 passed once: upright closed at
  start, Display opens / again closes, gear opens / closes, Control, Timing switches, open after restart; Pages,
  PC and FT8Call open with no gear, a tab tap does not close them.
- Test scripts that use the Waterfall Controls upright must open them first now. Emulator stopped; no test process left.

**State 20:30, 2026-11-22: three changes copied from the iOS app (uncommitted, built 20:18, tested on S22-Fresh)**
- The iOS app is a separate private repo, `RobBobbins/Easy-JS8-iOS-` (branched from cd19839f; 36 iOS commits
  2026-11-18 to 11-22). Rob picked these three to bring over:
- Call Activity sort: stations with a message flag (pin 3) kept callsign order whatever the sort. Now
  `Js8TableView.applySort` sorts them by the chosen key too, then a stable sort by pin (PC mainwindow.cpp
  10519-10545, as iOS f6dcb985). @ALLCALL and the groups (no sortValues) keep their own order.
- Settings > View **Keep flagged stations at the top of Call Activity** (`Js8MainFragment.CALL_PIN_FLAGGED_KEY`,
  `js8cfg_call_pin_flagged`, ticked by default = the PC). Unticked: pin 0 for flagged stations, one list in the
  chosen order, ⚑ and bold kept. Same key as iOS. Placed under Show Column Labels in Call Activity.
- Inbox hints, grey (`js8_typing_hint`) like the Typing Box: list "YOUR STORED MESSAGES WILL BE LISTED HERE."
  (`Js8TableView.emptyHintText`, set in `Js8Inbox.setColumns`; shows only with no rows), message box "TAP A MESSAGE
  IN THE LIST TO READ IT HERE.", reply box "TYPE YOUR REPLY HERE." (`android:hint` in js8_inbox.xml,
  js8_inbox_pc.xml (not used by any code), fragment_js8_inbox.xml, fragment_js8_swipe.xml).
- Help: `website/help/settings.html` View gains the new box's bullet (Rob's wording, 2026-11-22).
- Tests (scratchpad scripts, not in the repo): upright, 2 new flagged + 2 plain stations injected; box on:
  K3FLB, K1FLA, K4SPB (newest first; before the fix it was callsign order), then W4PLN, N2PLN; box off: W4PLN,
  K3FLB, N2PLN, K1FLA, K4SPB; box on again: same as first. All passed once. Hints: message database backed up,
  emptied, all three hints seen in upright, PC, Pages and FT8Call sideways; database put back (4 messages), list
  hint gone with messages. All passed once. landscape_layout left `pc` as found.
- Not done: CHANGES.md entry (no version number chosen), not on a phone or tablet. Emulator stopped; no test process left.

**State 19:25, 2026-11-18: version 1.0.5 (build 8), CHANGES.md (committed with this note)**
- Version raised by hand in `android/app/build.gradle.kts` (nothing raises it automatically; it stayed 1.0.4 for 4 commits).
- `CHANGES.md` (new, Rob): build notes per version, New / Changed / Fixed. Fixes go there, not in the README.
  README **Added** lists features only (Rob: a fixed mistake of ours is not a feature): Station map, APRS beacon added.
- Station > About: Features list has Station map and APRS beacon with GPS and SmartBeaconing; upright two columns of
  seven (was six). Sideways one column, the last two below the screen (scrolls, as before). `about_chk.py` passed run 3
  (runs 1: the check did not scroll sideways).
- `website/index.html` (not in git): Version 1.0.5 (build 8).
- 18:55: the 17:26 build (1.0.4) installed on the S22 Ultra, S20 (SM-G981W, paired 2026-11-18) and tablet SM-X210
  (paired again; it does not announce its connect port; found by a port check, 43061). Rob saw the GPS line on two
  lines on the S22 Ultra. Build 1.0.5 (19:21) not installed on the phones yet.

**State 17:45, 2026-11-18: GPS line two lines if needed, old scripts fixed for Station OK staying (uncommitted, built 17:26, tested on S22-Fresh)**
- GPS line (Rob: "two lines for the gps if needed"): `Js8SettingsFragment.aprsGpsLine` wraps at a space, at most 2 lines
  (was one line, cut off "…, EN94MN56…" upright on the S22 Ultra). Upright on S22-Fresh: "GPS: fix 22:29:11 UTC (0:16 ago), ±5 m,"
  then "FN03HP46AS" (seen in `build-env/test/lib/shots/gps.4.upright-fix.png`). Shorter lines stay on one line.
  The page below moves down one line while the fix line shows.
- New row W175 in `gpschk.py` (runs with W168): upright window, fix line in full, height at least 1.5 times its sideways
  one-line height (126 px against 75 px). Passed run 5 (run 4 failed on the test's 1.7 threshold; padding counts once).
  W167, W168 passed run 4; W168 again run 5.
- Old scripts after Station OK stays: fixed `s812chk.py` W122 (no box = saved; Station staying open is expected),
  `ui3.py` M03 (OK takes no callsign with SWL, stays; ← Back leaves: 'Station Settings' gone, since the Settings window
  behind also shows "Radio"), `mapchk.py` W153 (← Back after OK; the Layout page shows the word Map). Passed once:
  W122, M03 (run 92), W153. Checked unchanged, passed once: ui9 M08U M10U M23U, ui4 M14 M15, uicolchk W41.
  Not changed and not run (their OK is a pop-up box's OK, not Station's): wside (Rename box), air13 E32 (Message Not
  Sent box), air14 S01/S02 (first start, refused OK), s27chk W104 (Idle Timeout box).
- Installed 18:55 on the S22 Ultra, S20 and tablet; Rob saw the GPS line on two lines on the S22 Ultra.

**State late 2026-11-17: radio reconnect on OK, GPS until fix, failure causes named (uncommitted, built, tested on S22-Fresh, installed on the S22 Ultra)**
- Radio reconnect (Rob: "i shouldn't have to hit rx on and off"): the phone had RX started with Rig Icom IC-7300
  (Hamlib USB), then Rig None / VOX saved; TUNE and the beacon failed "Rig control is not connected" because the engine
  reads rig settings only in `startEngine`. Now a change to any `RADIO_KEYS` pref (rig type, model, port, serial
  settings, PTT method/port, QMX settings) reconnects the radio 0.3 s after OK, as the PC does
  (`radioReconnectRun` in JS8EngineService): waits while transmitting; the beacon is not restarted (`radioReconnect` flag),
  no "RX turned off" line. A beacon due during the reconnect waits: "Beacon waiting: the radio is reconnecting".
- GPS until fix (Rob: "the 30 secondos then quit doens't work"): no 30-second limit. At beacon time with no fix:
  "Beacon time: waiting for the GPS fix", live line "Waiting for GPS fix: m:ss so far"; the beacon goes out at the fix,
  the next one an interval after it. "Beacon not sent: no GPS fix in 30 seconds" is gone (`FIX_WAIT_MS`, `skip` removed).
- Causes named: "Beacon not sent: transmission failed" replaced by `lastTxFailReason`: "radio not connected (PTT Method
  is VOX)" / "the radio did not key (PTT Method is …)" / "UV-Pro transmit timed out" / "PTT did not release at the end".
- Tests (once): W172, W173 (`radiochk.py`, new) passed run 2 (run 1: the test tapped the search box, test fixed);
  W161, W162 (rewritten for GPS until fix), W166 passed run 3; W170 passed run 3. Seen on screen: the APRS Beacon
  window with location off ("Beacon time: waiting for the GPS fix", "Waiting for GPS fix: 0:21 so far").
- Installed on the S22 Ultra (SM-S908W). Tablet and S20 2026-11-18 18:55. GPS line cut off upright: fixed 2026-11-18 (two lines).
- APRS beacon Off at every app start (Rob: "YES" to going back to Off each start; an update kept "2 minutes" and the
  beacon came back with RX). `AprsBeacon.offAtAppStart`, once per app process, from `MainActivity.onCreate` and
  `JS8EngineService.onCreate`: after an update, a reboot, or a restart by the phone too. Log "App started: APRS beacon
  set to Off". Tests now turn the beacon on from the page after start (`beacon_on` in onair2.py).
  W174 (`rxkeep.py`, new) passed run 4; W170 run 5; W172, W173 run 3; W161, W162 run 4.
- Seen on the phone at install: Easy JS8 was running before (pid 26351) and not after. The install stops the app;
  Android does not restart it. Saved APRS beacon read "0" right after the install.

**State at 21:55, 2026-11-17: Station OK stays on the page, APRS Beacon GPS line (uncommitted, built 21:45, tested on S22-Fresh)**
- Station OK (Rob): saves, "Settings saved", stays on the same page and scroll place, in both layouts
  (`Js8SettingsFragment.onOk`, `if (station)`). PC: OK closes the window. ← Back / Cancel still leave. The Settings
  window's Save is unchanged (closes). A layout change still redraws: Pages at once, the separate window when left.
- GPS line (Rob): Station > APRS Beacon, one line under **APRS beacon:** (`Special("aprs_gps")`, id `js8_aprs_gps`,
  `AprsBeacon.gpsLine`, updated every second). The page never turns the GPS on (Rob: "the gps only turns on when the
  aprs beacon is enabled"); timed beacons keep the GPS on only for each fix. Lines: `GPS: no location permission` /
  `turned off in phone settings` / `off (APRS beacon off)` / `off (APRS beacon not running)` /
  `searching, U of S satellites used` (GnssStatus while the beacon listens) / `fix HH:MM:SS UTC (m:ss ago), ±N m, <grid10>` / `no fix yet`.
- W167 (OK stays, both layouts) passed runs 1, 3; W168 (GPS line) passed runs 2, 3 (`gpschk.py`); W166 passed again runs 27, 28.
  Test provider gives no satellites; the emulator's GPS showed "0 of 6". Satellite counts on a real phone not seen.
- Not updated: older scripts that expect OK to leave the Station page or window (s812chk Block A line 410, ui3/ui4
  `toggle`, ui9, uicolchk, wside, air13, air14, s27chk 775, mapchk W153). They will need a ← Back after OK.
- Installed on the S22 Ultra and tablet 21:54 (both started, no crash).
- Beacon timer fix (found on the S22 Ultra 21:55: "Next beacon in 0 s", then nothing): `AprsBeacon.scheduleCycle`
  passed elapsedRealtime times to `Handler.postAtTime`, which takes uptimeMillis (no deep sleep). On a phone that
  has slept, the fix and beacon landed hours or days ahead; the emulator never sleeps, so W161 passed. Now postDelayed.
  Built 21:57; W161, W162, W166 passed runs 29, 30. Installed on the S22 Ultra 22:09; its screen was off, the engine
  never started and Samsung froze the app. Then on the phone (screen on, RX off, CAT red): fix 20 s, beacon 22:13:02;
  next fix started 19 s before beacon time, fix in 8 s, beacon 22:14:42. Both "APRS beacon dropped: engine not running"
  (RX off; the engine stopped 22:12:37 when the phone's Recents screen opened). Timer works on the phone; nothing sent.
  Upright on the phone the GPS line is cut off ("…, EN94MN56…"); Rob to pick two lines or shorter wording. Not on the tablet.
- RX kept on (Rob 22:20, "it shouldn't turn it off"): the phone log showed "Task removed; stopping engine" at 22:12:37
  (Easy JS8 closed from the open-apps screen). `onTaskRemoved` now leaves RX, TX and the beacon running (PC: closing
  quits). RX off = the RX button only. `js8_rx_wanted` (set by ACTION_START / ACTION_STOP, cleared when the audio
  device is unplugged): a restart by the phone (START_STICKY, no intent) turns RX on again (`restartRxAfterKill`).
- APRS beacon only while RX is on (`AprsBeacon.rxOn`, started after "Engine started successfully", stopped in stopEngine).
  Before, Android's restart of the service brought the beacon back without RX (the 22:13 / 22:14 "dropped" lines).
- Status window wording (Rob: "nothing vague"): Beacon made / Beacon waiting for the next transmit slot at N Hz /
  Beacon transmitting (once per beacon) / Beacon sent / Beacon not sent: RX is off, transmission failed, the engine
  refused it, Listening only (SWL) is checked, no callsign on Station > General, TX frequency is in the 30m WSPR
  sub-band, no GPS fix in 30 seconds / Beacon not sent in full: Halt pressed / Beacon waiting: <reason> /
  RX turned off: APRS beacon stopped / APRS beacon waiting: RX is off; GPS line "GPS: off (RX is off)".
  A sent beacon shows in red in the Message Window like a heartbeat (seen on S22-Fresh).
- Tests (once each, Rob 22:25: twice is for the audits only): W169-W171 `rxkeep.py` passed run 1 (W170 again run 3
  after the "transmitting once" fix, built 22:37); W161, W162, W166 passed run 31 (beaconchk.py wording updated).
  Killed in the background on S22-Fresh, RX and the microphone came back ("not silenced"). A real phone not checked.
- Installed on the S22 Ultra 22:39 (screen off). Not on the tablet. Emulator stopped.
- Open: the app holds no wake lock and sets no alarm; a timed beacon with the screen off relies on the phone staying
  awake (sound capture). Not checked on a real phone.
- Emulator stopped; no test process left.

**State at 12:05, 2026-11-17: Map screen in the Pages layout (uncommitted, built 11:50, tested on S22-Fresh)**
- Rob: map of stations and who hears who, offline map, sixth button, every station with a grid, medium detail, options in settings.
  The PC has no map; this is Easy JS8 only.
- `Js8MapView.kt`: Natural Earth 1:50m outlines (public domain) in `android/app/src/main/assets/map/world50m.bin`
  (549 KB, made by `tools/make_map_asset.py` from the GeoJSON files), Mercator. Dots: my grid (red) and every Call
  Activity station with a grid (yellow) inside Callsign aging and the map's own aging. Lines: me to every Call Activity
  station not heard only through a relay, plus `Js8Activity.hearing` (PC heard graph). The heard graph is not saved
  across app restarts (PC the same), so lines between other stations come back only when heard again.
  Pinch zoom, drag, double tap fits again; the map follows new stations until it is moved.
- Pages buttons: Header, Activity, Waterfall, Inbox, Map (`js8_tab_5`), Station (`js8_tab_4`, id kept for the test scripts).
- Station > Layout > group **Map**: Lines (Arrows / Plain lines / No lines), Remove stations from map after (Same as Call
  Activity / 15 / 30 minutes / 1 / 2 hours), Show callsigns (on), Show state and province lines (on), Show grid squares (off).
  Keys `js8cfg_map_*`.
- W148-W154 (`build-env/test/lib/mapchk.py`) passed twice. Screens: `build-env/test/lib/shots/map.2.*.png`.
- Zoom buttons (Rob, 12:10): + and − (44 dp, blue) bottom-right of the map, 2 times in / out around the middle
  (`Js8MapView.zoomBy`, ids `js8_map_zoom_in`, `js8_map_zoom_out`).
- Fit button (Rob, 12:20): under −, 44 dp (Rob kept 44 dp after smaller was offered), "Fit" 16 sp, id `js8_map_fit`,
  `Js8MapView.fitAll` (same as double tap; the map follows new stations again until moved). W156 passed twice
  (runs 5, 6); W148-W155 passed again in run 5 (built 12:23).
- Gear button (Rob, 12:30): above +, 44 dp, black gear (`drawable/js8_map_gear.xml`, Material Icons, Apache 2.0),
  id `js8_map_options`. Opens `Js8MapOptions` (a box 300 dp wide, left of the buttons, top at the map's top) with the
  five Map settings; each change saved at once and drawn; a tap outside closes it. Choice lists shared with Station >
  Layout (`Js8MapView.LINE_CHOICES`, `AGING_CHOICES`). W157 passed twice (runs 8, 9); W148-W156 passed again in run 7
  (built 12:36). The open box covers about 40% of the map's width.
- Double tap (Rob, 13:05): zooms 2 times in with the tapped spot staying under the finger (`Js8MapView.zoomAt`, also
  used by pinch); Fit is now the only way to fit every station. W154 changed, passed runs 10, 11, 12; W148-W157 all
  passed in run 12 (built 13:08). Installed on the S22 Ultra 13:52 and the tablet SM-X210 13:56 (tablet paired again,
  Rob typed the code; both started, no crash; the map not looked at on either).
- Heard list rebuilt at start (Rob, 14:10; the PC keeps it only while running): `Js8Activity.rebuildHeard` replays the
  saved Band Activity ("A: B ..." = A hears B, HEARING replies) after `fromJson` in `Js8ActivityViewModel` init.
  Tablet data: 764 directed frames, 61 lines between stations that both have a grid. Side effect: Call Activity
  press-and-hold **HEARING:** / **HEARD BY:** lines also show the rebuilt lists after a restart (PC: empty).
  W158 passed twice (runs 13, 14), built 14:03. Installed on the tablet 14:07 and the S22 Ultra 14:07.
- Line colours (Rob, 14:15): green both ways, yellow one way, in Arrows and Plain lines; station dots white with a
  black edge (were yellow). Test colour checks changed (W149-W152, W154 dots found as white with callsigns off, W157,
  W158). W148-W158 passed runs 15 (+15b W153) and 16, built 14:17. Not on the phone or tablet yet.
- Map title (Rob, 14:25): top left, white on a dark strip, "EASY JS8 - callsign - band - date" with the date in UTC;
  outside the bands the dial frequency ("27.5550 MHz"). Js8MapView.drawTitle; Js8MainFragment.renderFrequency sets
  map.dialHz. Fit leaves the strip clear so it covers no station. The title is also the map's content description
  (tests read it; TalkBack reads it). W148-W159 passed runs 20 and 21, built 14:32. Not on the phone or tablet yet.
- APRS beacon (Rob, 15:20): Station > General > APRS Beacon group. **APRS beacon:** Off / 2 / 5 / 10 / 15 / 30 minutes /
  1 hour / SmartBeaconing, plus 7 SmartBeaconing settings (km/h; greyed unless SmartBeaconing). service/AprsBeacon.kt;
  JS8EngineService.sendAprsBeacon sends "@APRSIS GRID <10-char grid>" over the air like a typed message (TX offset).
  Each beacon gets a new GPS fix first (GPS provider only), which also sets My Maidenhead Grid Locator; the fix starts
  early by the last fix time; at beacon time it waits up to 30 s, then the beacon is skipped. SmartBeaconing: GPS on
  the whole time, HamHUD/Direwolf rules, turn slope in degrees x mph. Engine service now asks for location too
  (FOREGROUND_SERVICE_LOCATION, type microphone|location) while the beacon is on, so it works with the screen off.
  OK on Station asks for precise location when the beacon is on. Js8Grid.fromLatLon(..., 10).
  Found: JS8EngineService.messageQueued is copied from the screen (MainActivity observe) and sticks while the screen
  is off; the beacon does not check it. Heartbeats still do (not changed, told Rob).
  The emulator GPS always reports direction 0: W163 uses the test provider (positions only). GPS-reported direction
  only on the phone (RADIO-CHECKLIST A2). W160-W163 passed runs 10 and 11, built 15:44. Not on the phone or tablet yet.
- Message-queued fix (Rob, 16:25): MainActivity copies TransmitViewModel.txState into JS8EngineService.messageQueued
  with observeForever (removed in onDestroy); observe(this) stopped with the screen off and left it "queued", holding
  back scheduled heartbeats and Frequency Schedule changes. The APRS beacon checks it again, like a heartbeat.
  W160-W164 passed runs 15 and 16, built 16:27 (the emulator exited once, run 14, restarted). Installed on the S22 Ultra and tablet 16:57.
- APRS Beacon page (Rob, 17:10): the APRS Beacon group moved from General > Station to its own Station page after
  Reporting (Js8SettingsSchema Section("APRS Beacon")). W160-W164 passed runs 19 and 20, built 17:14. Not on the phone
  or tablet yet. RADIO-CHECKLIST beacon rows renamed A1, A2 (11 and 12 were taken by the rig-options table).
- Upright map (Rob, 17:50, "just put it in there", to be tweaked): the Pages layout's map, title and four buttons
  between Waterfall Controls and Inbox, 300 dp tall (fragment_js8_main.xml "8a. Map"). Map wiring moved to
  setUpMap() so both layouts get it. A drag on the map moves the map, not the page. W165 passed runs 22, 23;
  W148-W159 passed again runs 24, 25 (built 17:52). Seen in the screenshots: at 300 dp the button column covers
  stations at the right edge (VE3TST's label, K1AAA). Installed on the tablet 19:15 and the S22 Ultra 19:16
  (its wireless debugging port is now 38773).
- APRS Beacon status window (Rob, 19:30): Station > APRS Beacon, under APRS beacon:, 10 lines, scrolls inside.
  The beacon's events with UTC time (AprsBeacon.note, last 200, kept while the app runs); the last line counts down
  live (AprsBeacon.liveLine, every second). The engine service adds "Waiting for the transmitter: <reasons>",
  queued / not sent / dropped / rejected. Found by the window and fixed: OK saved the 8 beacon settings one by one
  and the beacon restarted 8 times; the service now restarts it once (beaconRestart posted).
  W166 passed runs 22-24; W161-W164 again runs 23, 24; W160 runs 25, 26 (built 19:37).
- S22 Ultra (SM-S908W, Rob's phone, wireless debugging 10.0.0.185): paired again 13:02 (it had dropped this PC; Rob
  typed the code); the 12:36 build installed 13:03, app started, no crash. Not looked at on the phone.
  W155 passed twice (runs 3, 4); W148-W154 passed again in run 3 (built 12:12).
- Rob, 12:10: the map is far from finished; phone when Rob says.
- Not tested: real radio decodes, a real phone or tablet, pinch zoom (adb has no two-finger touch).
- Emulator stopped; no test process left.


**State at 23:45, 2026-11-07: waterfall blank after a transmit on the tablet (uncommitted, built 23:32, not on the tablet yet)**
- Tablet (SM-X210, IC-7300 USB sound card) on the air: twice the receive sound went to zeros the moment a transmit
  opened its sound output, and stayed zeros after the transmit (22:29:29 until the app restart 23:19; 23:20:08 until
  now, output closed 23:20:23). Rig read PTT off (`1c 00 00`). Android's own record (dumpsys media.audio_flinger,
  Signal power history) shows -38 dB, then -89 dB and zeros from that second. Both times the output was an
  AAudio MMAP stream (`AudioMmapOut`, flags 0x4001) on USB Headset Out. Reopening the capture (app restart) brought the sound back.
- Fix: `adapters/android/src/audio_oboe.cpp` `OboeAudioOutput::start` uses PerformanceMode::None and SharingMode::Shared
  (was LowLatency / Exclusive, upstream since d299ced8): the output goes through Android's mixer, not MMAP.
- S22-Fresh: W143 (`hbhalt.py`, 10 rounds) passed twice (runs 201, 202); during a heartbeat the app's sound is on the
  MIXER thread with signal (TX rms 0.38), capture read on through and after it. The emulator has no MMAP, so the
  tablet fault can't be reproduced there. Not tested: the tablet with the IC-7300 (needs Rob at the radio).
- Earlier transmits today that worked: no log left (logcat starts 23:12), so it isn't known which path they used.
- Emulator stopped; no test process left.
- Installed on the tablet 23:53 (Rob, "install please"). At 23:43:53 the IC-7300's USB had re-connected (cause unknown):
  new numbers sound in 600 / out 595 (were 567 / 562), CAT `/dev/bus/usb/001/012` (was 1009), so the app started on
  the Internal Microphone with no rig. Saved settings changed on the tablet (app stopped first; backup in the session
  scratchpad `tablet_prefs.bak.xml`): `last_audio_device_id` 600, `js8cfg_output_device` 595, `js8cfg_ptt_port` and
  `rig_hamlib_usb_port` android-usb:1012:0. 23:55: CAT green, 7.078 MHz, radio sound on the waterfall.
- Seen, not changed: the app keeps the radio's devices by Android's number, which changes when the USB re-connects;
  it then falls back to the tablet microphone without saying so.

**State at 13:30, 2026-11-07: Message Window resize, Band Activity line per message (uncommitted, built 11:46, on the tablet)**
- Message Window resize jumped to the first line: `textIsSelectable` gives the box a hidden cursor that setText puts
  at 0, and Android scrolls a selectable TextView to its cursor on resize (TextView.onMeasure -> onPreDraw, or later in
  onLayout). Fix in `Js8MainFragment.kt`: the selection is removed after each setText; `keepMessageWindowPlaceOnResize`
  puts the newest line back at the bottom, or keeps the first line shown. First try (restore only) failed: the deferred
  jump in onLayout was recorded as the place to go back to.
- Band Activity: 50 frames per offset (`Js8Activity.BAND_FRAMES`, PC 10, both caps). Settings > View
  "New Band Activity line for each message" (`js8cfg_band_line_per_message`, default off = PC): display only,
  `bandRowLines` cuts an offset's frames at each frame the sender marked first; row id `o<offset>.<first frame ms>`,
  `bandRowOffset` reads the offset back (click, double-click, menu act on the whole offset as before).
- Defaults (Rob, 11:45): the box ticked; "Remove messages from band activity after:" Disabled (was 2 minutes; the
  callsign one was already Disabled). Built 11:46.
- W144-W147 (`mwband.py`) passed runs 6 and 7 on the 11:46 build. Regressions on the 11:46 build: air2 44/45 runs
  66 and 67 (B04 test data); s27chk 26/27 runs 66 and 68 (W95 test setup); tapchk 3/3 runs 68 and 69. s27chk run 67
  stopped at W83 by an ANR: main thread in HardwareRenderer.setStopped, RenderThread in qemu_pipe_read, 90th gpu
  percentile 4950 ms; the emulator had been started without `-cores 8 -memory 4096 -gpu host`. Restarted with them:
  15 ms. tapchk run 66: its callsign letter was chr(64 + run) = chr(130); now `chr(65 + (run - 1) % 26)`.
- Tablet: the 11:46 build installed 13:26; 7.078 MHz, one rig_open, no USB read errors, box ticked, both agings 0.
- Emulator stopped; no test process left.

**State at 11:05, 2026-11-07: two Hamlib connections on one USB port (uncommitted, built 08:45, tested on S22-Fresh)**
- Cause of the tablet's 14164.039564 MHz (2026-11-06 21:50): the first service started a Hamlib USB open, was
  destroyed (task removed) before it finished; its late "open failed" (21:50:03.45) reached the dead service, whose
  one-time retry (`rigFailure` -> `rigOpen`) opened a second connection beside the new service's. Log: "rig_open ok"
  twice, every USB read error twice; the radio's 7.078 MHz bytes (`80 07 07 00`) split across replies.
- Fix: `JS8EngineService.staleHamlibOpen` (after `rigOpen`): the network, USB and Bluetooth Hamlib opens keep the
  start generation and rig object; a result after the engine stopped is ignored, a rig it opened is closed.
- Regressions after the PC restart, runs 62 and 63 (`regress.hamlib.62.log`, `regress.hamlib.63.log`): air2 52/53
  twice (B04 test data), s27chk 26/27 twice (W95 test setup), same fails as runs 60 and 61. Emulator started from Git
  Bash (`emulator.exe -avd S22-Fresh -no-snapshot -port 5600`); PowerShell Start-Process hung before the restart.
- Not on the tablet yet: at 11:00 the tablet (1.0.4 from 23:55 11-06, freeze fix only) was running on the air, dial
  7.078 MHz read correctly, decoding; installing would close the app, left for Rob. The USB path can only be tested
  on the tablet with the IC-7300.

**State at 22:40, 2026-11-06: sound stop froze the tablet (uncommitted, built 22:12, on S22-Fresh, not on the tablet yet)**
- Tablet on the air, 21:48-21:50: an auto HB ACK stuck "still going out"; Test CAT pressed 21:49:25 froze the screen
  (ANR 21:49:49, killed 21:49:57, restarted). Freeze report (`dumpsys dropbox --print data_app_anr`): the Js8Tx thread in
  `OboeAudioOutput::stop` held `mutex_` and waited for the sound callback thread, which waited for `mutex_` in
  `onAudioReady`; the main thread in `testCat` -> `stopEngine` -> `JS8Engine.close` waited behind it.
- Fix: `adapters/android/src/audio_oboe.cpp` `OboeAudioInput::stop` and `OboeAudioOutput::stop` take the stream out under
  the lock and stop / close it with the lock released.
- After the restart the IC-7300 USB link gave garbled replies: the app read 14,164,039,564 Hz and shows 14164.039 564,
  CAT orange, every poll times out ("android USB read failed"). The app sent no set-frequency; decodes stayed 40m. Not
  changed: the PC shows whatever Hamlib reads (no range check). Cause of the bad USB reads after the restart unknown;
  Rob to unplug / replug the radio's USB. Tablet's PSK Reporter address is 10.0.2.2 (test address).
- W143 (`build-env/test/lib/hbhalt.py`, HB then Halt 50 rounds, Normal mode: the HB button shows in Normal only) passed
  twice. Regressions `air2.py` and `s27chk.py` runs 60 and 61 (`regress.oboe.log`): air2 52/53 twice, s27chk 26/27
  twice. Both fails are test setup, not the app: B04 expects grid CM87, the emulator's grid is FN03 (the reply
  "GRID FN03" went out); W95 needs `js8cfg_wf_spec_height` above 0, the emulator has none saved (default 0, no spectrum).
- `onair.py` `alltxt()` now reads the newest ALL*.TXT (the app writes `ALL (1).TXT`; every air2 row failed on the old
  path).
- Installed on the tablet 23:55 (app was closed, screen off). Not done: HB then Halt on the air (needs Rob at the radio).

**State at 20:25, 2026-11-06: Typing Box and HB button sideways (uncommitted, not on the tablet or S20 yet)**
- Tablet (SM-X210, callsign VA3OZO is right, Rob), sideways PC layout: the Typing Box was one line and the line above it
  could not be dragged (it moved the line under the lists). `Js8PcSplitters`: the Typing Box is at least two lines
  (`minTypingH`, from the box's line height), and over the Typing Box the line under the lists keeps only the box's
  bottom 10 dp (`mainLine.passTouch`). The tablet's saved sizes grow to two lines on the next start.
- HB button sideways: "HB" or only the seconds, as upright (`Js8MainFragment.renderHbLabel`); the mode button still shows +ACK.
- W140-W142 (`splitchk.py`) passed twice on S22-Fresh. Built 20:22.

**State at 19:40, 2026-11-06: typeahead with a selected call, triple tap (uncommitted, not on the S20 yet)**
- S20 on the air: "30W 30FT VERTICAL" with W3STS selected went out as "VA3OSO: W3STS" then "T VERTICAL" / " FT VERTICAL".
  The app counted the selected call the frames put in front as typed, so typeahead started 6-7 characters late. Fix:
  `JS8EngineService.broadcastTxFrame` sends `EXTRA_TX_FRAME_TYPED_CHARS_SENT` (frames text minus the typed text, counted
  on the first part; `lastTxTyped`), used for typed messages (`Js8ActivityViewModel.onTxFrame`, `MainActivity`).
- `Js8TableView` click: a third quick tap is a single tap (PC); before, a triple tap printed a Band Activity row twice.
- W137-W139 (`build-env/test/lib/tapchk.py`) passed twice on S22-Fresh. Built 19:24.
- **Left for now (Rob, 2026-11-06):** the log name. Since 15:09 on the S20, the app writes every line to `ALL (3).TXT`,
  through installs and restarts. The PC writes to `ALL.TXT`. Android won't let the app reopen an `ALL.TXT` made by an
  earlier install, so the first start after the 1.0.2 fix made one new file. `ALL (1)` and `ALL (2)` are left over
  from before that fix. S22-Fresh the same: one `ALL (1).TXT`. tapchk.py reads the newest ALL*.TXT.
- **Open:** S20 log 17:44 local: Android stopped `JS8EngineService` "due to app idle".

**State at 21:45, 2026-11-05: band beside the callsign, 11m (Rob)**
- Upright header: the band and the mode right of the callsign, "VA3OSO   20m   JS8" (`js8_callsign_band`,
  `js8_callsign_mode`, `Js8MainFragment.renderFrequency`); no band outside the bands, JS8 always. Frequency list and Station > Frequencies defaults: 11m - 27.245 MHz (CB JS8, one
  frequency). Band table: 11m = 26.965-27.405 MHz (not in the PC). ADIF 3.1.6 has no 11m, so 11m QSOs are logged
  without BAND, FREQ only. Checked twice on S22-Fresh (20m, 11m, off-band, list, ADIF) and on SM-X210.

**State at 21:30, 2026-11-05: RTTY decodes removed (Rob)**
- RTTY decodes (fldigi's RTTY viewer, added in 271a4001) taken out again: on SM-X210 a real signal near 2250 Hz
  (170 Hz shift) came out as garbled text and the cause wasn't found. Polarity matches fldigi on USB.
- FT8 decodes still start off. `core/src/engine/engine.cpp` keeps the fix: test sound mixed in with `debug_mix_rx`
  reaches the FT8 monitor (before, it got only the microphone samples). `rttychk.py` now has only W131-W132.
- Tablet (smallest width 600 dp or more), upright: header buttons half their stretched width, centred (`Js8MainFragment.kt`, `fragment_js8_main.xml` id `js8_header_buttons_row`). Checked on SM-X210 and S22-Fresh.

**State at 11:15, 2026-11-05 (read this block first): N55, N22, N23, N44 and Rename written as the PC, regressions on the new build**
- Rob, 11:00: "there is no desicions for me, we do what js8call does". So N55, Rename (empty name turns OK on) and N22 / N23 / N44 follow the PC; audit B items marked [x] with what was not run.
- Built 10:55 and installed on S22-Fresh. W125-W128 (`s812chk.py`, end of file) passed twice: outputs `build-env/test/lib/s812chk.n55.{1,2,3,4,5}.out`. W125 runs sideways (the Configurations menu bar); W127 waits up to 20 s for the red Test CAT (the app gives up after 15 s).
- s27chk measuring run: 27/27 passed; its estimates set at about 1.2 times the END times.
- N52 and N53 also follow the PC (W129, W130 in `s1chk.py`, passed twice). API-sending test rows now run with AUTO on. Committed before them: 09724615 (pushed to fork). Run 11 was stopped for this build.
- Regression passes 1 and 2 on the N52/N53 build: `regress.sh 12` and `13` (11:46-14:13). Every row has 2 passes on this build: air2 53/53 twice, air3 29/29 twice, air1 22/28 twice (the 6 old checks: C03 B08 B10 B11 B17 D01; air2 has the corrected ones), n42chk 5/5 and n48chk 6/6 twice, s1chk W67-W74 runs 12-13, W75-W76 runs 13 and 49, W129-W130 run 13 plus 31-34. s27chk: the rows not listed here passed runs 12 and 13; W79, W81, W91 passed runs 43-44, W103 runs 40-42, W90 runs 47-48.
- Test fixes from these runs: `regress.sh` limits for s1chk (1290 s) and s27chk (2200 s) from the summed row estimates (528 s stopped s1chk in W75). s27chk W90 empties the emulator inbox first (`databases/js8_messages.db*`): each run left an unread message, its sender stays in Callsigns, and past 100 rows the row was out of sight.
- Long runs slow the emulator: rows that read the screen fail (W90, W91 timed out; W103 found no Send button). W103's cause was the test, not the emulator: HB was tapped with under 1 s left in the 10 s slot (**Ready (10s)**, PC `updateTxButtonDisplay` counts to the end of the message), so the heartbeat went before the typed text (run 53). `slot_wait()` in s27chk.py now taps HB 3-5 s into a slot by the emulator's clock (about 1 s behind the PC's); W81 has the same wait. Runs 54 and 55: s27chk 27/27 twice. regress.sh restarts S22-Fresh once per pass, right before s27chk, with `build-env/test/lib/emurestart.ps1` (est 50 s, limit 55 s; measured 41-44 s, once 51 s). It runs `sync` before the kill (a kill without it left empty bytes in ALL.TXT), force-stops a close that takes over 15 s, waits for `sys.boot_completed`, then for `/sdcard/Download` (storage mounts a few seconds later). PowerShell lesson: `-notmatch` on a one-item list filters the list, so a boot wait ended at once; compare a trimmed string with `-ne`. `tap_item` in s27chk.py waits up to 5 s for a menu to open (W99 run 50).
- A Monitor that expires leaves its `tail -F` processes running; stop them (`tail.exe` with `.out` / `.log` in the command line) after the runs.
- Killing the emulator can leave empty bytes at the end of ALL.TXT; the next transmit line joins them, and a row reading from the line count misses it (W129 run 33).
- Radio last: N44 on a Bluetooth serial rig; N22 Test PTT turning on after a green Test CAT.
- `ui9.py` M27 now expects Both in the Input channel list (N23). `wham2.py` uses the network rig, removed 2026-11-03: it can't run.

**State at 10:15, 2026-11-05 (older): sections 8-12 done, regression passes under way**
- W105-W124 have 2 passes each; rows are in `TEST-CHECKLIST.md` after W104, items marked [x] in `AUDIT-3.0.3-B.md`, section 14 downsides added. Outputs `build-env/test/lib/s812chk.{0,1,2,2b,2c,2d,2e,3}.out`.
- W120 runs with SWL on: the app keeps the Station window open while the grid is empty (`Js8SettingsFragment.kt` 323, 464, a recorded decision); SWL lets it go and stops only sending.
- **Row timers:** `build-env/test/lib/parts.py` `part(name, est, ids, res, mark)`: each row, probe and restart its estimate and a limit 10% over, enforced in the script (FAIL "timed out", run goes on). `T.expect` / `T.silent` (`onair.py`) and `fresh` (`onair2.py`) are timed inside; `s812chk`, `n42chk`, `n48chk`, `s1chk`, `s27chk` wrap each `if want(...)` row. `PARTS_SCALE=3` triples the limits for a measuring run.
- **Estimates for n42chk, n48chk, s1chk, s27chk were guessed from the waits in each row and were wrong** (helpers wait too): W59-W63 and W67-W75 timed out. Measuring run `measure.sh 10 ...` (output `measure.10.log`, `<script>.10.out`, END lines) sets them; then put the measured times in the `with part(...)` lines.
- **N30 changed the ALL.TXT transmit lines to one frame per line; the regression scripts read one line.** Fixed: `onair.tx_joined` (frames joined two ways: no space, and one space), used by `T.tx`, `sent()` in n42chk/n48chk/s27chk, s1chk W70, air1/air2 MSG ID; `T.expect` waits 15 s longer; air2 D09 pattern takes "K4NMA >"; air3 F01-F13 read the whole STATUS reply; air3 G03 retired (the PC writes no ALL.TXT line on a frequency change, N31; checklist row noted).
- Regression pass 1 (run 10) so far: air2 51/53 (B10, D09 test script, fixed since: rerun), air3 23/30 (F rows and G03, fixed since: rerun), air1 22/28 (the same 6 old fails as since 2026-11-01).
- **N55 new (audit B section 11), waits for Rob:** the app's text of a directed frame is "VE3TST: K4NMA >"; the PC's "VE3TST: K4NMA> " (`js8_engine_jni.cpp` 336-340, 467-487 against PC `DecodedText.cpp` tryUnpackDirected).
- **N44, N23, N22 not written, side effects told to Rob first:** N44 a Bluetooth rig with a forced DTR / RTS line or PTT Method DTR / RTS on the CAT port won't open; N23 Mono greyed on a phone mic that lists 1 and 2 channels (Mono is the default); N22 Test PTT greyed until Test CAT is green.
- Stopping a run: TaskStop stops only the bash wrapper; `regress.sh` went on to the next script and two scripts ran on the emulator at once (stray replies). Kill the python, `timeout` and `bash regress.sh` processes and check none are left.
- An air2 run of one or two rows still runs the script's injections and restarts between rows (only rows are skipped).

**State at 08:40, 2026-11-05 (older): sections 8-12 with N54, code done, testing**
- Test script `build-env/test/lib/s812chk.py` (W105-W123); unit tests `PskReporterClientTest.kt` (W124) passed twice in Docker. Draft rows: scratchpad `s812rows.md`; draft audit notes: scratchpad `audit_s812.md` (session 40149c7c). Copy both into `TEST-CHECKLIST.md` (after W104) and `AUDIT-3.0.3-B.md` once every row has 2 passes.
- Passes so far: run 1 (`s812chk.1.out`) 12 rows: W106 W107 W109 W110 W118 W114 W116 W123 W115 W108 W113 W121. Run 0 (single rows, `s812chk.0.out`): W105 W111 W112. Run 2 (`s812chk.2.out`, `s812chk.2b.out`): W122 W106 W107 W109 W110 W118 W114 W116 W117 W123 W115.
- **Before any more runs:** give every row in `s812chk.py` its own estimate and a limit 10% over, enforced in the script (past it: FAIL "timed out", go on to the next row). Check the watcher emits a line before trusting it. Memory note `rob-approved-change-first.md` rule 7.
- Still needed for 2 passes: W105 W108 W113 W111 W112 W119 W120 W121 (run 2), then W122 W117 W119 W120 once more (run 3). Then regressions twice (air2, air3, air1, n42chk, n48chk, s1chk, s27chk), then N44, N23, N22.
- Script fixes this session: the PC clock is 44 s ahead of the emulator clock, so W111 and W120 use `dev_clock()`; W112 opens the **Erase ALL.TXT** box before the frame plays and taps **Yes** right after it goes in; W105 clears Call Activity first (**Control > Clear Activity... > Clear Call Activity**).
- Rotation after an emulator restart: the home screen locks the screen upright (`SCREEN_ORIENTATION_NOSENSOR`), so `rotate('P')` does nothing until the app is open. Open the app (`fresh(**UP)`) first, then `rotate('P')`: checked 2026-11-05, 2340x1080. Start the emulator from PowerShell `Start-Process`; the Git Bash one froze, then died.
- Draft files full path: `C:\Users\Robert\AppData\Local\Temp\claude\C--Users-Robert--claude-spares-spare-xtlgOf\40149c7c-b565-498e-a8bd-741dd9b66513\scratchpad\` (`s812rows.md`, `audit_s812.md`).
- (Superseded 11:00: Rename now lets an empty name through, as the PC.)
- Stopping a background task stops only its `timeout` wrapper; also stop the `python s812chk.py` process.

**State at 05:20, 2026-11-05 (older):**
- **Plan:** unchanged, see the first line of the 20:25 block below. Done: section 1, then sections 2-7. Next: sections 8-12 with N54, then the phone and radio items (N44, N23, N22). Nothing committed; commit only when Rob says, to `fork` only.
- **Section 1 done (2026-11-04):** N51 (decodeReceiver, monitorReceiver and idleReceiver run from `onCreate` to `onDestroy`, `MainActivity.kt`), HEARING? and QUERY CALL read Call Activity, a relay to my group is ACKed and not forwarded, the timed heartbeat waits for an empty Typing Box, N1-N4. Files: `MainActivity.kt`, `service/JS8EngineService.kt`, `ui/TransmitViewModel.kt` (the queue takes the first message that may go). W67-W76 (`build-env/test/lib/s1chk.py`) passed twice. W76 needs `fakespot.py` running on the PC.
- **Sections 2-7 done (2026-11-05):** every open item is [x] in `AUDIT-3.0.3-B.md` with its test. W77-W104 (`build-env/test/lib/s27chk.py`) passed twice (passes 1 and 3 all 28; pass 2 failed W90 on the test script, fixed, then W90 passed 3 times). Main files: `js8ui/Js8MainFragment.kt` (menus, Control and View menu order, columns, status label, header callsign, idle timeout), `js8ui/Js8TableView.kt` (★ column, Show Columns menus), `js8ui/Js8Meters.kt` (0-100 scale, red on the loudest sample), `js8ui/Js8Activity.kt` (blocked offsets), `js8ui/Js8Macros.kt` (`<MYHB>`), `js8ui/Js8Configurations.kt` (clone names), `js8ui/Js8SettingsSchema.kt` and `api/Js8ApiCommands.kt` (heartbeat 30 min), `js8ui/Js8ActivityViewModel.kt` (band change empties the Typing Box, **Send** greyed while a heartbeat waits), `js8ui/Js8InboxFragment.kt` (inbox title), `ui/MonitorViewModel.kt` (CAT orange while the rig opens), `ui/WaterfallRenderer.kt` and `res/values/js8_colors.xml` (colours), new `res/drawable/js8_shape_orange.xml` and `js8_status_black.xml`.
- **App bug found by W94 and fixed:** a directed message from a blocked station returned before its offset was kept (`Js8Activity.kt`), so its later frames still showed.
- **Read only, not run:** the meter's red on the loudest sample; the CQ sub-menu of the **Control** menu; the service's heartbeat default 30 (`JS8EngineService.kt` 3132).
- **N54 found and open** (audit B section 1): INFO? and STATUS? with text that fills in empty. Goes with sections 8-12.
- **N52 and N53 wait for Rob** (audit B section 1): a relay whose text starts with "@" is dropped; TX.SEND_MESSAGE sends with AUTO off.
- **Downsides added to audit B section 14:** the **Show Message Inbox...** box is titled "Message Inbox" and no longer names the call; **Set Focus...** on a phone only brings three of its areas into view (Message Reply Area also opens the keyboard); N16 rows added from a stored message have no Time Delta or speed.
- **Regression, runs 6 and 7 (03:09-04:57):** `air2.py` 53/53 and `air3.py` 30/30 both runs; `n42chk.py` 5/5 and `n48chk.py` 6/6 both runs; `air1.py` 22/28 both runs, the same 6 old checks as since 2026-11-01 (C03, B08, B10, B11, B17, D01). `s1chk.py` 8/10 both runs: W68 and W69 failed because the Call Activity menu, taller with the N5 lines, runs past the screen and **Remove This Station** was below it. `s1chk.py` now scrolls the menu (`tap_menu`); W68 and W69 passed twice (runs 8 and 9), and the scroll was checked once from the lowest row.
- **Test notes (2026-11-05):**
  - A swipe that starts near the top edge pulls down the quick settings panel; near the bottom edge it is the Home gesture. Keep menu swipes 250 px clear of the bottom.
  - A swipe in a sliver of a list becomes a press and hold and opens a menu.
  - With a menu open, the uiautomator dump holds only the menu window (no main screen nodes); read the screen size from `wm size`.
  - Call names from `c()` repeat across runs (`T.n` is time-based); an old run can leave a message from the same call.
  - Upright, Call Activity cells right of the visible width are off screen; read them with the API (RX.GET_CALL_ACTIVITY, RX.GET_CALL_SELECTED).
  - In Git Bash, adb needs its full path `/c/Users/Robert/AppData/Local/Android/Sdk/platform-tools/adb.exe` and `export MSYS_NO_PATHCONV=1`.
  - Restart the emulator after long runs (slow frames, ANRs).

**State at 20:25, 2026-11-04 (older):**
- **Plan (Rob, 2026-11-04 "id like to fix all items", "99 will be fine"):** fix every open item in `AUDIT-3.0.3-B.md` to match the PC, except the @APRSIS checksum and N36, kept as they are (audit section 13). N44: report a failure, Android can't set DTR / RTS on Bluetooth. Heartbeat default goes to 30 minutes, as the PC. Order: section 1, then 2-7, then 8-12, phone and radio items last (N44, N23, N22). Each batch built, tested twice on S22-Fresh, recorded before the next.
- **N45-N48 fixed (Rob, 2026-11-04 "N45-N48 next"):** `core/src/protocol/varicode.cpp` uses the PC directed pattern (N45) and compound pattern (N46, start of the line only, SNR number read in code), and the PC callsign search for the selected-call check (N47, `parse_callsigns`). `JS8EngineService.directedActivity` writes free text to a call and holds every command but "?", CQ and heartbeats until the last frame (N48). W61-W66 (`n48chk.py`) passed twice. Reruns twice: `n42chk.py`, `air2.py` (53 rows) and `air3.py` (30) all passed; `air1.py` failed C03, B08, B10, B11, B17 and D01 both times, the same as its 2026-11-01 run (old checks; `air2.py` has the corrected ones). Not committed.
- Found while fixing N48, now audit items N49 and N50 (section 11, not changed): a relay in DIRECTED.TXT reads "K1ABC > TEXT", the PC writes "K1ABC> TEXT". An unfinished buffered message is written 60 s after its first frame, checked only when the next decode arrives; the PC closes it 60 s after its latest frame, drops it at 90 s if no text frame came, and checks once a period.
- **N42 fixed (Rob, 2026-11-04 "Start with N42"):** the PC Typing Box rule (upper case; newline, 0x10, 0x1A, 32-127 only) is `JS8Engine.normalizeText`, used by the Typing Box (`Js8MainFragment` pcTextFilter), the three frame-builder entries in `JS8Engine.kt` and `updateLastTxMessage`. W56-W60 (`n42chk.py`), `air5.py` (20 rows) and `ui6.py` E36 passed twice on S22-Fresh. `air5.py`'s own E36 check is the old one and always fails; `ui6.py` has the corrected one. Not committed.
- Seen, not changed: a heartbeat or reply shown in the Typing Box while it is sent can lose a space between its parts ("N42 MW CHECK" showed as "N42MW CHECK"; `broadcastTxFrame` joins the frame texts with ""). The Message Window showed it right.
- `AUDIT-3.0.3-B.md` is done: 167 items match, 64 differ after the N45-N48 fixes and N49-N50 (N1-N50 new in audit B, 20 carried from audit A). All 7 not-compared areas are compared. Every audit A item in sections 5, 8, 9 and 10 was matched to an audit B item. Nothing committed.
- **Worst finding, N42 (section 5), now fixed:** a pasted °, a tab, or a word starting with an accented letter made the engine's frame builder loop for ever (`core/src/protocol/varicode.cpp` 1374, 1418-1422, 1474-1477).
- Other new on-air items: N45-N47 (section 1, frame building) and N48 (section 11, DIRECTED.TXT and RX.DIRECTED), all fixed. N44 (section 8): DTR / RTS on a Bluetooth serial port do nothing and report success.
- Two API lines in this file are out of date ("The API's grid / info / status" and "Differences from the PC: no autoreply confirmation"); see audit B section 15.
- **Found 2026-11-04, not in the audit yet, not changed:** with the screen off the app sends no replies, and Call Activity, Band Activity and the Message Window stop updating. `MainActivity.kt` registers its five receivers (decodeReceiver, monitorReceiver, hopReceiver, confirmReceiver, idleReceiver) in `onStart` (381-416) and unregisters them in `onStop` (422-434). Replies go out through decodeReceiver: the service's `queueAutoReply` sends ACTION_QUEUE_TX (`JS8EngineService.kt` 3554, 3652-3669), and `MainActivity.kt` 64-71 queues it. Test: `build-env/test/lib/screenoff.py`; screen on, the SNR? query was answered ("... K4SCA SNR -08"); screen off, no answer in 40 s. Proposed to Rob as N51: keep the receivers on from `onCreate` to `onDestroy`; side effect, more battery use with the screen off. Rob has not decided. It comes before the rest of section 1, because HEARING?, N1 and N2 depend on that queue and on Call Activity.
- **Section 1 design note (not written):** HEARING? and QUERY CALL read the on-screen Call Activity (`Js8Activity.callActivity`, `Js8Activity.kt` 39-63) through a MainActivity hook, read on the main thread (QUERY CALL runs inside a coroutine, `JS8EngineService.kt` 4296). Today they read the service's own `heardCallsigns` (`JS8EngineService.kt` 196, 5165-5199; uses at 4296, 4419, 5037).
- **Next:** Rob's answer on N51, then section 1 in this order: HEARING? / QUERY CALL, relay to my @GROUP (ACK or answer, not forwarded, pCA 410, 424), timed HB waits for an empty Typing Box (mw 4450, 6625-6628), N1, N2, N3, N4. No section 1 code is changed yet. Fixes are made and tested on the PC first, then the phone and radio tests, then the first GitHub release.

**The plan the audit followed (2026-11-04, before it started):**

- **Output:** a new file `AUDIT-3.0.3-B.md`. Leave `AUDIT-3.0.3.md` (2026-10-31, commit `329260bc`) as it is.
- **Sections:** the old file's 14 sections, in its order: 1 decoding and on-air behaviour, 2 bugs in existing features, 3 wrong defaults, 4 macros, 5 main window and menus, 6 Call Activity and Band Activity, 7 waterfall, 8 rig control, 9 audio, 10 settings window, 11 logging, 12 API and spotting, 13 not gaps, 14 downsides of matching the PC.
- **Old items:** re-check all 176 [x] items in `AUDIT-3.0.3.md` against today's code (commit `a38c4077` or later). Many were ticked from background checks and never read one by one.
- **New areas:** the old file's 7 "Not compared" items: bit-level pack_directed / pack_callsign against `Varicode.cpp`; PSK Reporter packet bytes; frame order (heartbeat, compound, directed) against core `varicode.cpp` 1409; Typing Box filter for pasted or hardware-keyboard text; header grid with use_dynamic_grid (`mw` 2765); Set Filter Width menu values against `WideGraph.cpp` 156; Bluetooth serial paths.
- **Rule:** every item is read in both sources by the main session, with the PC file and line and the app file and line. Agents may list candidates; nothing goes in the file on an agent's word alone.
- **No timers:** the audit is not a test, so no job table, estimates or limits (Rob, 2026-11-04: "there are only time limits on tests").
- **JS8Call 3.0.3 source on this PC** (git checkout, tag `v3.0.3`, commit `4c592bd`):
  `C:\Users\Robert\AppData\Local\Temp\claude\E--new-w3bguru-websites-easy-js8\e0f3f7cc-5c4b-456d-a816-63b6a2c8c4e0\scratchpad\pc303\`
  Main files: `JS8_UI/mainwindow.cpp`, `JS8_Mainwindow/UI_Constructor.cpp`, `JS8_Mainwindow/processCommandActivity.cpp`, `JS8_Mainwindow/processDecodeEvent.cpp`, `JS8_Mainwindow/processBufferedActivity.cpp`, `JS8_Mainwindow/buildQueryMenu.cpp`, `JS8_Mainwindow/dataSink.cpp`, `JS8_Main/CPlotter.cpp`, `JS8_UI/Configuration.cpp`.
  **Risk:** this is a temporary folder and can be deleted. If it is gone, check out tag `v3.0.3` of JS8Call-improved again.
- **App source:** `android/app/src/main/java/com/js8call/example/`. Largest files: `service/JS8EngineService.kt` (6,131 lines), `js8ui/Js8MainFragment.kt` (2,866), `js8ui/Js8SettingsFragment.kt` (1,953), `api/Js8Api.kt` (817), `ui/WaterfallRenderer.kt` (667), `js8ui/Js8SettingsSchema.kt` (595), `network/PskReporterClient.kt` (524).
- **After the audit:** the phone and radio tests (W53 multicast over Wi-Fi is retried on the phone), then the first GitHub release.

## Earlier state (2026-11-03)

**State at 09:05, 2026-11-04:** W46 (`aprsblk.py`) and M05N1 / M05N3 (`gpsnet.py`, Acquire GPS Wi-Fi / cell through test providers) passed twice. `tlink.py` play-thread exit error fixed (sounddevice stopped the stream at exit; the thread now ends first). W47 (`cumchk.py`, Cumulative against JS8Call): two app fixes in `WaterfallRenderer.kt` to follow JS8Call: the Cumulative divisor (dataSink `m_ihsym`) is no longer reset each cycle (it wraps at a cycle's spectra and restarts with the minute, so the line moves like the PC's), and every spectrum line is reduced by RDP, epsilon 2 PC px (`RDP.cpp`). Then passed twice, read at the same second of the minute; the app sits 1.6-3.3 dB above JS8Call, which Rob says doesn't matter. App grid lines are #444444, JS8Call's #808080 (seen, not changed). W48 / W49 (`hsplit.py`): split Rig and Fake It through the built-in Hamlib model 2 against `rigctld.exe` passed twice (10:22). The four PC steps listed after W46 are done.
- **Rob, 2026-11-04:** Android 7 is dropped (no Android 7 emulator tests). README status line updated (1,045 checks). Next: a new full audit against JS8Call 3.0.3 in `AUDIT-3.0.3-B.md`.
- **Not-tested notes checked (2026-11-04, 10:50):** of the 26 "not tested / not looked at" lines below, 19 were covered later by checklist rows that passed twice; the radio / real-phone ones wait for the phone. New: W50 / W51 Back-then-open is a new start (passed), W52 multicast out of eth0 (passed), W55 Audio sideways (passed). **Open:** W53 multicast out of wlan0 never arrives (retry on the phone). **Fixed:** W54 Station > Radio sideways: Rig Options was squeezed into row 1 with a rig picked; fixed 11:30, Rig Options now always has its own row and PTT Port: sits under PTT Method (passed twice, PC and FT8Call, IC-7300 and Rig None). Not doable on the PC: "a real API program" (none named; JTAlert is not part of this project, Rob 2026-11-04).

**State at 00:00, 2026-11-04 (read this block first; it replaces "That leaves no PC work" in the block below):**
- Not committed: the colour sample fix in `Js8SettingsFragment.kt` (CRLF), checklist rows W38-W45, `zoomchk.py`, `darkchk.py`, `uicolchk.py`, `apichk.py`, `spotblk.py`, `aprsblk.py`. Commit only when Rob says, to `fork` only.
- W38-W45 passed twice. W45 (`spotblk.py`): VE3TST on the spot list reached neither PSK Reporter nor JS8NET; with the list empty it reached both.
- **W46 needs two clean runs:** `aprsblk.py 1` and `aprsblk.py 2`, about 10 min, then add its row after W45. Run 1 showed the app working (blocked: not sent; open: `K4BRC>APJ8CL,qAS,VE3TST:=4432.50N/08100.00WG#JS8 10.131500MHz -05dB`) but counted as failed because the login check wanted `user VE3TST`; the app logs in as `user APJ8CL` and the check is fixed. Waits: APRS-IS sends once a minute and 26% of the time skips one more minute; JS8NET (SpotClient) sends once a minute.
- **PC steps left after W46:** 5. **Acquire GPS** from a network location (`cmd location providers add-test-provider network`, `set-test-provider-location`), est 20 min. 6. `tlink2.py` "Exception in thread Thread-6 (play)" script fault, est 15 min. 7. **Cumulative** level against JS8Call on the PC, est 30 min. 8. Split through the built-in Hamlib against `rigctld.exe` (Rob starts it), est 30 min.
- **Rig tests after the network removal:** use `rig_type=hamlib_usb`, `rig_hamlib_model=2` (Hamlib NET rigctl; hidden from the list but still runs through `openHamlibNetwork`), `rigctld_host=10.0.2.2`, port 4532. This corrects the "can no longer be tested on the PC" side effect in the block below.
- **Waiting on Rob:** the Android 7 emulator image download; the full audit before the phone: the not-tested notes only, a new full comparison with JS8Call 3.0.3 (like `AUDIT-3.0.3.md`), or both.
- **Emulator restart that works** (Git Bash, run in the background, then poll `getprop sys.boot_completed`; the PowerShell `Start-Process` after `emu kill` failed):
  `"/c/Users/Robert/AppData/Local/Android/Sdk/emulator/emulator.exe" -avd S22-Fresh -no-snapshot -port 5600 -cores 8 -memory 4096 -gpu host`

**State at 19:00, 2026-11-03 (read this block first):**
- Pushed to fork/easy-js8 (2026-11-03): 65fbdd5e, b704edfb, 52bcb0f0 (README). Not committed: `TEST-CHECKLIST.md`, `HANDOFF.md` and `TEST-PLAN.md` (W19 passed), `build-env/test/lib/wham2.py`.
- README Status line out of date: says "1,006 passed, 1 not run yet". Proposed: "...36 hours of test runs; none failed." Waiting on Rob.
- GitHub default branch stays master until Rob says ready (front page still shows the JS8Android README).
- **Real-Hamlib checks W20-W33 done (2026-11-03, 19:53):** all 14 passed twice against `rigctld.exe -m 1 -t 4532`, which Rob starts: `C:\Users\Robert\AppData\Local\Temp\claude\E--new-w3bguru-websites-easy-js8\f8df57d0-2324-45f1-b508-d9d9199b79c9\scratchpad\hamlib\hamlib-w64-4.7.2\bin\rigctld.exe`. Checklist now 1,021 rows, all passed twice or N/A, 0 Failed. Result files `wham2.1/2.json` (W20-W30), `wham2.11/12.json` (W26 rerun), `wham2.21/22.json` (W31-W33).
  - W26 Fake It failure was the script: the app sends PTT off, then the dial back (`JS8EngineService.kt` 3847-3848); the script read PTT, then the dial 0.3 s later. Now PTT, dial, PTT go in one packet (`rcs`), keyed = both PTT reads on.
  - W33 script tapped `Retry`; the button text is `RETRY` (tapk matches exactly). Fixed.
  - Rob's close / wait a minute / start takes about 4 minutes; give W31 runs 8 min.
- **Four screen faults fixed (2026-11-03, 20:30 build, uncommitted), W34-W37 passed twice (`fixchk.py`):** Station > UI colour buttons grow taller when the label wraps (min 28 dp; Secondary Highlight Background showed half its second line); `Js8TableView.measureContents` measures bold rows in bold (Inbox Date cut off on unread rows); `Js8SettingsFragment.render(keepScroll)` keeps the scroll position when a ticked box redraws the page (AUTO, HB, PTT Method, Handshake, Automatically switch bands ...); sideways packed pages lose the extra 14 dp above a stacked box (Audio's Remember power settings by band was cut off on opening; the page still scrolls 33 dp of empty space).
- **Clock drift question settled (2026-11-03):** since 10:14 every script starts with drift 0 (`onair2.py` BASE). The 26 real-audio rows last run before then were rerun twice at drift 0 and passed: T01-T18 (`tlink.py`), E31, Q07, E18, G11, J13U, O16, S01, S02. Q07's real check is `air13.py` `real_spot`; `air12.py`'s Q07 injects a decode and can never spot. Checklist 1,025 rows, 0 Failed.
- S22-Fresh's Android system died at 21:05 (DeadSystemException; also 12:31), taking the app and the screen reader with it; restarted 21:20. JS8Call (ELINK) was found closed after `tlink.py` run 2 hit its limit; restarted 21:22.
- The proposed `@Synchronized` fix on `RigCtlClient.sendCommand` was wrong: it has had `@Synchronized` since JS8Android's first rigctld commit (04814bfa), so no reply can be read by the wrong thread. The one W25 split failure (18:42) has no known cause; W25 passed in every run since.
- Later, needs a radio: the app's built-in Hamlib (USB).
- Still open on the PC: Log QSO page **Message Window** box (Rob's answer), four small screen faults, About page **Features** list, first GitHub release with `version.txt`.
- **Rob, 2026-11-03, later:** Log QSO **Message Window** box: leave it for now. About **Features** list: forget it for now (the earlier question was never written down). First GitHub release: only after the phone and radio tests, not before. That leaves no PC work; next is the phone.
- **Network rig choices removed (Rob, 2026-11-03: "zero reason to include them"):** Station > Radio > **Rig** no longer lists **Hamlib NET rigctl / FLRig (network)**, **DX Lab Suite Commander**, **Ham Radio Deluxe**, or Hamlib's own **FLRig FLRig** and **Hamlib NET rigctl** (filtered by label in `Js8SettingsSchema.rigChoices`). `DxLabCommanderClient.kt`, `HrdClient.kt` and `JS8EngineService.initializeNetworkRigControl` deleted; a saved `rig_type` of `network` shows as None and starts no rig. `RigCtlClient.kt` and the service's other `"network"` branches are left in, unused. Checklist P01-P03 N/A. **Side effect:** rig control (dial, PTT, split, Test CAT) can no longer be tested on the PC; `wham.py`, `wham2.py`, `air10/11/13/14.py`, `srv.py`, `ui9.py`, `wui.py` set `rig_type='network'` and won't work. Checked on S22-Fresh: the list shows None, QMX, truSDX, UV-Pro, RTS PTT, then Hamlib models; searches for flrig, rigctl, commander, deluxe find nothing; 7300 finds the IC-7300.
- At 19:00 `rigctld.exe` was running and S22-Fresh was fine (restarted 16:24).

1. **First:** read the two rules at the top of `TEST-PLAN.md`: PC first (phone and radio absolutely last), and every test runs with updates and timers.
2. **Steps 1 to 17 are done** (2026-11-03, 16:51; W19 at 18:16); see "Test pass state (2026-11-03)". Left on the PC: the Log page **Message Window** box question, the small faults, the first GitHub release (see "Not done yet" and "Audit work state"). Then the phone and radio.
3. **W19 (real Hamlib) passed twice (2026-11-03, 18:16):** Hamlib 4.7.2 unzipped to `C:\Users\Robert\AppData\Local\Temp\claude\E--new-w3bguru-websites-easy-js8\f8df57d0-2324-45f1-b508-d9d9199b79c9\scratchpad\hamlib\hamlib-w64-4.7.2\` (zip SHA256 matched Hamlib's SHA256SUM file). This session may not start `rigctld.exe`, so Rob starts it: `rigctld.exe -m 1 -t 4532` in its `bin` folder. The app read the dial, set it, and keyed and released PTT through it. Script `build-env/test/lib/wham.py`.
4. **Running on the PC:** JS8Call with `--rig-name ELINK` (test profile, MyCall K4PCT, HB and ACK on); `fakes.py`, `fakeaprs.py`, `fakepsk.py`, `fakespot.py`.
5. **Emulator:** S22-Fresh, restarted 16:24 with `-cores 8 -memory 4096 -gpu host`. Test values are left as the last test set them.
6. **Committed and pushed to `fork` (2026-11-03, 65fbdd5e and the commit after it):** the clock drift display (point 9), the app fixes in "Test pass state (2026-11-03)", checklist section W, the `TEST-PLAN.md` changes, `tlink2.py`, `wlink.py`, `wui.py`, `wside.py`, `wham.py`, `side.py`, `side16.sh`, `need.py`, `markjson.py` and the test script changes. Not committed: test result files (`.json`, `.out`), logs, `shots`, the screen recording. (The Reset Frame Sizes fix is d113e7ef.)
7. **JS8Call heartbeat script:** the "Exception in thread Thread-6 (play)" line `tlink2.py` prints when it closes is not looked into.
8. **Talking to Rob:** name tests by what they check, never by checklist codes (W01, H28 ...).
9. **Clock drift display (done 2026-11-03, Rob):** the drift no longer goes in the clock box (it wrapped and was cut off in Upright, PC and Pages). Upright, PC, Pages: small grey text (12 dp, #888888) right of the callsign, an invisible copy on the left keeps the callsign centred (`js8_call_clock_block.xml`). FT8Call: its own line under the time, 9 dp grey (`js8_call_clock_block_ft8call.xml`). Hidden at 0. Code: `Js8MainFragment.kt` clock tick (`clockDrift`, `clockDriftPad`). Checked in screenshots in all four layouts, with the drift on and at 0, and FT8Call with Next Beacon showing.
10. **Open question about earlier results:** the tests ran for hours with the clock drift at +3530 ms, later +5897 ms (pref `time_drift_ms`), left by the drift tests; no script set it back to 0. Not known yet which passed tests ran with drift on, or whether it changed their results. Every test script should set the drift to 0 at the start.
11. **Emulator now:** drift +5897 ms (left on so Rob could see it), speed JS8 Fast, HB on, HB timer off, FT8Call layout, sideways.

Read this first, then `LAYOUT.md` (the layout spec and the PC values it copies; updated for
this session too).

**Latest state:** see "Test pass state (2026-11-03)".

**Fourth session (2026-10-20) worked on sideways, mostly PC mode** (see "Sideways, fourth session").
**Fifth session (2026-10-20):** Waterfall Controls → **Timing** and **Display** tabs built (see
"Timing tab", "Display tab"), engine waterfall detail fixed ("Engine spectrum detail").
**Sixth session:** Settings window 12 dp text, narrower boxes; sideways Station and Settings without tabs, two columns (see "Settings window sizes").
**Seventh session (2026-10-20):** the PC's API, WSJT-X, N3FJP and N1MM (Station > Reporting), see "API and logging";
then LOG (Log QSO page), the mailbox (messages held for other stations) and Export Options, see "LOG, mailbox, export";
then the HB button, see "HB button".
**Eighth session (2026-10-20):** new sideways layout **FT8Call** (Station > Layout > Sideways layout:
PC / Swipe / FT8Call), PC mode restyled to look like FT8Call v0.4.2, see LAYOUT.md "FT8Call layout".
Tested on S22: header, buttons with HB, CQ rows, status bar. Not tested: Next Beacon countdown
(HB timer not started), the drag spots and zoom in this layout, phone light mode.
Then (2026-10-21): Sideways layout moved from Station > Phone to UI, then to its own Station > Layout page
(listed only sideways, after Audio; upright list not looked at);
sideways Station page names moved into the top row beside ← Back, centred on the screen. Checked on
S22 sideways: page list, UI, Phone, About. Upright Station not looked at (code path unchanged).
Station > Radio sideways: Rig | PTT Method | Mode | Split Operation, then Transmit Audio Source |
Advanced (with a rig picked the first row is Rig | CAT Control | PTT Method | Mode, not looked at; with a rig picked, CAT Control joins row 1), boxes sized to what they
hold, same height across each row (see LAYOUT.md). Checked with Rig None and Hamlib NET (then Cancel).
Station > Audio sideways packed the same way (see LAYOUT.md); checked in Swipe's Station screen only
(scrolls a little there; PC / FT8Call mode not looked at). Rob has not said whether other Station pages should get the same.
**Next:** see "Not done yet". Committed: fourth session 7717b9d8, Timing tab
71a831f2, Display first part 7d421c12, Display bigger group 1b4c3056, engine waterfall detail d265512c.

## What this is

Android app copying the **JS8Call 3.0.3 desktop window** as closely as possible.
Fork of JS8Android (github.com/JS8Call-improved/Android-port, GPLv3): its engine (decoder,
transmit, audio, rig control) is kept, its screens are replaced.

- App name **Easy JS8**, app ID `com.easyjs8.app` (installs next to JS8Android).
  Code package is still `com.js8call.example`; new screens are in `js8ui/`.
- Test phone: Samsung Galaxy S22 (about 360 dp wide upright). Not yet run on the real phone or a radio.
- Git: branch **`easy-js8`**, pushed to Rob's fork **https://github.com/RobBobbins/Easy-JS8**
  (remote `fork`, public). `origin` is upstream JS8Call-improved/Android-port — never push there.
  Commit and push to `fork` only when Rob says so.

## Decided with Rob

- **Upright** = always Vertical mode (one scrolling page, no pinch zoom). Section order:
  Header · Band Activity | Call Activity side by side · Message Window · Typing Box ·
  Buttons (two rows of five) · Status Bar · Waterfall · Waterfall Controls · Map · Inbox.
- **Upright header** (changed this session): callsign over the UTC clock, then
  RX · TX · **Settings**, then SPOT · LOG · TUNE. No frequency display, no ▲▼, no Offset slider,
  no ⋮ (all moved to the Settings window). Waterfall Controls → Control has no Offset box upright.
- **Sideways** = setting **Sideways layout**: **PC** (exact PC window, pinch zoom, drag) or
  **Swipe** (5 screens + bottom tabs). **Sideways was not touched this session** ("one thing at a
  time"): it still has the frequency block, slider, ⋮ / menu bar and the Menu page.
- Lists: tap a column header sorts it, press-and-hold picks columns, sideways scroll; default
  columns = PC defaults.
- Fonts: Selawik (for Segoe UI) and Cascadia Mono (for Consolas), OFL licenses in `fonts-licenses/`.
- Frame colors follow the phone's dark mode. Copy target version: 3.0.3.
- General rule from Rob: **"We do what JS8Call would do"**, unless he says otherwise.

### Two windows (this session)

Both are `js8ui/Js8SettingsFragment.kt`, argument `window` = `station` | `settings`
(nav destinations `navigation_js8_station`, `navigation_js8_settings`). Sections are in
`Js8SettingsSchema.stationSections()` / `settingsSections()`. Each window keeps its own unsaved
values (ViewModel keyed by window).

- **Settings** (header **Settings** button, where the PC has NORMAL+MULTI+AUTO+CONF):
  operating settings. Top line: **← Back** (works like Cancel) at the left, **gear** at the right
  (opens Station straight away). Bottom: **Save** / **Cancel**. Sections:
  - Operation (the rest of the PC Mode menu, PC defaults):
    **Enable Simultaneous Decoding of All Speeds (MULTI)** `js8cfg_multi` (on: decode Normal, Fast,
    40, Slow; off: only the Speed), **Enable Autoreply (AUTO)** = live `autoreply_enabled`,
    **Enable Heartbeat Networking (HB)** `js8cfg_hb` (off: no timed heartbeats even with an interval),
    **Enable Heartbeat Acknowledgments (ACK)** `js8cfg_hb_ack` (greyed unless AUTO and HB; heartbeats
    answered only with all three). Station's **Turn autoreply on at startup** is now
    `js8cfg_autoreply_startup` and sets AUTO when the app starts (needs callsign and grid).
  - Mode → **Speed**: JS8 Normal, Fast, 40, 60 (greyed: engine can't send it), Slow → engine `tx_submode` (Int)
  - Frequency → **Frequency:** band list (QMX: only its band profile) + **Custom frequency (MHz):** → `last_frequency`
  - Offset → **Offset:** 0–5000 Hz → `js8cfg_tx_offset` (kept between starts; waterfall taps write it too)
  - View → **Show Band Heartbeats and ACKs**, **Clear Band / Call / RX / All Activity** buttons (act at once, show a short toast)
- **Station** (Settings gear; also the startup check and Saved → Edit Saved Messages…): the PC's
  File → Settings window. Upright: **← Back** at the top, opens on a **list of pages**
  (General, Radio, Audio, Reporting, Frequencies, Saved Messages, Notifications, UI, Diagnostics,
  Phone); tap one to see only it; ← Back / phone back returns to the list; ← Back on the list = Cancel.
  Bottom: **OK** / **Cancel** (PC's). Sideways: no tabs since the sixth session (see "Settings window sizes").
  PC-only settings hidden (Save Directory, PTT command,
  app stylesheet/font, check for updates).
- The ⋮ Menu page is gone upright. Its useful items went to Settings; the three JS8Android
  screens and About were dropped (still reachable sideways via the Menu page).

### Callsign, grid, SWL (this session)

- Station → Station Details: **My Callsign:**, **SWL (Listening only)**, **My Maidenhead Grid Locator:**,
  row **Acquire GPS · (grid found) · Set** (GPS only, no Wi-Fi/cell; first fix or "No position"
  after 2 min; 8-character grid; Set copies it into the grid box).
- Grid box: up to 12 characters, PC rules (4/6/8/10/12, pairs). Callsign: JS8's rule
  (`js8ui/Js8Callsign.kt`, copy of the engine's `is_valid_callsign`).
- **No callsign or grid** (and SWL unchecked): Station opens at app start and **can't be left**
  (Cancel / Back show "Enter callsign and gridsquare in the settings"). Empty boxes show a ⚠
  (`js8_warning.xml`). OK refuses a bad/empty callsign or grid with the PC's messages.
- Sending with no callsign/grid: message "Enter callsign and gridsquare in the settings"
  (`Js8StationRequiredDialog`, survives rotation), its OK opens Station.
- **SWL (Listening only)** checked (`js8cfg_swl`): callsign and grid may be empty; every transmit
  button greyed (TX, TUNE, CQ, REPLY, SNR, INFO, STATUS, Saved, Directed, Send; Halt stays);
  the engine refuses all transmitting (`JS8EngineService.isListenOnly()`: heartbeats, auto-replies,
  relays, typed messages, TUNE).

### Waterfall and offset (this session)

- Offset dial drawn the PC way (`CPlotter::drawDials`): left edge at the offset, width = mode
  bandwidth (Slow 25, Normal 50, Fast 80, JS8 40 160 Hz), 2 px red outline, faint checker fill.
- Tap the waterfall **or its frequency scale** to set the offset (whole Hz), also with RX off
  (the scale follows Display > Start / Bins Per Pixel, also with RX off). No 500 Hz floor.
- Taps are ignored while a message is queued or sending, unless **Allow Tx frequency changes
  while transmitting** is checked (PC `changeFreq`).
- Status bar mode label (JS8 Normal…) and cycle counter (n/15, n/10…) follow the speed.
- Transmit frames get only the first 4 grid characters, like the PC (`my_grid().left(4)`).

### APRS pages (third session, 2026-10-19)

- **Saved** menu (upright only) ends with **APRS EMAIL**, **APRS TXT**, **APRS GRID**, **APRS MSG**.
  Each opens its own page (`js8ui/Js8AprsFragment.kt`, nav `navigation_js8_aprs`, argument `form`).
  **OK** puts the line in the Typing Box and does not send; **Cancel** / **← Back** leave it alone.
  The PC has no APRS forms (you type @APRSIS commands by hand).
- Lines: `@APRSIS CMD :EMAIL-2  :ADDR MSG{NN`, `@APRSIS CMD :SMSGTE   :@PHONE MSG{NN`,
  `@APRSIS GRID <grid>` (grid from Station, no number), `@APRSIS CMD :CALL-SSID:MSG{NN`
  (addressee padded to 9). Rob: message number is `{01` only, no closing `}`.
- Rules (APRS 1.2 spec ch. 14): `{01`–`{99` then `{01`, one counter `js8cfg_aprs_msg_number`,
  goes up on OK; APRS text ≤ 67 characters (email address / `@phone` count toward it); no `{` in the message.
- Easy JS8 has the PC's APRS-IS client (JS8Call 3.0.3): `service/AprsIsClient.kt`, wired in
  `JS8EngineService.kt` (`updateAprsState`, `handleAprsSpot`, `onAprsMessage`). Needs **Enable spotting to
  reporting networks** and **Enable spotting @APRSIS messages**; **Enable relaying inbound APRS messages to
  Heard List stations** keeps the connection up and relays.
  - Out: heard `@APRSIS GRID` and `@APRSIS CMD` (checksum checked) queue up and go on the one-minute timer,
    with the PC's 25% random skip, so a frame can take 2 minutes or more. Login is `APJ8CL`, as on the PC.
  - In: a message for a station in Call Activity (exact call, not on **spot blacklist**, within
    **Remove callsigns from call activity after:**) sends ack to APRS (every copy; 120 s repeat filter), shows a
    bold `APRS-IS Relay:` line in the Message Window and transmits `@APRSIS MSG TO:CALL TEXT DE SENDER`
    at top priority. Reconnects 5 s after a drop.
  - Difference from the PC: APRS is connected only while **RX** is on (`engine != null` in `updateAprsState`). The app
    cannot transmit with **RX** off, so it must not take a message or send an ACK then. Tested: off = disconnected, no ACK.
  - Tested on S22-Fresh against a fake server, `scratchpad` only. Not yet tried against the real APRS-IS network.

### Lists, Message Window, sending (third session, 2026-10-19)

- Upright: Call Activity 130 dp wide; Band Activity starts with Age + Message(s) only, Offset / SNR
  back via **Settings → View → Show Offset / Show SNR in Band Activity** (table key `band_upright`).
- Lists redraw the PC way: decodes gathered, redrawn at most once a second (`activityDirty`),
  only changed rows touched (DiffUtil, no item animations), scroll position kept (`Js8TableView`).
- Message Window text is only set when it changed and scrolls to the end before drawing
  (it used to jump to the top every 5 s — the "bounce" Rob filmed).
- Sending like the PC (`prepareNextMessageFrame`): engine now remembers the message's parts
  (`tx_message_frames()`, `tx_frames_started()` in core; JNI `nativeGetTxFrameTexts` /
  `nativeGetTxFramesStarted`). Service broadcasts `ACTION_TX_FRAME` when each part's audio starts;
  the Message Window adds it in red (first part new line, last part ◊). Typing Box keeps the
  message locked with sent text struck through, empties after the last part or on Halt; Saved /
  CQ / Directed etc. do nothing meanwhile (`Js8ActivityViewModel.typed`). Heartbeats and replies
  show part by part too. Tested on the emulator only, not with a radio.

### FT8 monitor (third session, 2026-10-19)

- FT8 signals heard in the JS8 audio (receive only) appear in the Message Window:
  `HH:MM:SS - (offset) - FT8: CQ **W1AW** FN31`, transmitting callsign bold (2nd callsign of standard /
  nonstandard-call messages). **Settings → View → Show FT8 decodes in the Message Window**
  (`js8cfg_show_ft8`, off by default since 2026-11-05, Rob); off = decoder not fed.
- ft8_lib (Kārlis Goba, MIT) copied from Easy FT8 into `vendor/ft8_lib`, built into js8core-jni.
  Core engine `EngineCallbacks.on_rx_audio` hands each audio chunk with its UTC-minute ring position
  to `adapters/android/jni/ft8_monitor.cpp`, which assembles 15 s slots and decodes on its own thread.
- Debug test (no radio): `adb push <15 s 12 kHz WAV> /data/local/tmp/ft8.wav`,
  `adb shell "run-as com.easyjs8.app cp /data/local/tmp/ft8.wav files/ft8.wav"`, then
  `adb shell am broadcast -n com.easyjs8.app/com.js8call.example.debug.DebugFt8Receiver --es file ft8.wav`
  (RX on). Test WAVs: `E:\new-w3bguru-websites\easyft8\ft8af\app\src\main\cpp\ft8af_glue\testdata\ft8`
  (20m_busy_test_01: 18 of 24 listed decodes). Not tested with real FT8 over a radio.

### Call Activity menu, menus, status bar (third session, 2026-10-19/20)

- **Press and hold a callsign** in Call Activity (all layouts) = the PC's right-click menu
  (`UI_Constructor.cpp` tableWidgetCalls customContextMenuRequested), `Js8MainFragment.showCallMenu`:
  Jump to <offset>Hz · Jump to <speed> speed (only if different and sendable) · Jump to <n> ms
  time drift · Log... (opens Log QSO; greyed for groups) · Show Message Inbox... (scrolls to Inbox; greyed
  without messages from or held for them) · Store Message... (seventh session: held for them)
  · Saved Messages › · Directed to CALL... › · Relay via CALL... (`CALL>` at Typing Box start) ·
  Deselect · Add New Station or Group... · Remove This Station/Group · Block This Station
  (`js8cfg_rx_blocklist`) · Clear Entire List · Clear All Lists. "Center filter" never shown
  (no working waterfall filter). @ALLCALL / groups grey items like the PC.
  Tested: Jump to offset, Directed sub-menu, Relay, Add. Not tested: speed, drift, Remove,
  Block, Clear.
- **Popup menus** (Saved, Directed, Call Activity) use `ThemeOverlay.Js8PopupMenu`: list text
  size (`js8_text`), 36 dp rows.
- **Upright status bar** (`js8_status_bar_upright.xml`): Receiving · cycle progress bar
  (width set in code to reach the page's right edge, same as Halt) · JS8 mode · Freq ·
  Auto Reply · Last Tx (empty, never filled). Progress bar has rounded ends like the PC
  (`progress_bar_stylesheet`, radius 5/14 of height), fills one step per second.

### Station Settings and About (third session)

- Station upright list: title **Station Settings** centred; rows 280 dp wide, centred, 40 dp
  tall (all 11 fit on the S22); last row **About** (upright only, not a settings section).
- **About** (`Js8SettingsFragment.renderAbout`): About Easy JS8 / by VA3OSO / Version x (build n)
  / Built <date> (BuildConfig.BUILD_DATE, set at build time, UTC, "2026 Oct 20") / "Easy JS8 is
  a fork of JS8Android." / Features: Traditional style, Upright and sideways layouts, SWL mode,
  JS8 Slow decoding, APRS forms, FT8 decodes / Source link / "Licence: GPLv3. No warranty." /
  Credits in order: WSJT-X, JS8Call (+ team calls), JS8Android, ft8_lib, fonts.
- **Rob's wording rule for anything public (About, README, store text):** Easy JS8 "is a fork of
  JS8Android". Nothing about copying JS8Call or using it as a starting point, no "not endorsed"
  sentence. Features listed are only what Easy JS8 has over JS8Android (JS8Call has no phone
  app, so it isn't the comparison). Names only, no descriptions.

### Settings window sizes (sixth session, 2026-10-20, Rob said yes)

- Upright Settings window only (`Js8SettingsFragment` textPx / fieldRow): **Frequency:** dropdown
  200 dp, **Custom frequency (MHz):** 120 dp, **Offset:** 120 dp including ▲▼, each left-aligned
  under its label. All text 12 dp instead of 14.3 dp (the PC's 9 pt Segoe UI; headings, ← Back,
  Save / Cancel, Clear buttons scale with it). Speed lines now fit on one line each.
  Station window unchanged. Checked on S22 upright.
- **Sideways, both windows, no tabs** (Rob: "ditch all the tabs", "sit stuff beside each other,
  just not too cramped"): label above box everywhere, radio options one per line.
  Station: **← Back** + **Station Settings** on one line over the page list (3 across x 4 rows, 180 dp each, centred, all
  fit); on a page the page name is under ← Back (10 dp above and below, Rob); a page shows each
  sub-tab heading, then its framed groups in two columns, each into the shorter column
  (`renderSidewaysPage`); a sub-tab with one group shares the columns, its heading on the group;
  tables (frequencies, schedule, saved messages, notifications, diagnostics) full width. Text 14.3 dp.
  Boxes (Rob: "lots of fields can be compacted"): only free text fills its column (Station
  Messages, Callsign Groups, callsign lists); the rest are as wide as their longest value
  (`compactWidth`: spin min/max, longest choice, `SHORT_TEXT` samples for callsign, grid, EOT/MFI,
  host/port/baud, APRS server, operator call). GPS found-grid box as wide as "No position".
  Upright Station boxes stay full width.
  **My Callsign:** and **My Maidenhead Grid Locator:** side by side (8 dp gap), SWL and the Acquire GPS
  row under them; only when both fit with the grid label on one line (narrower phones stack them).
  Field labels are now as wide as their text (were fill-parent, which squeezed a side-by-side label).
  Settings: Operation + Mode left, Frequency + Offset + View right, 12 dp, 200/120/120 dp boxes.
  Checked on S22 PC mode: list, every page, Settings window. **Swipe** (embedded Station screen,
  gets ← Back too) not checked.

### Sideways, fourth session (2026-10-20)

Rob's rule: **every menu has the same items in every layout; only the look differs.**
- Saved menu: APRS EMAIL / TXT / GRID / MSG in all layouts (APRS page checked sideways).
- Swipe: no ⋮ on the Header screen; tab 5 renamed **Station**; own status bar
  `js8_status_bar_swipe.xml` (Receiving · progress bar in the empty box's place · JS8 Normal · Freq ·
  Auto Reply · Last Tx off the right edge). PC mode keeps `js8_status_bar.xml` (PC order).
- PC mode menu bar: File → Station; Configurations, Mode, View, Control → Settings window;
  Log → "Log QSO is not built yet"; Help → Station opened on About. The Menu page
  (`Js8MenuFragment.kt`, nav `navigation_js8_menu`) is no longer opened from anywhere; file kept.
- PC mode has no inbox strip (Rob): window 1077 x 714 dp (`gen_pc_layout.py`, `Js8ZoomLayout`
  default). It fits by height, so nothing got bigger, only more empty space at the sides.
  **View** on the menu bar = popup **Inbox** / **Settings…**; Inbox and Call Activity →
  Show Message Inbox... open the **Message Inbox** screen (`Js8InboxFragment`, nav
  `navigation_js8_inbox`, layout `fragment_js8_inbox.xml`); its Reply fills the Typing Box and
  goes back. List code shared in `Js8Inbox.kt`. `js8_inbox_pc.xml` no longer used (file kept).
- PC mode dividers (PC splitters, `Js8PcSplitters.kt`): three invisible grab spots, 44 PC dp:
  left / right corner where the upright lines meet the Message Window / Typing Box line
  (sideways = list width, up/down = that line) and the STATUS / Saved gap (up/down = buttons row
  and waterfall top). Minimums mine (lists 100, middle 120, text boxes 30, waterfall 40 dp; PC:
  lists/text area >= 50 dp). Kept in `js8cfg_pc_split_*`; **View → Reset Window Sizes**.
  First setting / reset = Rob's layout (Band right 375, Call left 759, Message Window bottom 374,
  lists bottom 441 PC dp; the generated XML keeps the PC capture's 441 / 759 / 277 / 351).
  Fourth spot (24 x 44 PC dp) at the top of the waterfall / Waterfall Controls line: sideways
  trades width (PC WideGraph.ui: waterfall >= 267 dp, controls >= 67 dp). Controls 200 dp wide at
  first (was 116). A drag that starts just left of it lands on the frequency scale and moves the
  offset.
  Each spot has a small raised mark (Rob): corners 10x10, STATUS/Saved 16x8, waterfall line
  8x16 PC dp; face #5A5A5A, light edge #8A8A8A top/left, dark #2A2A2A bottom/right.
  Tested: drag, kept after restart, reset. Seen once: keyboard opened right after a reset; not
  repeatable.
- PC mode header buttons: all six 72 x 24 dp, right-aligned (`js8_header_buttons_pc.xml`, Rob).
  Upright / Swipe use `js8_header_buttons.xml` (four equal columns since 2026-10-31, 27 dp).
  PC frequency block `js8_freq_block_pc.xml`: display 220 x 42 dp, 27 dp text, Offset slider 89 dp
  (half). Callsign + clock centred between it and the buttons, and top to bottom.
- **Waterfall Controls → Control tab** (Rob's capture of the PC, 2026-10-20; `Js8WaterfallControls.kt`,
  `Js8KnobView.kt`, `js8_waterfall_controls.xml`): Offset ∧ ∨ (same lock as the slider), QSY + Center
  ∧ ∨ (QSY moves `last_frequency` by offset − center and sets the offset to center; the PC also shifts
  Band Activity rows, not done; untested with a radio), Filter: Enable Filter (PC default on), Sync
  (filter center = offset), Center / Width ∧ ∨ and two knobs (300° like QDial). ∧ ∨ hold repeats
  (1, then 10, then 100 Hz). Filter drawn on the waterfall (`WaterfallView`): black at 50 % outside,
  yellow edge lines. Call Activity menu gets **Center filter at …Hz** while the filter is on.
  Keys `js8cfg_wf_center`, `js8cfg_filter_enabled/center/width`. Waterfall Controls first width now
  340 dp (filter row fits). Tested: layout, Width ∧, Sync. Not tested: knobs, Enable Filter off, QSY.
  Timing and Display tabs: built in the fifth session (below).
- **Timing tab** (fifth session; WideGraph.ui timingTab / WideGraph.cpp, 3.0.3 source): third tab
  after Control · Display (tabs now switch; Display still has no page). **Time Drift: n ms** ∧ ∨
  (100 ms steps, ±30000), **Automatic**: **Start Automatic Time Drift** (reads **Stop Automatic
  Time Drift**, bold, while on; not kept after restart, like the PC), **Stop After:** (on) +
  **n decode(s)** (1–1024, greyed while running; keys `js8cfg_auto_drift_stop/after`), **Manual**:
  Minute Start / TX End / TX Start / Reset (PC formulas, computer clock, current speed's cycle).
  Engine: new `set_auto_sync` (engine.hpp/.cpp, JNI `nativeSetAutoSync`, `JS8Engine.setAutoSync`):
  while on, Normal and Slow decode the last cycle of audio once a second
  (`isEverySecondReady`, PC decodeEnqueueReadyExperiment everySecond); one decode pass takes ~2 s
  on the emulator, so there it is every ~2 s. Service: `ACTION_SET_AUTO_DRIFT` / broadcast
  `ACTION_AUTO_DRIFT`; Normal/Slow decodes feed the same 60-decode average, then count down.
  **Duplicate frames** are now dropped in the service (same speed + text within half a cycle,
  PC m_messageDupeCache) before auto-reply, relay, inbox and drift see them.
  Rob: **Automatic time sync** (Station → Phone) is a different job (always on) — keep both.
  Tested on the emulator: tab layout PC mode and upright, ∧, Start/Stop look, every-second
  decode windows in the log and back to cycle windows after Stop, four Manual buttons' values.
  Not tested: drift from real signals and the Stop After count (emulator has no JS8 audio), Swipe.
  **Upright sizes (Rob):** on both Waterfall Controls tabs every button and field is only as wide
  as its text (fields as wide as their longest value) and centred; group frames stay full width
  (`Js8WaterfallControls.fitUpright`). Sideways keeps the PC's fill-the-panel widths; there
  **Set Time Drift to Now (Minute Start)** shrinks its text to fit a narrow panel.
  Line endings: most source files are CRLF, some LF — keep each file's own when editing (Python
  writes from Git Bash turned CRLF files into LF once; check `git diff --stat` before committing).
- **Display tab, first part** (fifth session; WideGraph.ui displayTab, CPlotter.cpp, WideGraph.cpp
  dataSink, Flatten.cpp): **Size** Start (100 Hz steps, 0-5000, 500) and Bins Per Pixel (1-1000),
  **Palette** (the PC's 29 .pal files in `android/app/src/main/assets/palettes`, PC interpolation;
  **Adjust...** greyed, not built), **Scrolling & Averaging** Scroll Speed (1-100, 4 fps) + Flatten
  (on), **Waterfall** Gain / Zero sliders (-50..50, 0), **Filter** Opacity (0-100, 50%).
  `WaterfallRenderer` rewritten to the PC's drawing: one PC pixel = one dp = Bins Per Pixel x
  1500/2048 Hz; 10*log10 power, Flatten (Kotlin port of the PC's, `WaterfallFlatten.kt`; the engine's
  own copy in core/src/dsp/flatten.cpp is not the PC's algorithm and crashed, not used), then
  zero + scale*value (Scaler1D); fps dp per second, repeating the last spectrum. The old automatic
  brightness is gone. Frequency scale and taps follow Start / Bins Per Pixel.
  Rob (option 2): Bins Per Pixel kept apart, upright default 6 (`js8cfg_wf_bpp_upright`, 500-1,610 Hz
  on S22), sideways 2 (`js8cfg_wf_bpp_sideways`; PC mode shows 500-~1,400 Hz with the 340 dp controls).
  Other keys `js8cfg_wf_start/palette/fps/flatten/gain/zero`, `js8cfg_filter_opacity`.
  Upright: fit to text, centred; Gain / Zero rows 260 dp. Tested on S22 upright: layout, Start,
  Palette (Linrad), Gain, saved values, no crash with Flatten; PC mode: layout and range.
  Not tested: Flatten off, Zero, Scroll Speed changes, Opacity changes, Swipe, real radio audio.
- **Display tab, bigger group** (fifth session): **Avg N** (1-50; lines average N spectra, scroll
  slows N times, Scaler1D uses it), **Current / Cumulative / Linear Avg** list and **Smooth** (1-7,
  greyed unless Linear Avg), **Display Decode Attempts** (engine `set_sync_stats` via JNI
  `nativeSetSyncStats`, new callback `onSyncState`, service `ACTION_SET_SYNC_STATS`, in-process
  `service/DecodeAttempts.kt`; yellow tick per decode start, red bracket per decode, darkCyan / cyan
  / white candidates within 2 s, PC processDecodeEvent), **Spectrum** group Height (0-100 %, 5 %
  steps) / Gain / Zero (Scaler2D; bottom of the plot, Current green, Cumulative cyan = this cycle's
  average, Linear Avg yellow = dataSink flat1 + smo). **Adjust...** = Palette Designer: colour list
  (tap = Select Color window: R/G/B sliders + HTML code, in place of QColorDialog; press and hold =
  Delete / Insert ... / Insert after ...), Import... / Export... (.pal via the phone's file picker,
  PC format r;g;b), OK selects **User Defined** (last in the Palette list; `js8cfg_wf_user_palette`).
  Palette group corrected to the PC's layout: list above Adjust... (was side by side).
  Designer laid out as wf_palette_design_dialog.ui (Rob): 219 x 209 dp, colour table on the left with
  row numbers and grid lines, buttons in a column on the right (Import..., Export..., OK, Cancel,
  the Qt vertical Windows order; not confirmed on Rob's PC).
  Palette and Current lists are drop-downs (Rob): under the box, as wide as it, 8 rows then scroll,
  entry in use highlighted, a tap elsewhere closes (`Js8WaterfallDisplay.dropDown`). Station /
  Settings windows still use list windows.
  Engine spectra are put on the PC's 0.732 Hz grid first (`WaterfallRenderer.updateSpectrum`), so the
  PC's arithmetic runs as is; power scaled x10 for the waterfall, x0.01 for Cumulative (sample scale).
  Tested on S22 upright: layout, Height 30 % with Current, Cumulative, Linear Avg (Smooth enables),
  yellow decode-start ticks, Designer insert / edit / delete / export / import (file round trip).
  Not tested: Avg N change, red / cyan brackets (no JS8 signals on the emulator), Cumulative's
  level against the PC (emulator input nearly silent, rms 1.7), sideways, Swipe.
- **Engine spectrum detail (fixed, fifth session):** the engine's waterfall FFT used one audio
  buffer (emulator: 384 frames -> 256-point FFT, 47 Hz per bin). Now like the PC's dataSink: every
  3096 samples (JS8_NSPS / 2, 0.258 s) a 16384-point FFT of the last 16384 samples in the ring,
  no window, bins at 0.732 Hz (JS8_NSMAX of them, 0-5000 Hz); the level (powerDb, peak) is over the
  new samples only, so the level meter updates ~4 times a second (was 10). Seen on S22: sharp
  lines where there were 47 Hz-wide stripes. Not tested with JS8 signals or on a real phone.
- Upright only (Rob): CAT + level meter column 58 dp (was 87, 33 % narrower; set in
  `Js8MainFragment`); `Js8LevelMeterView` scales its scale, bar and label with the width, text 85 %.
  Upright waterfall now 500-~1,740 Hz. Sideways unchanged.
- Station sideways: tabs replaced by the page list in the sixth session (see "Settings window sizes").
- Header Offset slider: locked while a message waits or is sent (same rule as waterfall taps).
  Not tested (needs a queued message).
- **wpm box** (PC `wpm_label`, `updateTextStatsDisplay`): PC mode only so far, after the progress
  bar (`js8_status_wpm`, 150 dp, 9 dp gap). "12.0wpm / 58.0cpm" for the Typing
  Box text, counted 100 ms after typing stops, hidden while the box is empty. Engine: new static
  `JS8Engine.messageFrameTexts()` (JNI `nativeBuildFrameTexts`, core `build_message_frames`).
  PC mode progress bar now 136 x 14 dp (was 200 x 12; width measured beside the wpm box on Rob's
  PC capture, thicker at Rob's request).
  Swipe: placed after Auto Reply, 150 dp; to fit, Swipe's Receiving box is 110 dp and its
  progress bar 100 dp (`js8_status_bar_swipe.xml`). Upright (2026-10-22, Rob): Receiving 110 dp | wpm box
  150 dp, centred between (9 dp gaps) | progress bar takes the rest (~70 dp), ending at the right edge under
  Halt. Upright hides the wpm box with INVISIBLE so the progress bar never moves. Checked on S22-Fresh: empty / "14.0wpm / 80.0cpm" / empty again.

### Sideways: where it stood at the start of the fourth session

Two layouts, Station → Phone → **Sideways layout:** PC (full window, pinch zoom) or Swipe
(5 screens + tabs). Emulator currently on Swipe. Not updated since the first session:
1. Header still has frequency display, ▲▼, Offset slider and ⋮ menu (upright moved them into
   the Settings window).
2. ⋮ Menu page still exists; its Help → About is a greyed placeholder (About is now in Station).
3. Swipe tab 5 is labelled **Settings** but opens Station.
4. APRS items not in the Saved menu sideways.
5. Offset slider not locked while a message waits (PC locks it).
6. Swipe Activity screen: status bar wider than the screen.
Already working sideways: FT8 decodes, part-by-part sending, press-and-hold callsign menu,
smaller menus, smooth lists, Message Window fix; the progress bar has rounded ends there too.
Station window sideways = PC tabs, no About tab.

### API and logging (seventh session, 2026-10-20, Rob: "include all the desktop features")

- Station > **Reporting**, after Network Services, PC order and names (Configuration.ui groupBox_4,
  N3FJP Logger, N1MM Logger): **API** group (Allow setting station information..., UDP Server
  Hostname / Enable UDP Server API / UDP Server Port / Accept UDP Requests, TCP Server Hostname /
  Enable TCP Server API / TCP Server Port / Accept TCP Requests / TCP Max Connections, WSJT-X Server /
  Enable WSJT-X UDP Server API / WSJT-X Server Port / Multicast TTL / Accept UDP Requests,
  **Outgoing interfaces:** one checkbox per network interface, none = lo), **N3FJP Logger**, **N1MM
  Logger**. PC defaults: all off, 127.0.0.1, ports 2242 / 2442 / 2237 / 1100 / 2333, max 1, TTL 1.
  Keys `js8cfg_udp_*`, `js8cfg_tcp_*`, `js8cfg_wsjtx_*`, `js8cfg_n3fjp_*`, `js8cfg_n1mm_*`,
  `js8cfg_api_dynamic_info` (constants in `api/Js8Api.kt`).
- Code: `api/ApiMessage.kt` (JSON, sorted keys, _ID rules of Message.cpp), `api/Js8Api.kt` (UDP client
  with PING every 15 s, TCP server one JSON per line, replies only to the asking client or _ID <= 0,
  events, `logQso` for LOG), `api/Js8ApiCommands.kt` (every command of 3.0.3 networkMessage.cpp),
  `api/WsjtxClient.kt` (binary WSJT-X: Heartbeat, Status, Decode, QSOLogged, LoggedADIF, Close).
  Started by MainActivity and JS8EngineService; MainActivity = `Js8Api.Host` (send queue, depth),
  Js8MainFragment = `Js8Api.Controller` (Typing Box, TUNE, Halt, offset, filter, redraw).
- Events: RX.ACTIVITY and RX.DIRECTED per frame (service, commands incl. CQ / HEARTBEAT, not free
  text), RX.SPOT with each PSK Reporter spot, RIG.PTT on / off per frame, TX.FRAME (tones: new engine
  `tx_current_tones`, JNI `nativeGetTxFrameTones`), STATION.STATUS on decode start / end, RX on / off,
  TX, offset, dial, speed, selection; RIG.FREQ on a band change; STATION.CLOSING when the app closes.
- The API's grid / info / status (STATION.SET_GRID etc., only with Allow setting ... checked, not kept
  after restart, like the PC) are used on air: `Js8Api.myGrid/myInfo/myStatus` in the service and
  `Js8Macros`. Station still shows the saved values.
- Differences from the PC: no autoreply confirmation in Easy JS8, so STATION.AUTOREPLY_CONFIRM_*
  never fire; INBOX.STORE_MESSAGE answers ID -1 (can't hold messages for others); STATION.SET_HB_TIMER
  = Settings > HB (no HB button); MODE.SET_SPEED ignores JS8 60; WSJT-X starts / stops when the box
  changes (PC needs a restart). Copied from the PC as is: WSJT-X FreeText / Location requests are sent
  on as API messages, Reply / HaltTx do nothing.
- N3FJP / N1MM / LOG.QSO / WSJT-X QSOLogged wait for the LOG window (`Js8Api.logQso`). Debug test:
  `adb shell am broadcast -n com.easyjs8.app/com.js8call.example.debug.DebugLogQsoReceiver --es call W1AW`.
- Tested on S22 from the PC (scratchpad script, UDP to 10.0.2.2, TCP via `adb forward tcp:2442 tcp:2442`):
  PING, STATION.STATUS, RX.ACTIVITY, RX.DIRECTED, RIG.PTT, TX.FRAME, WSJT-X Heartbeat / Status / Decode /
  QSOLogged / LoggedADIF (all fields parse), N1MM, N3FJP, about 30 TCP commands and a UDP request, screen
  follows (Typing Box, speed, offset, filter, groups, TUNE, Halt). Settings page upright and PC mode.
  **JTAlert on Rob's PC listens on 2237**: the emulator's WSJT-X test ran on 2239 after the first 2 min.
  Not tested: a real API program, a real phone, multicast, screen off, Swipe.
- **Typed text sent as typed (fixed 2026-10-30, Rob: "do what the windows program does"):** core `kHeartbeatRe` now the PC's `heartbeat_re` (no "HB ALT"), found with regex_search, so words after CQ / HB go out and "HBO IS GOOD" is plain text. JS8Android's `applyGridIfHeartbeat` removed: no grid added to typed CQ / HB; the CQ button's CQ Message holds the grid, blank CQ Message = "CQ CQ CQ <MYGRID4>" (PC). Message Window: data parts join without a false space (`JS8Engine.txFirstFrameIsData`, `EXTRA_TX_FRAME_IS_DATA`). Android 7.0 minimum (minSdk 24, Galaxy S6, 2026-10-22) not tested on Android 7. Checked on S22-Fresh, no radio: "@ALLCALL CQ CQ API TEST", "HBO IS GOOD", CQ button "@ALLCALL CQ CQ CQ CM87", "@HB HEARTBEAT CM87".
- Seen while testing, not API (fixed, line above): "CQ CQ API TEST" went out as "@ALLCALL CQ CQ" (the words after
  CQ CQ dropped). Not looked into.

### LOG, mailbox, export (seventh session, 2026-10-20, Rob said LETS GO)

- **Log QSO page** (`js8ui/Js8LogFragment.kt`, nav `navigation_js8_log`; LogQSO.ui fields in order:
  Operator Callsign, Contact Callsign, Start + Now, End + Now, Mode, Band, Signal Report Sent / Received,
  Grid, Name, Comments, Retain Comments, Additional Fields + Add New Field (ADIF name typed or picked from
  the ▾ list), **Add to Log** / **Cancel**). Opened by **LOG** (all layouts), PC mode menu bar **Log**,
  Call Activity **Log...**. Filled like on_logQSOButton_clicked: call = selection (not groups), grid from
  Call Activity, report sent = their SNR, start = when the call was first selected, freq = dial + offset;
  same call again before logging keeps what was typed. Dates typed as yyyy-MM-dd HH:mm:ss UTC (no picker).
- Add to Log (`data/Js8LogBook.kt`): `js8call_log.adi` (PC QSOToADIF, header "JS8Call ADIF Export<eoh>")
  and `js8call.log` (comma line) in the app's files folder; Call Activity ✓ / Name / Comment (and grid
  when none heard) from the log; selection cleared; `Js8Api.logQso` -> LOG.QSO, N1MM, N3FJP, WSJT-X.
- **Mailbox** (`data/Js8Mailbox.kt`, service `handleMailboxCommand`): held messages are rows in the message
  database with direction 2 (HELD), status 0 held / 1 collected; the row id is the MSG ID on air. Group
  messages held 2 days, who collected them in prefs `js8mailbox_group_delivered_<id>`. Heard "MSG TO:CALL
  text" for me / my group: held for CALL, ACK (only if Station > **Disable message relay** is unchecked;
  Easy JS8's default is checked, the PC's unchecked). @APRSIS MSG TO: me -> my Inbox from APRS. QUERY MSGS
  -> "YES MSG ID n [+k]" / "NO"; QUERY MSG n -> "MSG text FROM x [NEXT MSG ID ...]", then collected (marked
  when queued; the PC marks after sending). HB ACK gets "MSG ID n". Replies only with AUTO (Easy JS8's
  rule for all automatic replies). Relayed (A>B) requests answered to the sender only. Before this,
  "MSG TO:" was wrongly put in my own Inbox.
- Inbox (upright strip and Message Inbox screen) lists held messages (To = the other station) until
  collected; **press and hold a row = Delete**. Call Activity **Store Message...** = "Store this message
  locally for CALL:". API INBOX.GET_MESSAGES includes STORE, INBOX.STORE_MESSAGE holds and returns the id.
- **Export Options** (`js8ui/Js8ExportFragment.kt`, nav `navigation_js8_export`): Settings window > **Log**
  section > **Export Log...**. Checkboxes Log (js8call_log.adi) [ticked], Log (js8call.log), Message Inbox
  (`js8call_inbox.txt`: "date, from, to, message" per line). **Export...** = phone folder picker, opens on the
  last folder (`js8cfg_export_folder`). Android 11+ refuses the storage top and the Download folder itself;
  Documents, a folder inside Download, Drive, SD card work. A file already there is not replaced: Android
  saves "name (1)".
- Page widgets shared in `js8ui/Js8Page.kt` (same look as the APRS pages).
- Tested on S22 upright: Log QSO filled and saved (ADIF + CSV checked byte for byte, extra field STATE),
  ✓ and Name shown, selection cleared; PC mode Log menu opens the page; MSG TO held + ACK, QUERY MSGS YES /
  NO, QUERY MSG 3 sent and collected, Store Message..., Inbox shows held, Delete; Export of all three files
  to Documents. Not tested: HB ACK with MSG ID (needs HB + ACK on), group messages, @APRSIS, Swipe,
  a real radio.
- **Double send fixed (2026-10-22):** a reply queued while a multi-part message was going out made the
  queue send the current message again (`processNextTxIfIdle` only waited while TRANSMITTING; between parts
  the state is QUEUED). `TransmitViewModel` now keeps the message handed to the engine (`markSent`,
  `isBusy`) and, when it finishes, removes that message (was: the first in the queue, which could be a
  higher-priority reply, or a message after a service heartbeat / TUNE). Checked on S22-Fresh: long
  @ALLCALL message, "K4RDX: VE3TST MSG HELLO FROM K4RDX" injected during part 1 -> message sent once,
  then "VE3TST: K4RDX ACK".
- **Halt freeze fixed (2026-10-22, Rob saw it when the HB countdown reached the end):** the engine's
  `stop_transmit` (core/src/engine/engine.cpp) held `tx_mutex_` while stopping the audio output, which waits
  for the output callback, and the callback takes `tx_mutex_` -> Halt never returned; the next timed heartbeat
  (then on the main thread) waited on the same lock and the app froze ("not responding", 13:56:17 on S22-Fresh).
  Now the output is stopped after the lock is let go, and the timed heartbeat runs on the Js8Tx thread like
  typed messages. Checked on S22-Fresh: Halt during a typed message x3, during a timed heartbeat, during
  TUNE x3; heartbeat after a Halt went out in full; no freeze.
- **Auto reply while transmitting fixed (2026-10-30, PC: check is #if 0, reply queued, processTxQueue waits for the frames to finish):** `isTransmitActive` check removed from `maybeHandleAutoReply`. Checked on S22-Fresh: "K4RDX: VE3TST SNR?" injected during part 3 of a long message -> message intact, then "VE3TST: K4RDX SNR -05". Relay sends (two `isTransmitActive` checks returning false in JS8EngineService) not changed, not checked against the PC. Old note:
- **Found while testing, since fixed (line above):** an auto reply to a query heard while Easy JS8 is transmitting
  (e.g. "K4RDX: VE3TST SNR?") is dropped, not queued (`maybeHandleAutoReply`: `if (isTransmitActive()) return`).
  PC behaviour not checked yet. MSG ACKs and mailbox replies are queued.

### HB button (seventh session, 2026-10-20, Rob said LETS GO)

- PC hbMacroButton `js8_btn_hb`, first in the button row in every layout, shown while Settings > HB is on
  and the speed is Normal / Fast / Slow (prepareHeartbeatMode). Greyed while transmitting and with SWL.
  - Upright (Rob): HB, CQ, SNR, INFO ~47 dp, REPLY ~59 dp, STATUS ~71 dp (weights 0.8 / 1 / 1.2,
    `layoutUprightButtons`); without HB the row is as before.
  - PC mode: 11 buttons ~86 dp each, STATUS / Saved gap kept (Rob's capture); the divider grab spot
    follows the gap (`Js8PcSplitters.setButtonGap`). Generated by `build-env/gen_pc_layout.py`.
  - Swipe: one row of 11, STATUS text shrinks to fit.
- Tap: with On demand one heartbeat (ACTION_SEND_HB); with a repeat time the timer on / off (lit, label
  "HB (seconds)", "HB + ACK" when AUTO + ACK). Press and hold = buildHeartbeatMenu: Start / Stop
  Heartbeat Timer (with a repeat time), On demand / 10 / 15 / 30 / 60 / Custom (1-1440 min), Send
  Heartbeat Now. Choosing a time starts the timer, On demand stops it.
- One setting (Rob): the menu's time is Station > Heartbeat interval (`heartbeat_interval`).
- Timer state `service/HeartbeatTimer.kt` (not kept after restart, like the PC); the service's timed
  heartbeats need Settings > HB and the timer (before: HB + an interval started them by themselves).
  ACTION_HB_TIMER; API STATION.SET_HB_TIMER / HB_TIMER_ACTIVE use it.
- PC rule (Rob): sending no longer sets the interval to Disabled (JS8Android disableHeartbeat removed);
  a one-off CQ stops the HB timer. Starting the timer deselects when Pause heartbeat transmissions while
  in a QSO is checked.
- Tested on S22: upright row, menu, 10 minutes -> interval 10, timer started, heartbeat sent at the next
  slot and the next planned 10 min later, CQ stopped the timer and kept the interval; PC mode and Swipe
  rows. PC's lit colour for HB not checked (Easy JS8 keeps the same blue, lit = isActivated).

### CQ button repeat (seventh session, 2026-10-20, Rob said LETS GO)

- PC cqMacroButton: tap = one CQ (sendCQ: stops the CQ and HB timers, CQ Message into the Typing Box,
  sent when Immediately transmit ... is on); with a repeat time tap = CQ timer on / off (lit, "CQ (seconds)",
  starting it always deselects). Press and hold = buildCQMenu: Start / Stop CQ Timer (with a time),
  On demand / 1 / 5 / 10 / 15 / Custom, Send CQ Now. Greyed while transmitting.
- Repeat time `js8cfg_cq_interval` (PC CQInterval, kept); timer `service/HeartbeatTimer.kt` CqTimer, not kept
  after restart. The service times it (ACTION_CQ_TIMER, slot aligned like heartbeats) and calls
  `CqTimer.fire` = the main screen's sendCQ(true) (always sends); with no main screen it queues the CQ
  Message itself. HB and CQ menus share `showRepeatMenu`.
- Tested on S22 upright: menu, 1 minute -> CQ sent at the next slot and again 1 minute later, tap stopped
  the timer and kept the time, Start CQ Timer shown with a time, back to On demand.
- Countdown upright (Rob): only the seconds while counting ("570", "now"), PC mode and Swipe keep
  "HB (570)" / "CQ (570)". Checked on S22 upright with both timers running.
- Upright HB label (2026-10-22, Rob: "it either says HB or the time, that's it"): never "HB + ACK" upright
  (was cut off as "HB + /"); PC mode, FT8Call, Swipe keep it. Checked on S22-Fresh with AUTO + ACK on: "HB",
  then "35" with the timer running.
- HB and CQ timer start (2026-10-22, Rob: "do both like the PC"): the first send is a full interval after
  starting (PC TxLoop::onTxLoopPeriodChangeStart), also after stop / start and interval / speed changes; was
  10 s (JS8Android). JS8Android's random extra cycle (1 in 4 heartbeats) removed. Checked on S22-Fresh: HB 907,
  stop + start 898 (15 min), CQ 5 min 302; upright CQ shows only the seconds like HB.
- First load / "Enter callsign and gridsquare in the settings" OK (2026-10-22, Rob): Station opens on
  **General** (Station Details at the top), not the page list (`Js8SettingsFragment.GENERAL_PAGE`). Checked on
  S22-Fresh after clearing the app's data; the dialog's OK not reached in a test (same call).
- Acquire GPS uses GPS and Wi-Fi / cell together (2026-10-22, Rob: "can it do both?"): first answer shown at
  once, a GPS answer replaces a Wi-Fi / cell one and ends the search, Wi-Fi / cell alone stays (search ends
  after 2 min), nothing = "No position". Approximate-only permission still gets Wi-Fi / cell. Checked on
  S22-Fresh: GPS answer CM87WK91. The emulator has no Wi-Fi / cell source: that part is untested.
- Settings window upright, everything under ← Back centred (2026-10-22, Rob): headings, checkboxes, buttons,
  each label over its box; Speed frame full width, its list centred inside as one block (`centreUpright`).
  Station window and sideways unchanged. Checked on S22-Fresh, whole page.
- **Remembered after a restart (2026-10-22, Rob: "all settings remembered"; the PC forgets 2-5):**
  1. List sort: Band / Call Activity start last heard first (PC Sort By "recent first"); a tapped header is kept
     per table (`js8_table_<key>_sort` / `_asc`, `Js8TableView`). @ALLCALL, groups, then message rows stay on
     top (`Row.pin`).
  2. HB / CQ timers with their countdown (`HeartbeatTimer` / `CqTimer` save on every change; service
     `resumeTimers`: a countdown that ran out while closed starts a full interval).
  3. Start Automatic Time Drift and its count (`js8cfg_auto_drift_on/_stop_after_run/_left`); the screen is told
     when the receiver starts.
  4. AUTO as left: Turn autoreply on at startup ticked = on, unticked = as it was (was: off).
  5. API station grid / info / status (`js8cfg_api_dyn_*`). Not tested (needs an API program).
  6. Band / Call Activity and the Message Window: `files/js8_activity.json`, saved 3 s after a change, loaded at
     start unless "Reset the Band Activity, Call Activity, and RX history at startup" (PC rule). Phone >
     "Keep decoded messages after restart" still unused.
  Checked on S22-Fresh with a force stop: lists, sort (Call by callsign), Message Window, HB countdown (549),
  AUTO on, Automatic Time Drift on. Not kept: which Waterfall Controls tab is open.
- Show Band Heartbeats and ACKs: default ticked like the PC (BandHBActivityVisible true) (2026-10-22).
- **Line dividers (2026-10-22, Rob: "not corners, the line"):** each line between two windows is its handle:
  a 12 dp touch strip along the whole line, a thin grey bar in the gap (`Js8LineHandle` in `Js8LineDividers.kt`).
  - PC mode / FT8Call: the corner spots, STATUS / Saved spot and waterfall spot are gone; five lines (Band |
    Message Window, Message Window | Call, Message Window / Typing Box, under the lists (stops at the buttons'
    top), waterfall | Waterfall Controls). Same keys, limits and View > Reset Window Sizes (`Js8PcSplitters`).
  - Upright: Band | Call (Call Activity width), under the lists, under the Message Window, above the waterfall
    (its top follows the finger, the page scrolls so its bottom stays). Keys `js8cfg_up_split_*` (dp).
  - Swipe Activity screen: Band | middle, middle | Call, Message Window / Typing Box (layout weights,
    `js8cfg_sw_split_*`). Dragging a line doesn't swipe the page.
  - Settings > View > **Reset Window Sizes** (under Clear All Activity): upright and Swipe only, at once.
  Checked on S22-Fresh: every upright and Swipe line, four PC lines (not Call | Message Window, not FT8Call),
  sizes saved, reset. Rob: "we'll fix it later if it's a problem" (touches near window edges grab the line).
- One timer at a time (2026-10-22, Rob: "make it like pc"): starting the CQ timer stops the HB timer and the
  other way round (PC UI_Constructor.cpp "disable HB loop while CQ loop runs and vice versa"), in the service's
  ACTION_CQ_TIMER / ACTION_HB_TIMER, so menus, taps and the API all do it. Checked on S22-Fresh: HB on, CQ 5 min
  -> HB plain (302 on CQ); HB on again -> CQ plain (904 on HB).

## Choices made without Rob confirming yet

- APRS page buttons named **OK** / **Cancel**; APRS menu items hidden sideways.

- **Phone** tab is in Station (Rob unsure; waits for the sideways work).
- Heading name **Operation** for MULTI / AUTO / HB / ACK in Settings.
- Clear toasts: "Band Activity cleared", "Call Activity cleared", "RX Activity cleared", "All Activity cleared".
- ⚠ icon is a drawn yellow triangle (PC uses the Windows warning icon; no hover text on phones).
- Speed list order: Normal first (PC 3.0.3 source lists Slow first).
- **Set grid from GPS** idea replaced by the Acquire GPS / Set row (Rob's design).

## Not done yet

- **Audit work (2026-10-31, Rob):** `AUDIT-3.0.3.md` is now the work list, [x] = done; order: section 1, sections 2 and 4, section 3 defaults to the PC, decoder stages, the rest. Done, not committed: decoder range and priority (`applyDecodeRange`, default filter 500-2500 Hz as the PC), MSG / mailbox / relay checksums (`checkedMsgText`; no text or @APRSIS = no check), buffers close at 60 s, drop at 90 s, match range per speed, first frame clears a buffer, commands answered on the last frame (`deferAutoReply`), relay through `queueAutoReply`, no replies with text in the Typing Box or a message to me arriving. Checked on S22-Fresh, no radio: log shows 500-2500 Hz and the saved offset; good MSG in one and two frames accepted, corrupt ones rejected. Not run: relay, the two reply gates, @APRSIS MSG TO: result, 60 s close. Injected MSG tests now need a real checksum.
- **Audit work, second batch (2026-10-31):** QUERY CALL (mailbox path, `heardStation`, `sinceText`), queries to my groups, one @ALLCALL / heartbeat reply per station in 15 minutes, HEARING? always replies and follows **Remove callsigns from call activity after:**, @HB counts as @ALLCALL, @APRSIS MSG TO: in the text, ACK rules (speed, open buffer, Pause while a call is selected, group MSG ID, the PC's stray bracket), heartbeat offset (`heartbeatOffsetHz`, PC findFreeFreqOffset). `JS8EngineService.typingBoxEmpty` ignores the app's own text shown there. Checked on S22-Fresh with AUTO on, no radio: SNR?, QUERY CALL, HEARING?, relay, @TESTG SNR?, no reply with HELLOBOX typed. Not run: 15-minute limit, QUERY MSGS to @HB, every heartbeat ACK rule, heartbeat offset, timed HB waiting. Difference from the PC: a timed HB waits in the service, it does not enter the queue, so it still ignores text in the Typing Box. S22-Fresh now has AUTO on, Autoreply Confirmation off, relay on, group @TESTG, HELLOBOX in the Typing Box.
- **Open list, in order (2026-10-31):** first GitHub release with `version.txt`; real APRS and JS8NET network tests; real radio items last, including HB, ACK and the waterfall with real JS8 signals. The privacy cleanup is Rob's decision. No test traffic to real networks from the emulator.
- **JS8NET spotting (2026-10-31):** `network/SpotClient.kt`, port of the PC's SpotClient: UDP JSON to `spot.js8call.com:50000`, queue sent once a minute, one host lookup. On with **Enable spotting to reporting networks**. `spotDecode` in the service: RX.SPOT for each "CALL:" frame, RX.DIRECTED for commands to @groups, multi-part ones joined with the checksum checked. Difference from the PC: spots are not held back for 4/5 of a cycle after a band change. PATH is always empty (relay calls are not parsed for this). **Trap:** debug pref `debug_spot_host` sends spots elsewhere; S22-Fresh has it set to 10.0.2.2. Set it before installing on any emulator with SPOT on, or test spots reach the real JS8NET. Tested against scratchpad `fakespot.py`: RX.LOCAL, spot, CQ, SNR? to @JS8NET, joined MSG, bad checksum dropped, spot blacklist, SPOT off. Not tried against the real server.
- **Own @APRSIS messages (checked 2026-10-31):** the PC has no direct send: its own @APRSIS messages only go on the air, same as the app. Nothing to change.
- **Check for Updates (2026-10-31):** `js8ui/Js8Updates.kt`, PC checkVersion for Easy JS8: reads `version.txt` from the latest release of RobBobbins/Easy-JS8. Help > **Check for Updates** (PC and FT8Call menu bars) and Station > General **Check for software updates at startup** (on, PC default). A failed read says nothing, as on the PC. **Easy-JS8 has no releases yet, so today nothing shows.** A release needs a `version.txt` asset holding the version. Debug pref `debug_update_url` points it at a test server.
- **Power default (2026-10-31):** 0 like the PC (`OutAttenuation`, was 100), for phones with no saved value.
- **Message Window drag (2026-10-31):** up and down drags scroll the box instead of the page (`Js8MainFragment`, touch listener next to `showMessageWindowMenu`). Seen scrolling upright, PC, Swipe and FT8Call; press-and-hold menu and double-tap word selection work upright. A new line jumps to the bottom, as the PC does.
- **About page (2026-10-31, Rob):** all lines centred; sideways the lines down to `Easy JS8 is a fork of JS8Android.` and Features sit in two columns (`renderAbout`). Sideways the left column starts with a bold `Easy JS8` and is centred top to bottom against Features. In Credits, JS8Call and the JS8Call-improved team are separate lines; upright the WSJT-X credit breaks after K1JT. Features now has 12 lines (added APRS-IS relay, Message mailbox, HB and CQ timers, Log QSO and ADIF export, API and logging links, Waterfall Controls): upright two columns of six, sideways one column. The page centres top to bottom when it fits, and scrolls from the top when not.
- **Upright OK/Save and Cancel (2026-10-31, Rob):** in the ← Back row at the right, in Station and Settings. Settings row order: ← Back, ⚙, Save, Cancel. Sideways unchanged.
- **OK / Cancel in Pages (2026-10-31, Rob):** in the Station screen, sideways Pages layout only, they sit at the right of the ← Back row (`barOnTop` in `Js8SettingsFragment`). PC and FT8Call keep them at the bottom. Upright moved them to the ← Back row too.
- **No tab swiping (2026-10-31, Rob):** the Swipe layout changes screens only with its five buttons (Header, Activity, Waterfall, Inbox, Station). `Js8PagerLayout` has no touch handling now. **Sideways layout:** now lists it as **Pages** (Rob, 2026-10-31); the saved value stays `swipe`, and older notes here still say Swipe. Test trap: `adb input swipe` starting within about 100 px of the screen's side edge is Android's Back gesture and leaves the app.
- **PC comparison batch (2026-10-31, tested on S22-Fresh, no radio):** seen working: JS8 60 send (4 s frames), Autoreply Confirmation Yes and No, Idle Timeout box at 1 minute and OK puts AUTO back, HB rate limit (second heartbeat within 55 minutes adds W8JJK to the Never acknowledge list), Restore Previous Message, press-and-hold menus (Band Activity, Typing Box, Message Window, waterfall, column headers), Sort By lists, Show Columns, Directed menu, File / View / Help / Configurations menus, View > Show panels sideways (hide and restore), Configurations Clone and Switch To, Save As picker opens, Suggest word choices with underline. `js8cfg_spellcheck` default set to true (PC).
- **Second test pass (2026-10-31, S22-Fresh, fake rigctld on the PC, no radio):** all passed: Clone Into, Rename, Reset, Delete; Power (300 = gain 0.032, 30 dB); Remember power by band (20m / 40m); Tx delay; Hold PTT (one key-down for the whole message); Heartbeat anywhere; Poll Interval; Frequency table Insert / Delete / Reset; Notifications Select / Test / Clear (Test sound not listened to); DIRECTED.TXT (needs Write log files, same as the PC); Missing Frame Character Indicator; UI colours; sending without a callsign (identify=false); FT8Call panels; sideways Offset lock; Display tab in PC and Swipe.
- **Fixed in that pass:** Poll Interval now reads the rig on its timer (it never did); a rig read that moves the dial now counts as a band change (Remember power by band follows it); PTT lead = Tx delay + the speed's start delay (was a fixed 500 ms); FT8Call header offset follows the real offset (stayed at 1500); Sound File box shows the file name (showed msf:1000000024).
- Test trap (2026-10-31): `adb shell input text` can lose the end of a long text sideways; the app sends what the box holds. `adb logcat -b crash` while running as the app raised Android's "Allow Easy JS8 to access all device logs?" box; the app does not read logs.
- **Need a real radio:** CAT button, Monitor returns to last used frequency, Handshake, Force Control Lines, Transmit Audio Source, Slope / Intercept, Channels, PTT Port.
- HB (timed heartbeats) and ACK (heartbeat answers) not tested with real transmitting;
  debug decode injection doesn't reach the engine's auto-reply code.
- Fixed this session: the decoder never listened for JS8 Slow (JS8Android passed speed numbers
  as decoder bits). The engine now starts with all four speeds (its timetable can only be
  narrowed later) and `configuredRxSubmodes()` narrows it for MULTI.
- **Keep decoded messages after restart** (Phone) does nothing visible; not a PC setting, left alone (activity lists are kept by the PC's own Reset ... at startup checkbox).
- **Checked against the code 2026-10-31:** CQ press-and-hold repeat menu built; Swipe tab 5 says Station.
- **PTT Method, Test CAT, Test PTT (2026-10-30, Rob):** `js8cfg_ptt_method` now read by `setRigPtt` (PC default VOX). Hamlib: CAT / VOX (no key command) / DTR or RTS on the rig's own serial port (PC's separate PTT Port not built). Network: VOX = no key command, anything else = CAT. RTS rig: RTS, or DTR if picked. truSDX, QMX, UV-Pro always key over their own link. **A Hamlib or network rig left on the default VOX no longer keys by CAT.** Test CAT saves the Radio page (Cancel doesn't undo that), restarts the engine to reopen the rig, 15 s, green / red; RX put back as it was unless the rig failed (the engine won't start without its rig, so RX goes off). Test PTT red while keyed; released by the button, leaving the Radio page, or 30 s (Easy JS8's safety); greyed for Rig None and VOX. Checked on S22-Fresh with a stand-in rigctld on the PC (commands logged): T 1 / T 0 from Test PTT, 30 s release, ← Back, CQ with CAT, no T with VOX, Test CAT green, red with no server, with RX off. Not tested: a real radio, Hamlib serial, DTR / RTS lines, truSDX / QMX / UV-Pro, sideways, Swipe.
- **Callsign lists (2026-10-30):** autoreply allow / block, heartbeat and spot lists read by the service. Autoreply and heartbeat lists tested (2026-10-31: K4RDX on the list gets no ACK, W1AW gets one). Spot list not run: it would send false spots to the real PSK Reporter; it uses the same `isOnCallList` check.
- **Split Operation (2026-10-31):** `js8cfg_split` used. PC formula: XIT = (offset / 500) * 500 - 1500, TX audio = offset - XIT, TX dial = dial + XIT. Fake It sets the dial before key-on and back after key-off. Rig: network `S 1 VFOB` + `I`, Hamlib `nativeSetSplit`, split off after key-off (PC leaves it on). truSDX and QMX use Fake It for both. Tested on a stand-in rigctld at 700 and 2300 Hz; not on a radio; Hamlib split not tested; VFO B mode not set.
- **Notifications (2026-10-31):** `tryNotify` in the service plays the phone's notification sound. PC events all fire in tests, call_old checked 2026-10-31 with a logged call (once per call). Sound not listened to.
- **UI fonts (2026-10-31):** Table, Received, Transmitted, Composition sizes. 10 pt = the built size. Applied on the main fragment, the same four places as the PC (`UI_Constructor.cpp` 390-411). Checked 2026-10-31 sideways in PC mode with Table 15, Received 12, Transmitted 18, Composition 15; Swipe and FT8Call not looked at.
- **Frequency Schedule (2026-10-31):** `js8cfg_schedule`, lines hz|HH:MM|HH:MM|description. Station > Frequencies: Insert ..., Delete, Switch to Frequency Now. `tryBandHop` in the service every 15 s, needs the service running. Box with 30 s countdown lives in `MainActivity` (2026-10-31), so it shows over every screen and comes back after a rotation or a return to the app. Not started while a message is queued or going out (PC isMessageQueuedForTransmit; `JS8EngineService.messageQueued`, set from TransmitViewModel). Checked on S22-Fresh, no rig: over Activity and Settings, through a rotation, Cancel keeps the frequency, 30 s runs out and changes it, a long message spanning the start time held the box until it finished. OK button not tapped (same call as the 30 s run-out). Service restart forgets a Cancel (PC restart too).
- **Last Tx (2026-10-31):** PC `last_tx_label`: `js8_status_blank` shows "Last Tx: " + the last frame that finished, in every layout (`Js8ActivityViewModel.lastTx`). Seen in Swipe sideways ("Last Tx: LAST TX" for "HELLO LAST TX"). Box grows with its text, except FT8Call (160 dp, cut off). Emptied by an app restart, as the PC.
- **Header arrows (2026-10-31):** sideways ▲▼ move the dial 250 Hz (PC). Tested without a rig.
- **Erase ALL.TXT / Erase js8call_log.adi (2026-10-31):** Settings > Log. ALL.TXT on the phone = js8call-log.txt and js8call-log.1.txt. adi tested; js8call-log.txt erase ran with no file to delete.
- Waterfall Controls → Display tab built; still untested with real JS8 signals: decode brackets,
  Cumulative level, Avg N.
- Halt / TUNE / transmit / SWL blocking not tested with a radio — test on a dummy load first.
- Swipe Activity screen: Status Bar row is wider than the screen on purpose (Rob, 2026-10-20: Last Tx runs off the right edge, the row scrolls); seen 2026-10-31, left as it is.

## Audit work state (2026-10-31)

- `AUDIT-3.0.3.md` (2026-11-01): 0 open. Nothing committed. The 17 last items and the listed full test pass were seen on S22-Fresh: upright, PC, Pages, FT8Call. Older ticks outside that test list were not all rerun.
- Fixed during the test pass: multi-row Delete in the Inbox did nothing (selection cleared before it was read); unticking **Automatically switch bands / frequencies at specific times of day** greyed the schedule only after reopening the page (the page now redraws and jumps to the top).
- Not proven: real FLRig, DX Lab Suite Commander, Ham Radio Deluxe and any radio; fake servers only (scratchpad `fakes.py`, ports 4599, 52002, 7809). Log QSO Start/End word exclusion and Comments as the double-tap target not run.
- **Where it stands (2026-11-01, end of session):** branch `easy-js8`, all audit work uncommitted in the working copy; commit only when Rob says, push only to `fork`. Waiting on Rob: whether the **Message Window** box on the Log page stays. Then real FLRig, DX Lab Suite Commander, Ham Radio Deluxe, then a real radio on a dummy load.
- Small faults left: **Secondary Highlight Background** button on Settings > UI has its second line cut off; Inbox Date column clips the last digit on bold rows upright; Frequencies page jumps to the top when the schedule box is ticked.
- Test helpers from this session are in `C:\Users\Robert\AppData\Local\Temp\claude\E--new-w3bguru-websites-easy-js8\3f7d8426-1099-44c1-bd68-34b39530ba8f\scratchpad`: `u.py`, `inj.py`, `sig.py`, `t.py`, `fakes.py`, `sub.py`. S22-Fresh now has rig None and network on; `psk_reporter` is on, with test values left in place.
- Test notes: my scroll swipes drag the upright dividers; delete `js8cfg_up_split_*` to reset. S22-Fresh closed once during testing, cause unknown, no crash record. Debug audio feed: ACTION_DEBUG_JS8_PCM, debug builds only.
- Test paths: fake rig `C:\Users\Robert\AppData\Local\Temp\claude\E--new-w3bguru-websites-easy-js8\99ccad85-68d1-4545-83b4-3b349ad7f132\scratchpad\fakerig.py` (PC port 4599, argument = seconds; app host 10.0.2.2); PC source `...\scratchpad\pc`; S22-Fresh saved prefs `build-env\test\out\prefs.bak.xml`. Wait for rotation before tapping. Git Bash: `export MSYS_NO_PATHCONV=1` before adb paths.
- ALL.TXT (2026-11-01): `MessageLogWriter.kt` writes the PC lines, no rotation; old `js8call-log.txt` is left where it is. The frame column holds the first 12 decoded characters because the app has no raw frame. Received lines not yet seen: injected decodes bypass that path.
- Rig Control Error box tested with a fake rigctld on the PC, port 4599: scratchpad script, S22-Fresh prefs restored after.
- Status label shows "Tx: <typed text>", not the frame being sent; "Decoding" not added.
- Decoder: PC 3.0.3 frequency and timing tracking, whitening with LLR erasure, soft combining and LDPC feedback are in `core/src/decoder/` (`FrequencyTracker.*`, `whitening_processor.h`, `soft_combiner.h`, `ldpc_feedback.h`: PC files with Qt removed, environment switches at PC defaults).
- Decoder test (made-up signals, 60 to 100 frames per case, run on S22-Fresh with a test program, 2026-10-31): single frames 1 to 3 of 60 fewer than the old decoder at -18 to -20 dB, one frame repeated 4 times 15 of 60 against 11, CPU about 30% more. Plain noise only, no real HF audio, no phone CPU figure.
- Injected MSG tests need a checksum over the whole message, for relay including the destination: `K4RDX HI THERE`.
- RX.DIRECTED and DIRECTED.TXT: buffered commands now wait for the last frame and checksum. DIRECTED.TXT needs `log_messages_to_file` on.
- Decided: **File > Station…** stays (Rob, 2026-10-19). **About** stays, it opens the Easy JS8 About. **Directed to CALL** falls back to **Directed** where the button is too narrow. Send shows Send, Ready, Sending with no seconds yet.
- Rob, 2026-10-31: come back to the decoder stages; they are committed, the question of keeping them is open until they are tried on real signals.
- Lines 404-406 above are out of date, see audit section 15.

## Test pass state (2026-11-02, 21:30)

Read `TEST-PLAN.md` and `TEST-CHECKLIST.md` for the steps and every result. Phone and real radio stay last.

**Checklist count.** 988 rows: all done twice, 0 Failed. 379 cells are N/A; 359 of them are sideways copies of H, I, K, L, M, N rows ("Upright only (TEST-PLAN One layout)").

**U rows (real networks), Rob said use VA3OSO.** `ureal.py` with `realrelay.py` running (stop `fakespot.py` first, both use UDP 50000). The relay passes TCP 127.0.0.1:14581 to rotate.aprs2.net:14580 and UDP 50000 to spot.js8call.com, logs both to `realrelay.log`, and watches APRS-IS read-only as EJS8TEST for packets from VA3OSO. The app logs in as APJ8CL (as JS8Call does) and gets "verified"; an injected `VA3OSO: @APRSIS GRID EN94MN` came back on the APRS-IS feed as `VA3OSO>APJ8CL,qAS,VA3OSO:=4432.50N/08100.00WG#JS8 14.079500MHz -05dB`; RX.LOCAL with VA3OSO and EN94MN went to spot.js8call.com (JS8NET sends no answer, so delivery is not proven). Each run sent one APRS position and one RX.DIRECTED to JS8NET for VA3OSO.

**Old Failed rows.** S07, Q10, E36, H28, H37 were test faults ("corrected check"). J04U is N/A: no Offset group upright by design. H36P was an app fault, fixed: the PC and FT8Call grab strips covered the Typing Box (`Js8LineDividers.kt`, `Js8PcSplitters.kt`). Downside: inside the Typing Box only its top and bottom 10 PC dp grab the dividers.

**Fixed 2026-11-03 (Rob).** The Settings **Reset Frame Sizes** button now also clears the PC and FT8Call sizes (`Js8PcSplitters.clear`, also used by **View > Reset Frame Sizes**). One tap resets all four layouts; the dividers move back when Settings closes. Checked with `ui12.py` in PC and FT8Call twice, with screenshots, and I24 / I25 rerun twice in PC and Pages.

**App code changed, uncommitted.** The Typing Box fix above, the Reset Frame Sizes fix. `JS8EngineService.kt` debug decode hook takes `--ef quality` (for A13; debug receiver only).

**Weak passes.** H29, H30 and J rows that only reach a control prove it is on screen. J28 to J30 passed from pictures (`shots/jlook_*.png`). O08 measures only the difference between two Tx delays (0.39 to 0.40 s for 0.4 s); the emulator clock is about 1 s off the PC clock. Pictures show the clock with "(+3530ms)" drift left by the auto-drift tests.

**T rows (JS8Call on the PC).** `tlink.py` runs JS8Call 3.0.2 as K4PCT with `--rig-name ELINK`; its profile is `%LOCALAPPDATA%\JS8Call - ELINK\` and `JS8Call - ELINK.ini`, built by `pcprofile.py` from Rob's `JS8Call.ini` (only read, never changed). No rig, no PTT port, every reporting network off, API on TCP 2443. Audio: JS8Call hears VBMatrix Out 4 and plays to VBMatrix In 8; the script records VBMatrix Out 8, cuts each slot, feeds it to the app with DebugJs8Receiver, and plays the app's TX.FRAME tones into VBMatrix In 4. About 1090 s a run.

**Test scripts added.** `air12.py` to `air14.py`, `ui10.py`, `ui11.py`, `tlink.py`, `pcprofile.py`, run scripts `air13run.sh`, `air14run.sh`, `tlrun.sh`, `step7.sh`, `step8.sh`, `step8b.sh`, `j13.sh`. `fakes.py` logs milliseconds; `fakepsk.py` logs the whole packet. Run times in `build-env/test/lib/timing.log`.

**Emulator.** Check `dumpsys gfxinfo com.easyjs8.app` "50th gpu percentile" before each long run. At 4950 ms restart S22-Fresh; it happened twice today. The first start after a kill fails, the second works.

**Test traps found.** `js8cfg_wf_center` must be an int: a string crashes the app on start. `js8cfg_api_dynamic_info` true overrides `my_status`. `psk_reporter` must be on for APRS and for RX.SPOT. Injected decodes never make a spot report; Q07, R11, R12 play a real frame. `js8cfg_heartbeat_anywhere` left on breaks E18. The PC heartbeat slot pick is random, as in JS8Call.

**Stand-ins.** `fakes.py`, `fakeaprs.py`, `fakepsk.py`, and `fakespot.py` may still be running on the PC. Nothing from today is committed.

## Test pass state (2026-11-03)

**Checklist count.** 1,007 rows: all passed twice or are N/A, 0 Failed. W19 (real Hamlib rigctld) passed at 18:16 with `rigctld.exe` started by Rob. 35 cells are N/A, none of them "Upright only (TEST-PLAN One layout)" any more: step 16 ran every sideways copy twice, one layout at a time, with `side16.sh <run> <P|G|F> <script> <limit s>` (`need.py` picks the rows left, `side.py` patches the upright scripts for the layout).

**W rows.** W01 to W18 passed twice: `wlink.py` (W01 to W05), `tlink2.py` (W07 to W09), `wui.py` (W06, W10 to W18). Their result files name the rows with the layout letter (W06U), so they were copied onto the checklist by hand in step 17.

**App fixes (2026-11-03, uncommitted).**
- Signal meter value held to 0 to 90 dB (`status.powerDb.coerceIn`).
- RX and TX at startup work again after Back closes the app: `MainActivity.onStop` calls `Js8MainFragment.appClosed()` when finishing (W12).
- Message Window press-and-hold menu opens at the press point, as the Band Activity row menus do (`pressAnchor` in `Js8MainFragment`). Sideways it had only two rows of room above the Message Window, so Clear needed a scroll (H34P). All 6 items show in all four layouts; pictures `shots/d1_menu_U/P/G/F.png`.
- AUTO at startup as the PC (Rob, "just do what the program does"): Station > **Turn autoreply on at startup** ticked starts AUTO on (with a callsign and grid), unticked starts it off even if it was left on (UI_Constructor.cpp 691). A new install starts ticked (PC default). Replaces the 2026-10-22 rule "unticked = AUTO as left". S05 now checks both.

**Test script fixes for sideways (step 16).** Gestures subtract the app window's origin (camera cutout, x 136); swipes kept away from the Save / OK bar; PC and FT8Call reach the Inbox through View > **Show Message Inbox...**; Settings and Station scroll more times sideways; dialog fields scrolled into view before typing. H28 in FT8Call checks no Freq or Auto Reply (FT8Call's bar has none, `js8_status_bar_ft8call.xml`). M16 takes a screenshot when it fails: M16F failed once in run 2, cause not known (no screenshot then), passed in a trial and on retry. `ui7.py` line endings put back to LF.

**Test traps found.** The **New message from …** notification banner covers the PC menu bar for about 5 s; `ui8.py` goes Home and waits when a tap is taken. In `ui1.py` the Settings (L) and menu (N) sections record every row whatever `JS8_ROWS` says; rerun H rows with section `H` only. S22-Fresh slowed to 4950 ms frames twice today (14:29, 16:24) and its Android system died once (12:31); a restart fixed each.

**Seen, not changed.** On Station > Audio the bottom edge of the **Remember power settings by band** box is cut off (the page scrolls a little).

**Backups.** Checklist before step 16 and step 17, and the result files step 17 overwrote: `C:\Users\Robert\AppData\Local\Temp\claude\E--new-w3bguru-websites-easy-js8\f8df57d0-2324-45f1-b508-d9d9199b79c9\scratchpad\` (`TEST-CHECKLIST.before-step16.md`, `results-before-step17\`).

## Build (Windows, Git Bash, folder `E:\new-w3bguru-websites\easy js8`)

Docker Desktop must be running. First time only: `docker build -t easyjs8-build build-env`

```
build-env/test/docker-build.sh
```

Uses volumes `easyjs8-gradle`, `easyjs8-android` (debug signing key — keep it, or updates won't
install over the last build) and `easyjs8-ndk` (avoids a 600 MB NDK download every build).
APK: `android/app/build/outputs/apk/debug/app-debug.apk`. Details: `build-env/build.cmd.txt`.

## Test on the emulator

- **Test emulator: AVD S22-Fresh = `emulator-5600`** (Rob, 2026-10-21: "S22 fresh is the one"). Same screen and
  Android as S22 (1080×2340, 480 dpi). Start: `C:\Users\Robert\AppData\Local\Android\Sdk\emulator\emulator.exe -avd S22-Fresh -no-snapshot -port 5600`,
  close: `adb -s emulator-5600 emu kill`. Check the name before installing (`adb -s emulator-5600 emu avd name`).
  Test callsign VE3TST.
- **S22 is retired**: kept on disk, closed, not used (the Easy FT8 session kept installing onto it). Earlier
  "Tested on S22" notes in this file are from it.
- Other projects' emulators (EasyFT8, EasyWEFAX, EasyAPRS) are never touched.
- `build-env/test/run.sh` and `inject.sh` use `-s emulator-5600` (S22-Fresh) since 2026-10-21.
- S22-Fresh was made 2026-10-21 for brand-new-install tests. First test: a fresh install opens Station Settings; Station Status shows IDLE <MYIDLE> VERSION <MYVERSION>
  and the first OK saves it.
- Saved > **APRS GRID** (2026-10-21, Rob): no page any more; sends "@APRSIS GRID <saved grid>" like a saved
  message (alert if no valid grid). Tested on S22-Fresh: "VE3TST: @APRSIS GRID CM87WK91" in the Message Window.
- Station > Radio > **Rig:** list has a search box (2026-10-21, Rob): matches any part of the name, ignoring case,
  spaces and dashes (`searchableChoice`). Checked on S22-Fresh: Hamlib list loads, "7300" -> IC-7300 / IC-7300MK2,
  "yaesu" -> Yaesu rigs, a pick lands in the box.
- Upright (2026-10-22, Rob): Station > Radio **Poll Interval** box 90 dp; Waterfall Controls QSY | Center,
  Palette | Adjust..., Current | Smooth side by side (`Js8WaterfallControls.fitUpright` sideBySide). Sideways unchanged.
  Checked on S22-Fresh.
- Every transmission shows in the Typing Box (2026-10-21, Rob: "all messages do it"): heartbeats, ACKs, AUTO
  replies, CQ timer go into the empty box (text without "CALL: ", from EXTRA_TX_FRAME_FULL_TEXT), struck out
  part by part, emptied at the end; typed text is never replaced (TypedTx.auto, typingBoxEmpty). Checked on
  S22-Fresh: HB button -> "@HB HEARTBEAT CM87" struck out, box emptied. AUTO reply checked too: injected
  "K4RDX: VE3TST SNR?" -> "K4RDX SNR -03" in the box, struck out. (A first try got no reply because AUTO was off:
  "Turn autoreply on at startup" unticked switches AUTO off at each app start, as the PC.)
- RX / TX at startup (2026-10-21): Receiver (RX) off at startup and Transmitter (TX) off at startup were never
  read, so RX stayed off after every fresh start. Now once per app start (Js8MainFragment, startupRxTxDone), as the
  PC (mainwindow.cpp 7761): RX starts unless RX off is ticked, TX is set on / off from TX off. Checked on S22-Fresh
  (both cases) and S22 (Rob closed and reopened: RX came on). Runs once per app process: closing in a way that
  leaves the process running (back button?) would skip it; not tested.
- Typing Box strike-out (2026-10-21, Rob): the count left out the "CALLSIGN: " the first part starts with, so it
  ran 8 characters ahead (short messages crossed out at once). Fixed in JS8EngineService.broadcastTxFrame.
  Checked on S22-Fresh: APRS GRID part 1 strikes "@APRSIS GRID", part 2 "CM87WK91"; Message Window part by part.
- Script traps (2026-10-31): `adb shell input keyevent 4` closes the app when no keyboard is up, and that stops the service. A swipe starting within about 150 px of the right edge is Android's Back. Sideways, taps don't line up with screenshot positions by 136 px (camera cutout bar).
- `build-env/test/run.sh <name> install` installs, launches, saves `build-env/test/out/<name>.png`.
  `ROT=1 run.sh <name>` = sideways first (`ROT=0` upright). Rob may rotate the window by hand,
  so always pass ROT.
- Test decodes: `build-env/test/inject.sh "<text>" <offset Hz> <type> [snr]`
  (type bits: 1 first frame, 2 last frame, 4 data; 3 = single frame).
- Gestures the emulator can't send (pinch, double-tap, two-finger drag), debug builds only:
  `adb -s emulator-5554 shell am broadcast -n com.easyjs8.app/com.js8call.example.debug.DebugGestureReceiver --es gesture pinch --ef x 700 --ef y 300 --ef factor 2`
  (also `doubletap`, `drag` with `--ef dx/dy --ei fingers 2`). Pinch start span must be large (code uses 300 px).
- Settings file: `adb -s emulator-5554 shell "run-as com.easyjs8.app cat shared_prefs/com.easyjs8.app_preferences.xml"`
- Tips: scroll the upright page by dragging the header (a drag on the Typing Box becomes
  keyboard swipe-typing). `adb emu geo fix` positions arrive late; the emulator's built-in
  position is Mountain View (CM87WK91). The emulator is short on memory; its System UI can freeze
  ("System UI isn't responding" → Wait). `uiautomator dump` only lists on-screen views.
- Test values (callsign, grid, frequency) on the emulator don't matter; no need to restore them.
- **Test traffic** (fills Band / Call Activity; Rob asked for it to stay on while tweaking lists):
  run in the background from the project folder, every 60 s:
  `while true; do T=build-env/test/inject.sh; $T "VE3ABC: @ALLCALL CQ CQ CQ FN03" 620 3 -8; $T "W1AW: VE3KTB HW CPY?" 745 3 -14; $T "K4RDX: @ALLCALL CQ CQ FM17" 860 3 -3; $T "VA3TOM: W8JJK SNR -11" 985 3 -11; $T "N0QBF: @ALLCALL CQ CQ CQ EN34" 1105 3 -19; $T "VE7XYZ: KC1ABC GRID?" 1230 3 -6; $T "W8JJK: VA3TOM SNR -15" 1355 3 -15; $T "KC1ABC: VE7XYZ GRID FN42" 1480 3 -9; $T "VE3KTB: W1AW FB OM TNX 73" 1605 3 -2; $T "AA5BC: @ALLCALL CQ CQ EM12" 1730 3 -21; $T "VA2PQ: N0QBF INFO?" 1855 3 -12; $T "K9ZZ: @APRSIS GRID EN61" 1980 3 -7; $T "VE1LU: @ALLCALL CQ CQ CQ FN74" 2105 3 -16; $T "WB6TX: AA5BC QSL?" 2230 3 -4; sleep 60; done`
  None of these are addressed to VA3OSO, so nothing auto-replies.
- Rob also uses S22 by hand: don't type into the emulator while he is testing, and if a
  screenshot looks wrong, ask before assuming. Easy FT8 screenshots (DX Call, Tx even/1st, FT8
  in the status bar) belong to the other project.

## Reference material

- PC screenshots: `docs/reference/pc-main-window-3.0.2.png`, `docs/reference/pc-settings-window.png`.
- PC source 3.0.3: `git clone --depth 1 --branch v3.0.3 https://github.com/JS8Call-improved/JS8Call-improved.git`
  Key files: `JS8_UI/styles.h`, `mainwindow.ui`, `mainwindow.cpp`, `Configuration.ui/.cpp`,
  `JS8_Mainwindow/*.cpp` (processDecodeEvent, displayBandActivity, displayCallActivity,
  processRxActivity, processCommandActivity, buildQueryMenu), `JS8_Main/CPlotter.cpp` (waterfall),
  `JS8_Include/Maidenhead.h` (grid rules), `JS8_Mode/JS8Submode.cpp` (speeds).
- JS8Call is installed on Rob's PC: `C:\Program Files\JS8Call` (3.0.2).

## Working with Rob

Rob's rules are in his global CLAUDE.md (start replies "You're my boy Blue!", no writes until
he types LETS GO, check work visually). Answer only what he asked about; he describes layouts
from the phone's point of view.
- **Don't ask sideways questions during upright work** — it loses him. Sideways waits until he raises it.
- One question at a time, short. A small text mockup of the screen works better than paragraphs.
- When he repeats himself, take his words literally (e.g. "File, Station") instead of offering options again.
- Research before answering (PC source, his captures, the engine code); he notices guesses.

- **Header mode button (2026-10-31, Rob):** every design: RX TX mode / SPOT LOG Settings TUNE. `js8_btn_mode` = PC updateModeButtonText (`renderModeButton`), fixed size, text shrinks to fit. Tap = PC menuModeJS8 (`showModeMenu`), applied at once, same prefs as the Settings window. Speeds grey while a message is queued or sent. `js8_btn_settings` opens Settings. PC header buttons start at 700 dp, callsign block moved to 358 dp; FT8Call right box 252 dp, middle box 665 dp (also in `build-env/gen_pc_layout.py`).
- **Message Window upright (2026-10-31, Rob):** drags claimed at finger down, the page never moves. Sideways unchanged.
