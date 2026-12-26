# Converting more of the game to 3D

The game has 425 areas but only 60 art sets, and areas that share a set share the work. The loop:

1. `python3 tools/pipeline.py scan next` visits the next areas on autopilot (or name them: `scan 3.5 7.1`, or `scan all`). Each gets `shots/pipeline/<area>.png`: the original picture beside the 3D one, with doubtful art tiles listed underneath.
2. Look at the pictures. A tile that stands when it should lie (or the reverse) gets one line in `assets/rules.txt`: `tileset tile[-tile] kind [model] [scale]`. No code and no rebuild.
3. Scan that area again, then `python3 tools/pipeline.py ok <area>`.
4. `python3 tools/pipeline.py status` shows how much of the whole game is covered.

**New scenery:** add a shape to `tools/models.py` (original designs only), run `blender -b -P tools/models.py -- "$PWD/assets"`, then use it in a rule: `4d04 29b model boulder 1.02`.

**The four, the champion and the Hall of Fame:** five more grounds in `src/elite.h` (numbers 9 to 13, `HD_LEADER=9..13` opens one anywhere), each with one great moment at `EL_PEAK`; the hall in `src/hall.h`, its list in `src/hallui.h`. The original's own hall screens run hidden and quickly behind our last picture (`hallHurry`), because they save the game.

**The leaders' grounds:** the room in `src/arena.h`, floor and edge in `src/gyms.h`, scenery, light and effects in `src/leaders.h`. Shapes: `blender -b -P tools/leaders.py -- "$PWD/assets" [names]` (7 seconds; a colour above 1 shines by itself). `HD_LEADER=1..8` opens that ground against any trainer, `0` none.

**Tests**
- `./build/hd2d --state X.state --mute --size 480x320 --soak 3000 --shot out.bmp` plays at random for 3,000 frames and reports drawing errors, slow frames, long dark stretches and camera errors. All error counts must be 0.
- `./build/hd2d --state X.state --mute --size 1280x800 --bench 3` measures speed. The number is seconds, and the size is in points (double in pixels). Run one at a time.
- `tools/shapes.sh` draws the phone shapes on the Mac; `HD_ARENA=0..3` forces a battle scene.
- `tools/ground.py` draws a fight in all four places at the phone's real sizes and margins and looks for stripes across the ground and for sky where ground should be (10 seconds, part of `all.sh`). The first version of the shading had 95 dark rows on the closed phone; nobody had looked at a fight at that size.
- `tools/simapp.sh` builds the iPhone app and installs exactly that build on the simulated Duo. Always use it: installing by search once picked yesterday's app, and the pictures proved nothing.
- `tools/home.sh state` presses the app's "Main screen" in the simulated Duo and pictures the question, the menu, the title and the way back.
- `tools/duo.sh sheet state [keys]` really folds the simulated Duo through all five postures.
- Free walk (`src/free.h`): `check.py loose AREAS --frames=1500`, scenes `loose*`; `HD_LOOSE=1` before any check plays it with the free walk; `HD_FTRACE=1` prints every frame. `check.py folk AREAS --frames=1500`: the same walk, drawn, watching everybody else: `trembles` (the original lets them stand, ours moves them), `leaps`, `shakes`; `HD_STALE=1` brings the trembling of build 17 back.
- Nobody inside the furniture (`src/bodies.h`): the squares of the game say where one may walk, but the drawings reach into them. While an area is laid out, every upright face that looks towards us is noted (`frontsOf`), and the free walk and the fights keep in front of it (`bodyIn`). What stays open on purpose: the middle of a square one can walk through from behind, and the lane at .88 where the original's own hero stands. `check.py lean AREAS` leans the hero against everything in eight directions and counts how much of the feet is hidden by what stands on that very square: finding `inside`. `HD_NOBODIES=1` brings the fault back, `HD_FRONTS=x,y` prints the faces around a square.
- Pictures the game lays on its own windows (a creature to choose, a fossil, the arrows of a list) are sprites of priority 0. The modern look draws its plates over the window area, so they must go back on top: `hudPics`, `mdPics`. Scene command `shows [dots]`; `HD_NOPICS=1` brings the empty window back.

