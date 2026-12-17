# Menu / screen audit — original layout vs. SDL port

Every interactive menu and menu-like screen reachable from the original
executable (`re/oregon_annotated.asm`) is listed below.  The audit records the
original drawing path, decoration/image source and text coordinates; the
`status` column says whether the C++/SDL implementation now follows it.

Decoration helpers shared by many screens:

- **Ornament frame** — `0x10490:0x1df2(top,bottom)` blits the `BANNER.PCC`
  crop `DS:0xc68 = (0,36,306,19)` at X=8, Y=top and Y=bottom.  It also sets
  `DS:0x1582=top+19` and `DS:0x1584=bottom`.  `0x10490:0x1e43` then clears the
  content viewport `(0,1582)-(319,1584)` between the strips.  `0x10490:0x155e`
  is `setviewport(x1,y1,x2,y2,clip=1); clearviewport();` used to clear a
  rectangular region (e.g. bottom panel over FAMILY.PCC).
- **Text** — `0x10490:0x1855(X,Y,string)` splits Pascal strings on `\`,
  9 px line pitch; it stores the final next-line Y in `DS:0x157c`, the start X
  in `DS:0x157a`, and the end-of-last-line cursor in `DS:0x157e/DS:0x1580`.
  `0x10490:0x1938` word-wraps to a pixel width; `0x10490:0x1b3c` centers a
  string around X=160.
- **Prompt** — `DS:0x684 = "What is your choice? "` is drawn by `0x1855` at
  the screen's menu origin (usually X=36 or 26, bottom Y=152/192/etc.).
- **Input** — numeric choices use `0x10490:0xd95` / `0x180b`; names use
  `0x10490:0xd95` with allow lists and `0x10490:0x155e` input-box clears.

| Screen / menu | Original code & decorations | Original layout (strings/coords) | Status in this port |
|---|---|---|---|
| Startup MECC logo | `0x10490:0x45ce`, `0x418c`, `0x182e0:0x12b1`, `LOGO.256` / `LOGO.004` | PCX reveal scanlines, 100 INT 1Ch ticks or key; VGA LOGO.256/PAL.256 and CGA LOGO.004 mode-4 palette (`cga` arg) | Implemented (verified VGA timing; CGA palette path) |
| Main menu (incl. sound toggle page) | `0x00000:0x134`, `0x10490:0x2be1`; `BANNER.PCC` crops `(0,0,306,29)` at (8,0), `(0,36,306,19)` at (8,30)/(8,165) | Text at (36,63), sound state (164,108), rest/prompt from Y=117, cursor (204,144) | **Exact** |
| Main menu → Learn about the trail | `0xc6b0:0x51b`; keeps main BANNER/ornament backdrop | Pages at `0x1582+0x12/0x1c` (X=36), centered Control-S/Esc headings, credits Y=70..160 | **Implemented from original strings/coords** (pages 1-4 + info/credits) |
| Occupation selection | `0xd080:0x1f2`; `1df2(0,170)` ornaments; `FAMILY` not here | String (36,37) + dynamic “Find out the differences…”; prompt (36, finalY); advice overlay `0xd080:0x2dc` at (36,34) | **Exact** |
| Wagon leader name | `0xd080:0x4d0`; `FAMILY.PCC` at (0,0), `155e(0,119,319,199)` clears bottom, input box clear via `155e` | Prompt (34,119), typed name cursor at end of line 2, allow list `"A-Za-z '.-"` max 10 | **FAMILY image + prompt/input positions implemented** |
| Four other names | `0xd080:0x4d0`/`0x32e`; FAMILY image retained | Prompt (0,119), numbered list `"1. \\2. ..."` at (1,144), name column X=25, Y=144..180 | **FAMILY image + prompt/list positions implemented** (single comma-separated entry line rather than per-slot editor) |
| “Are these names correct?” | `0xd080:0x4d0` at 0x6ff; `155e(0,189,319,199)` clears bottom | Prompt `(0,192)`, Y/N via `0x1bb3`, change-name list at (1,144) | Approximate (uses generic yes/no + text) |
| Month to leave | `0xd080:0xa4f`; `1df2(0,181)` ornaments | Prompt text (36,34), list + prompt from stored Y (items Y=88..133, prompt Y=160) | **Exact** |
| Month advice | `0xd080:0xaee`; `1df2(0,170)` ornaments | Heading (36,37), body from saved cursor | **Exact strings/coords** |
| Store introduction | `0xd080:0xcff`; `1df2(20,170)` ornaments, `1e43` inner clear, `SUPPLIES.PCC` crop (200,0,48,109) at (0,52) | Screen 1 wrap 260px at (30,82) with `$D.CC` cash (0x2ccc flag 0); screen 2 wrap 270px at (24,90); screen 3 Matt greeting at (36,20), list 1 at (83,80), clear (75,66)-(319,191) and list 2 at (83,64), then `155e` clears (75,47)-(319,191) and (0,0)-(319,47) | **Exact** |
| Matt's General Store main | `0xd080:0x1938`; `SUPPLIES.PCC` left portrait preserved, `155e(75,0,319,199)` clears right area, color-40 bars `(75,0)-(319,2)`, `(75,43)-(319,45)`, `(75,98)-(319,100)` | Title (99,6), date (175,33), items 1-5 at X=85 Y=51..87 with padded `$D.CC` prices at X=225, `Total bill` / `Amount you have` labels at (85,105), amounts at (225,105), wrapped prompt at (93,142), input cursor (197,160) for `buy?` / (221,160) for `change?`, SPACE leaves; oxen-missing and insufficient-cash clears/messages at (85,130) before redraw | **Exact** |
| Store item purchase prompts | `0xd080:0xf5b/0x1122/0x12f0/0x13e7/0x14be/0x16ad`; overlay keeps top title/bar and redraws `Bill so far` at (85,191) | Exact SUPPLIES crops (oxen 163,131; food 160,148; clothing 160,145; ammo 160,139; parts 160,134), exact prompt strings/coordinates, allowed ranges/lengths (`1-9` max 1, `0-9` max 4/2/1), food >2000 and parts >3 clear/error/wait/Bill-so-far/correct rect then re-ask/clear with original messages | **Exact** |
| Store session wrapper/final screen | `0xd080:0x1e78`; resets supplies/pending bills, clears right area then prints final message at (85,64) | `"Well then, you're ready\\to start.  Good luck!\\You have a long and\\difficult journey ahead\\of you."` over portrait backdrop, SPACE wait | **Exact** |
| Fort trading-post store | `0x7ce0:0x1d3c`, validation `0x7ce0:0x19cf`; snapshots 7 supplies via `0x10490:0x30c8`, restores on leave via `0x318d`; price multipliers by landmark (`0x1d55..0x1e0b`) | Clear black screen; white `bar(86,0,234,23)` header with black centered landmark name Y=3 and date Y=12; `"You may buy:\"` at (0,38); item 1 `"1. Oxen           "` at (20,56) and items 2-8 from Y=65; price column X=164 (`107c` width-5 2-decimal amount + `" per ox/set/box/wheel/axle/tongue/pound"`); lower prompt `"You have $... to spend.\\Which number? "` at (0,135), input at end of line; quantity prompt at (0,160); exact validation order/messages (`You cannot afford that[ many].`, 20 oxen cap, 2000 lb food, 3 wagon part cap wrapped at 270px), clear (0,160)-(319,199) + SPACE wait + bottom prompt redraw; cash deducted per purchase, inventory restored into globals on choosing 8 | **Exact** |
| Management Options | `0xf340:0xfad`; centered title/version, line Y=22, heading Y=27, menu X=26 from Y=53, joystick state end of line 6 | Items 1-8, prompt (26,152) | **Exact** |
| Management erase/joystick dialogs | `0xf340:0x9b/0x264/0x4b3/0x6ec/0x980/0xd54` | Title + separator + exact prompts; erase top ten/tombstones/saved games; joystick toggle/calibration message | **Implemented layouts** |
| Travel status/menu | `0x320:0x3cb3`; white `bar(2,28,310,72)`, black-on-white status at (14,32), white-on-black menu at (2,78)/(32,96..), prompt (2,192) | Exact tables/strings `0x10490:0x2c1e/2d8b/2db7/2dfd/2e2a` | **Exact** |
| Change pace | `0x7ce0:0x24bf`; `1df2(0,170)` ornaments | Centered title Y=27/current Y=36; menu (36,55), dynamic option 4; prompt stored Y; help wrapped at (10,10) with lines | **Exact** |
| Change food rations | `0x7ce0:0x27cf`; `1df2(0,182)` ornaments | Centered title Y=24/current Y=33; menu (36,51) with three dynamic descriptions and prompt | **Exact** |
| Stop to rest prompt | `0x7ce0:0x2950` | Popup window `1e64(55,64,264,93)` over travel screen; prompt “How many days would you\\like to rest? ”, 1-digit 0-9 input, advances calendar day by day redrawing date at (160,9) | **Implemented popup/input/calendar update** |
| River camp/wait | `0x4420:0x1090` | Centered “You camp near the river for a day.” at Y=100, SPACE wait, day advance/date redraw | **Exact text/flow** |
| River crossing menu | `0x4420:0x18bb`; `1df2(22,170)` ornaments; landmark title centered (160,0), date (160,9); description wrapped to 228 px at (36,80); inner clear via `1e43`; status at (4,45), options from stored Y, prompt (4,152) | Weather/width/depth at (4,45), options 1-6 dynamically numbered | **Exact** |
| River “get more information” | `0x4420:0x126f` | Three 228px-wrapped pages at (36,80) about ford/caulk/ferry with SPACE waits | **Exact** |
| River outcomes / ferry / guide offers | `0x4420:0x2be/0x695/0x9ef/0xe2c/0x1321` | Exact Real48 threshold rolls, loss helpers (`0x358f/3426/3325`), FLOAT.PCC crossing animation frame + dynamic outcome popup, ferry/guide prompt text/layout, SPACE waits | **Exact (validated branches)** |
| The Dalles choice | `0x320:0x2ff5`; `1df2(20,170)` ornaments, inner clear, text at (26,55) + prompt | Options 1 float Columbia, 2 Barlow Toll Road; Barlow cost `trunc(oxen+0.5)*0.5+5.0` dollars, exact prompt/decline loop/insufficient-cash message, accepted flow returns to distance popup/motion | **Exact (validated branches)** |
| Barlow toll prompt / raft game | `0x320:0x2ff5` / `0x320:0x31df`, `0x7ce0:0x412e`, `P16.PCC`, `FLOAT.PCC` | Yes/no prompt; P16 backdrop; two SPACE instructions overlays at (38,49)-(282,82) and (34,49)-(284,92) with 300/600 ms restores; exact raft sprites/banks/obstacles/signs/trail, steering, 600/2000/2015/2100 checkpoints, damage popups `(30,50)-(290,61+9*lines)` and all-dead `(62,80)-(258,109)`, 500 ms/1000 ms delays, landing transition to Willamette (17) | **Exact** |
| Trail divides branch menu | `0x320:0x2dbe`; popup window `0x10490:0x1e64(15,67,304,150)` saves background, clears/borders box; text from `[157a]/[157c]` | `"The trail divides here.  You may:\\\\ 1. head for <next>\\ 2. head for <alt>\\ 3. see the map\\\\"` + prompt | Approximate (ornament fallback, correct strings) |
| Arrival / “look around?” | `0x320:0x3a6`; question via yes/no; landmark image `P<n>.PCC` | Prompt `"You are now at <name>.  Would you like to look around? "`; image screen with “Press SPACE BAR to continue” | Approximate (image shown, text layout approximate) |
| Landmark distance message | `0x320:0x655`; `1df2(0,170)` ornaments | “Your party is now past … The next landmark is … away.” | Approximate |
| Supplies screen | `0x320:0x3a82`, `0x10490:0x37d5`; `SUPPLIES.PCC` | Five sprite crops `DS:0xdd0/dc8/db0/db8/dc0` at exact positions; centered `Your Supplies` at (160,10); labels X=90 Y=30..93; values X=222 width-4; money right-aligned X=212; SPACE prompt at (55,191) | **Exact** |
| Map screen | `0x320:0x2d16`/`0x2ab6`; `MAP.PCX` | Native CGA 640x200 MAP.PCX + history/partial-leg double-line route overlay, SPACE prompt | **Exact (validated route/blank cases)** |
| Trade / talk | `0x7ce0:0x11c3`/`0x17eb`; `DIALOGS.REC` C array | Dialogue speaker/text at (12,?); trade yes/no at (36,?) | Approximate (uses raw DIALOGS.REC at runtime) |
| Hunting instructions / game / result | `0x6060:0x3bf`/`0x5ae`/`0x1480`/`0x1968`; `TERRAIN.PCC`, `ANIMALS.PCC`, `HUNTER.PCC` | Exact instructions text/crops, terrain/hunter/animal frame tables, random placement, lanes/spawns/bounce, walk/aim/fire/bullet collision, carcass/obstacles, 565-tick timer, result crop + 240px wrap + meat halving/caps | **Exact** |
| Landmark Top Ten list | `0xc000:0x433`/`0x10490:0x2a47`; `BANNER`/ornament + Top Ten table | Current/Original list headers and rows | Approximate |
| Victory / points | `0x7ce0:0x39a/0x3e78`, `0xc000:0x0` | Congratulation screen, points breakdown, “Press SPACE BAR to continue”, name entry and Top Ten | Approximate |
| Death / epitaph / tombstone | `0x7ce0:0xf37`, `0x7ce0:0xdb9` | Death message, yes/no epitaph, text input, tombstone display | Approximate |
| Save game / continue / erase games | `0xcdb0:0xdf`, `0xd080:0x20ee..0x21fc`, `0x10490:0x1f84/0x202a/0x2110`, `0xf340:0x4b3`; `1df2(20,170)` ornaments | Leaving the Oregon Trail save prompt, 40×143 GAMES.REC slots with scene snapshot Real48 fields, saved-games table (Leader / Current location), no-space erase compaction, slot removal on continue, single/all erase flows, “Your game has been saved.” centered | **Exact record format/flow** |
| Joystick calibration | `0xf340:0x980`; `JOYCAL.REC` | Instructions/prompt screens with readings | Approximate |

## Known remaining gaps

Screens marked **Approximate** still use generic text-input/dialog helpers and
do not yet reproduce every original coordinate, background image overlay,
keyboard prompt or sub-dialog.  In particular yes/no confirmations, branch popup, arrival
image captions, supplies/map/hunting screens and Top Ten tables still need the
same instruction-level transcription applied to the exact screens above.