**Repairing a drawing, fast (since 2026-12-23)**
1. Write several versions of the rule into one file: `== name`, then rule lines (`- line` takes an existing line out).
2. `python3 tools/try.py FILE AREA:x,y[,size] …` draws the original, the present state and every version side by side (`shots/try/sheet.png`, about 3 seconds for three versions) and says in words which findings are new and which are gone.
3. `python3 tools/try.py keep FILE name` writes that version into the rules and draws again only what it touches (`check.py look touched`).
- **Nothing is worked out twice.** Every check keeps its result per area until something it depends on changes (the program, the models, the game, the rules of that area's drawings, the question). `--fresh` works it out again. All rooms: 35 seconds the first time, 3 the second. Known faults: 37 seconds before, 19 now, 2 when nothing changed.
- `JOBS=14` programs run at once. The graphics chip is the limit, not the processor. **Open simulators of other projects take up to three quarters of it, day and night:** look at that first when a check is slow, and never close them without asking him.
- `look` says when a `cut` or `slant` rule cannot be read. It knows whole numbers only; a decimal used to give nonsense without a word.

**The self-check (it finds the faults, not the owner)**
One command: `tools/all.sh quick` after every change of the drawing code or the rules (seconds, if little changed), `tools/quick.sh` before every upload, `tools/all.sh` now and then in the background. The single checks, `HD_BIN` picks the program:
- `check.py look roomart|landart|AREA` pictures every area and measures shape and colour. Then `review.py` lists what is open, one line per drawing. `review.py places OUT.png` (with `PART=0-23`) draws them, `review.py okplaces 1,4-9` notes what has been LOOKED AT and is right. It only takes numbers that were drawn. Never note anything without having seen it.
- `check.py walk sets` walks over every kind of ground (hidden, lifted, jumping, blinking). `sets` works only alone. `doors doors`, `menu`, `save`, `stay`, `monkey sets` (senseless play), `fights 64` (real time), `opening 16` (original fight screen: flat pictures that end where the old, narrower screen ended).
- `check.py edge linked`: every border along its whole length, also over water: the hero is put on both sides of the line and the world must look the same (`HD_STEP=1` = every square, 40 s). `pop` walks and so only crosses 84 of the 116 ways. `HD_ALONE=1` makes the fault on purpose; `all.sh` demands that it is found.
- `check.py cut 3.3 3.6 3.16 3.20 3.25 3.33`: the six small trees near a border, standing and cut down, walked past in both directions.
- `check.py spot AREA` with `HD_SPOT="x,y,UUDL"` (R L U D), `HD_OPEN=1` for the open phone: exactly what his phone shows on that square and after every step. **First thing to do with a picture he sends: find the square, draw it with the version he has and with the present one.** On 2026-12-23 his picture turned out to be from the version before.
- `check.py pop linked`: walks through every open area and over every border on both phone shapes and looks at every eighth picture: does ground, a tree, a shadow or a person appear out of nothing, or change its drawing? `check.py pace borders`: the same walks at full speed; the slowest picture at a border and elsewhere (`HD_PROF=1` says what took the time). In a fight: `HD_TIME=1` with `--bot --rec x.mp4 --scene ...` prints how long the pictures take in fights and outside (nothing else may be running).
- `check.py bout battles`: a REAL wild fight and a REAL trainer fight, begun by the game itself, in every area that has them (about 180 fights in 3 minutes). A shaky thumb pushes the stick on every slant and lets go, goes from side to side past the middle, and rests beside the middle; then the fight must end, the walk must go on where the hero stood, on a square one can stand on and walk away from. Every frame the picture of the hero is compared with the game's own animations for the way they look, and that way with where the other creature stands. Findings: `spins away wrongside stuck endless back wall camera held nofight crash`. `fights 64` only uses made-up fights: it could not see any of this.
- **To prove a new check:** put the present `src/check.cpp` over the code of the last uploaded version (`git archive COMMIT`), add the few missing helper functions, and run it there. It must find the fault in the old version and nothing in the new one.
- `shapes.py known`: every fault ever marked by the owner or found later is kept as measured data (`shots/known/`, list in `tools/known_faults.txt`). **A new fault that the checks missed goes there first, then the check is changed until it finds it, only then the fault is fixed.** The list must always end with "all known faults are found".
- `SAFE=1 ./build.sh OUT` checks memory, `SAFE=thread` checks the cores against each other. Crash reports: `tools/crashes.py [MINUTES]` groups them by cause (`all.sh` calls it when there are new ones). A check can say "none" and still have crashed while closing: always read the crash line. Do not use the debugger: it brings up a permission window of the Mac.
- `tools/ui.sh [names]`: 25 of the game's own screens in the modern look on one sheet (`shots/qa/ui.png`), to be LOOKED AT after every change of `modern.h`, `letters.h` or `fightui.h`. Needs `build/ui_*.state` (not in git). `HD_CB=1` prints which full screen the game is on, `HD_FILM=n` with `--shot` writes every n-th picture, `HD_KEEP=file` saves the game after the keys as a state.
- `tools/play.sh [scene...]` plays written scenes (`tools/play/*.txt`, one command a line, see `playScene` in `src/check.cpp`) with everything on as on the phone: healing, shop, storage, catching, fishing, Safari, evolution, leaders, losing, two against two. It finds by itself what is stuck or fought in the wrong way; the sheets in `shots/play/<scene>/` are to be LOOKED AT. **A function he reports as broken becomes a scene first.** Needs `build/ui_*.state`.
- `tools/moves.sh [program]` reads every walking creature (386, all shapes, both colourings) out of `build/creatures.pack` and then four damaged files; 15 seconds. The pack is made once with `./build/hd2d --mute --creatures FILE.nds` (Explorers of Sky). `--check moves --out DIR` writes a sheet with all of them to look at.
- To look closely: `pairs.py OUT.png AREA:x,y[,size]…` (original beside ours), `zoom.py`, `grid.py`, `dots.py AREA x,y` (what each dot is taken for), `twins.py` (same drawing, different result).

What `look` can find: folded, broken, painted, cut, dirty, ragged, empty, post, unlike, pit, speck, lip, gap (a top that ends before the wall), and **stray**: every visible surface is put back on its dot of the original drawing, and what stands where the drawing has nothing is reported. That one does not depend on light or colour. **lump**: the black that only means "here the room ends" stands up. **scratch**: a thin line in the photo where the drawing is even (it also fires at the edge of whatever stands in front, so look before believing it).

New findings since build 6: **behind** (a person or thing stands inside what is behind it), **basin** (a top that sinks in the middle), **afloat** (feet that touch nothing), **hop** (whoever steps there is lifted, but there is nothing under the feet). `review.py prune` forgets every note about a shape that is gone, so an old fault that comes back is open again (844 of 1,512 notes were such leftovers, one of them hid a broken armchair). `tools/known_missed.txt`: ten old faults that only an eye has seen so far.

New outdoors in build 7: **sea** (stands on land, the sea is drawn under it; `HD_NOLAND=1` makes the fault on purpose), **lies** (the foot of a wall is drawn flat on the ground; squares that really are ground stand in `tools/block_ok.txt` as `lies SET TILE …`), **stepped** (a column of a house stands on another line than its neighbour; two houses side by side are noted as `step AREA:COLUMN`). `HD_LAZY=1 check.py pop linked --frames=700` builds nothing ahead of time: a piece shown outside its own place is then missing every time, not only on a slow day. `all.sh` runs all of them.

New outdoors in build 18: `tools/houses.py open` (**patch**, **shadow**, **gap**, **hangs**): does a house stand as it is drawn, without the ground and the grey shadow the original paints round it. Looked-at places: `tools/house_ok.txt`. A front whose lowest rows lie on squares one can walk on needs `block foot` in the rules.

**Words in `assets/rules.txt`** (read at every start, no rebuild). Outdoors a kind: `flat tree water card block oak hedge post postv railh railv ledge cliff table model NAME [scale]`. Rooms: `up [N]`, `face [N]`, `high N` (`~` about, `+` at least), `front N`, `heap N[/FLOOR]`, `round ROW/HIDDEN[=]`, `flat`, `hang`, `low [N]`, `slant`, `box`, `desk N`, `stair SPEC`, `sit`, `lift N`, `inner`, `back`, `full`, `on DRAWING`, `before DRAWING|self`, `cut …`, `stack [N|top]`, `rows` (16 letters: F front, T top, t, D, S, `.` floor, a digit = here begins the front of a thing further back with that many dots hidden), `rows@C LEFT|RIGHT` and `wall@C LEFT|RIGHT` (two halves), `NNN* rule` (only the thing in front of a wall), `reach` (its top goes back to the wall it is drawn against; the rim and shoulders of a round tank are one body). An area (`14.0`) may stand in place of the art set.

Outdoors after build 6: `block foot` (the lowest row of a front that one can walk along), `flat step` (the lower half of the drawing also covers the upper half). Words added after build 6: `cut L:a-b<n>m|c-d` (a letter ends on a slanting line; `|c-d` for the right half; whole numbers only; a digit may be the letter), a `!` at the end (slanted inner walls: one smooth face, needed on all their squares), `foot N` + letter `p` (the feet of a railing stand that far down), `rim N`, `cap 1|2`, `from N` (hex: where a wall begins), `fore N`, `apart N`, `as X`, `slim`, `behind Y`, `/COL` (only that column of the drawing), `reach`, `before X`, `deck`, letters `t` and `p`, digits and letters 0-n for dots that something hides. **A top of height h that is drawn in row r lies h rows further to the front (z = r + h).** `HD_RULES=FILE` reads other rules, `HD_FAR` and `HD_HANG` are for tests.
- What lifts a person is what really lies under their feet (the height map in `src/room.h`), not the rule alone.
- The side of a wall is dark where the ground beside it is black in the drawing, from exactly that row on (`unlit` in `src/room.h`). Ground that a body hides goes on like the ground before it. At the end of a wall a triangle along the line of sight closes the darkness from one side and carries the floor on from the other.

**Traps**
- Never take something out of `sprs` after `updateSprites`: `folk.h` counts its length to find the next free place in the texture, and paints over the hero then (wrong colours for a few pictures). Put it under the ground with `sink` instead.
- Whoever hurries the original's hero up or down (`fHaste`) moves its picture away from where the game's list says it is: `ownerOf` no longer finds it (`heroJumps`).
- People on a bicycle are 32 x 32 dots, not 16 x 32. A fight that looked only for the narrow ones took somebody else for the trainer (`isPerson`, `standsAt` in arena.h).
- A wall can be one long face: when only its middle lies on the ground of a fight, folding its corners does nothing. The picture and the shadow both cut away what still stands there.
- `tools/arena.py leaders` begins the fight with the eight leaders and measures the room (7 seconds, part of `all.sh`); `all` does it with every trainer. Look at the pictures too: a floor of stripes measured well.
- What `rtFx` draws as "ground" shines a little through the fighters, on purpose (a creature's mark must be seen). A big sign on the floor goes with the standing things instead, or it is painted over everybody.
- Two runs of the same trainer fight are not always the same picture for picture, also without the leaders' grounds. To prove that a rewrite changed nothing, run both programs a few times and look for a pair that matches.
- The player's position changes one frame before the picture scrolls. Never derive the camera from the position alone.
- Whole buildings are found from the ground up (entrance row, last column). Splitting roofs by length broke big halls.
- Neighbouring areas can use another art set; their private tiles must be replaced.
- The ship below deck and area 2.58 count as rooms; the link rooms 0.0 to 0.4 are never reachable and can be skipped.
- A clever general guess usually glues sacks, rocks and gravestones to walls. Prefer an explicit rule for the drawing.
- Tables shared by several cores must be filled before the cores start (this gave a rare crash on 2026-12-23; it was found by the checks before any upload).
- The iPhone simulator draws in software, so its speed and softness say nothing about the phone.
- **Scenery** (`src/world.h`, `src/scenery.h`, `src/folk.h`): each area is one `Area`, built only from the game file, the rules and its own squares. One map of the whole world says which area owns a square, so nothing is built twice or not at all. Pieces of 8 x 8 squares are built in the background 14 squares ahead of the picture. People and items are drawn from the area's own list before the original wakes them.
- **The game unscrambles a creature in place while it reads or writes it.** A picture can end in the middle of that; what is read then is nonsense. `whole()` compares with the game's own checksum, `settle()` lets it finish.
- **Never wait for the colours to come back to full brightness**: the woods, the burnt house and fog are always dimmer. Ask whether anything still fades.
- After a real-time fight the hero's square is written into the game while it is still in its battle, because it draws the area anew afterwards. If the hero walks on after that, the area is entered once more from the last square. After a story fight the hero stays too: `storyWalks` reads what the game will do next. Only if the hero is led step by step (1.79, 1.113, 3.14) do they go back to where the fight began; if others walk, only the squares on their way are closed. The very first fight with the rival is the original's lesson and stays on its screen.

## The app's "Main screen" (src/title.h)
- The reset runs unseen and unheard with A pressed until the list is there. Without a saved game the original has no list and begins a new game at once: then it stops at the title.
- What was not saved exists only in the machine, so the place is kept as `kept.state` **with the cartridge's saved game** (`kept.state.sav`). The machine alone is not enough: the game numbers its saves, and an old machine with a newer cartridge would open the other game after its next save.
- Way back while another game is being played: the two change places, so neither is lost.
- Scenes `mainscreen` (saved, not saved, a new game, to and fro) and `mainfight`. A real-time fight that was running goes on by turns after the way back, as after reopening the app.
- **Battle kinds** (word at 0x02022B4C): 0x20000 a creature a script puts on the map, 0x42000 a legendary one; both fight in real time with `rt.special`. 0x2000 alone is the tower's ghost and 0x400 a roaming beast: never by the 0x2000 mark alone. A script decides by the outcome (1 won, 2 lost, 4 ran, 7 caught) whether the creature is gone for good, so the outcome must be the true one: `tools/stand.py` after every change to how a fight ends.

## The new look (src/look.h, homes.h, decor.h, doors.h)
- On from the start. The app's menu has "New look" (`engineLook`): off is the picture of build 24, to the dot. For tests `HD_LOOK=0` is the old picture, `HD_LOOK=2047` all of the new one, single parts by their number in `look.h`. `tools/look.py OUT STATES LOOKS` lays them side by side.
- `homes.h` finds a house in the original drawing (roof, windows, door, sign) and builds it anew in the same place; `decor.h` adds what grows and stands around, by rules, never on a square one walks into. Buildings it does not recognise (department store, tall tower) keep the drawing.
- `doors.h`: the leaf of a door is drawn in every picture. It opens when the game lays its own opening door on the square: drawings 1016 to 1023 in the map of a layer.
- **Shaders come in versions** (`worldShader`, `finishShader`): `look` and `inside` are fixed words in them. A part that is only switched off by a number still costs time in every dot: the cave went from 5.5 to 4.9 ms, the picture stayed the same.
- Kinds in the colour's fourth number that are new: 13 foam, 14 the dark round a room, 15 window glass, 16 puddles in caves. 12 belongs to the leaders' grounds.
- `tools/all.sh` looks at every area with both looks. The lists of open drawings and `houses.py` need `HD_LOOK=0`: they compare with the original drawing, and a new house is not made of it.

**Traps**
- The margin of an area holds a copy of its neighbour's houses: whatever is drawn per house has to ask whether the house is really in this area, or a shut door hangs in front of the open one.
- The lower camera sees further. That showed an old fault: people whose drawing the story chooses vanished when one crossed a border (`folk.h`).
- Trap: everything `Area` remembers while a piece is built (colours of tiles and the like) is used by several threads at the same time: fill it beforehand or guard it. `check.py stay` with `build/hd2d-threads` finds it.

## A calm picture (src/calm.h, src/steady.h)
- **Trap:** never move the sun in small steps. The shadow map is drawn again for every step, and all shadows and rays of light jump together. Change its strength; its place may change only while its light is gone (`clock.h`, check `HD_STEADY=hours`).
- **Trap:** a figure is a flat card that faces the sight, and a mirrored line of sight runs along it: searching in the depth finds every second dot. `figure()` in `calm.h` turns the card over at its feet instead (`figs`, the same feet as the soft shadows).
- `engineCalm(true)` in the app and in the checks `play`, `steady`, `pace`. All checks that compare single pictures leave it off, since it needs the pictures before. `HD_CALM=0/1` decides over all.
- Everything with a grain (corners' dark, mirrors, holes before the hero) changes its grain with every picture (`roll`) and has to be drawn before `calmPicture`, or nothing smooths it.
- People (kind 4) are not shifted and not mixed. Their light is that of their feet (`standAt`); whoever adds an upright drawing has to call it.
- **Trap:** measure speed at the phone's size (`HD_SHAPE=1920x2712`), alone on the computer. Small pictures hide what the drawing chip costs.
- **Trap:** `check.py` with an old program that does not know a check used to say "findings: none". It now says that nothing was checked.
- **Scenery on the chip (`src/pack.h`):** kinds without holes in their drawing (1, 3, 8, 9, 15, 16) go through `closedShader`, made from the same text without `discard`. A new kind that throws dots away must not be listed in `packClosed`, and a new setting of the world shader reaches the second one by itself (`sameSettings`). One `discard` in a shader makes the chip work out everything that lies hidden behind.
- **Trap:** two pictures of a standing scene differ a little (the shift goes round in eight). Compare the mean of eight, as `waits` does.
- **Trap:** a fight in the real world has rocks, trees and fences between the two. Whoever adds a way to walk or strike in a fight asks `src/around.h` first, else both push against the same rock until the time is over.

## Meadows that are lived in, and doors (src/meadow.h, wild.h, doorway.h)
- **Who lives where:** `meadowStep` keeps every meadow in the picture, and a strip of 7 squares round it, as full as the game's own numbers say, also in the neighbouring areas (`livingIn`, `areaAt`). `oneMore` places them outside the picture, or everywhere while a new place is still dark. Only a small meadow that is wholly in the picture and nearly empty gets somebody out of the grass, after six seconds and at least five squares away.
- Towns and cities (`isTown`) have no wild creatures at all, on land or water. The game's dice stay off there; fishing works.
- During a fight they are only unseen, and they stand where they were when it is over. One at a time chases the hero.
- **The sheet** (`SPRH`, `slotTop`, `cellOf`): places 64 to 99 are the wild ones. Whoever changes its height has to change it in the shader in `engine.cpp` (`vec2(512.,2048.)`) as well.
- **Doors:** `doorway.h` knows the tasks with which the original goes through doors, stairs, holes and caves, lets up to eight of its frames pass in one picture, and does the light itself. The hero has the stick again while it brightens. Its sound is kept and played at its own speed. Flying, escalators and stories keep their time.
- Scene commands: `alive N M P` (creatures in the picture at least, at most; so many may appear or vanish before one's eyes, 0 if not named), `passage A B` (pictures the last door took). `HD_POP=1` and `HD_SLOWDOORS=1` make the faults on purpose.
- **Trap:** the hero is free sooner after a door, so a scene that pushes the stick for a fixed time stands somewhere else. Use `towards`.

## Creatures, clock and scripts of our own (src/newcomers.h, clock.h, rest.h, legends.h)
- **Memory of the game file:** `patchRom` / `romByte` change the copy the core plays from, never the file. The first change must happen in `engineInit`, before anything keeps an address inside it: the core makes its own copy then.
- **Scripts of our own** lie from 0x08F00000 on, in a part that is empty (0xFF) in the file. Each `...Init` looks first whether it is empty and whether the original script is the one we know; if not, nothing is changed. Scripts are not laid out in fours: read addresses in them with `oddWord`, `r32` gives something else.
- **Two numbers for each creature:** the public list and the game's own part after Celebi. The files in `assets` use the public one, `speciesOf` translates.
- **The squares of a new area arrive with its first picture**, not with its name: wait for `here->id`. Creatures placed too early stood inside houses.
- **`go` in a scene leaves the mark "the game replays the last visit" (0x020386DC).** Nobody meets anything while it is on. Write `noreplay` after it.
- `go` to the area one is already in is not a new visit.
- `legend`, `clock`, `part`, `night`, `newcomers`, `have`, `flagged`, `var`, `script` are scene commands for these things.
- **Trap:** the luck of a ball in a scene hangs on how many unseen pictures ran before it, so a seed that holds today may not hold after a change. Scenes that need a catch throw a Master Ball (`item 1 10`, `catching 4`); one that must break out writes `catching 5`.
