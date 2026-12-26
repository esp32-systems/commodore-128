# Validation

What has been tested, in order of complexity, simplest first. Games that weren't in the owner's test lists come last in each table.

- **Running** : ticked when Claude has seen it work, as "What was seen" says. For a game, that is its own title or game screen coming up. Blank if it hasn't been tried, or hasn't got that far.
- **User tested** : ticked by the owner, after trying it by hand.

Everything ticked was on the **PC**. Only Mayhem in Monsterland and Elite have been tried on the board so far. Results that say "earlier test" are from before the last changes to the emulator, and are to be run again.

## C128 tests

| Test | Subsystem | Running | User tested | What it checks | What was seen |
| :--- | :--- | :---: | :---: | :--- | :--- |
| 1571 burst commands from BASIC | CIA1 SRQ/SP + 1571 VIA | ✓ |  | Loading by the 1571's fast serial bus, with BLOAD | 12 awkward lengths from 1 to 5000 bytes : the data and end addresses were right |
| GEOS 128 | 8502 2 MHz / MMU / REU | ✓ |  | Shared-RAM page-0/1 pointer corruption, 2 MHz VIC/VDC switching glitches, or REU DMA faults | Starts from its D64 in 40 and 80 columns, with C128 mode's drive 8 a 1541 (`-realdrive`). The mouse, menus and changing disks work, and GeoWrite 128 starts. PC only. Its D81 doesn't start. The REU is not emulated, so that part could not be tested |
| SpeedScript 128 | VDC 80-Column / KERNAL | ✓ |  | Hardware cursor/attribute scrolling bugs and native 128 bank-15 KERNAL vector issues | Loads and starts in 80 columns. Text typed in, with the words wrapped at the end of the line. Saving, printing and long documents have not been tried |
| C128 Native Demos (2 MHz / VDC) | 8502 2 MHz + VIC-IIe/VDC |  |  | Fast-mode bus-cycle drift, split-screen VIC/VDC sync jitter, and VDC 640×200 bitmap timing errors | Risen from Oblivion. Side 2 starts, asks for the 40 column picture and shows its menu ; its pictures have not been checked against a real one. Side 1 stays black, in the KERNAL's serial code : it probably needs a real drive, which C128 mode does not have |
| 8502 instruction tests | 8502 | ✓ | n/a | Results, flags and cycles of the 8502's instructions | 186,544 checks, none wrong. Run again on 24th December, after the changes to interrupts |
| Memory and MMU tests | MMU | ✓ | n/a | What is read and written at each address, for the MMU's settings | 1,229,013 tests, 0 wrong. Run again on 24th December, after the changes to the 8502's port |
| 60Hz (NTSC) | Timing | ✓ | n/a | 60 frames a second | 60.0 frames a second in C128 and C64 modes |
| The Last V8 (two copies) | Game, 40 columns | ✓ |  |  | Played with random joystick moves : the car drives about the map, above the dashboard |
| Kickstart 128 (two copies) | Game, 40 columns | ✓ |  |  | One was played into a race, with its split screen. The other reaches the course menu and takes names |
| Kickstart 2 | Game, 40 columns | ✓ |  |  | Played : a race over the ramps and fences, with the clock running. F7 starts, then a name and RETURN |
| Burgerwhop | Game, 80 columns | ✓ |  |  | Played : levels, the chef, and lives being lost |
| Mike's Maze 128 | Game, 40 columns | ✓ |  |  | The first level : the joystick in port 2 moves the player, a dot, from the bottom of the maze. RETURN leaves the title. Not taken through to the end |
| Dice Poker | Game, 40 columns | ✓ |  |  | Played : dice thrown, and asks how to score them |
| Mah-Jong | Game, 40 columns | ✓ |  |  | Played : the tiles, and the joystick moves the hand |
| Invaders 128 | Game, 80 columns | ✓ |  |  | Played : the base moves and fires, the score goes up, bases are lost |
| Millifoot 80 | Game, 80 columns | ✓ |  |  | Played : the millipede comes down, the player moves |
| Backgammon | Game, 80 columns | ✓ |  |  | The board and dice, a move being entered, and its help |
| Yahtzee | Game, 80 columns | ✓ |  |  | Played against the computer : dice rolled, and rolled again |
| Games 128 (80 Column Games) | Game, 80 columns | ✓ |  |  | Started from C128 BASIC in 80 columns. High Rollers, Stock Broker, Dominoes and 1000 Miles play ; Landslide and Blackjack ask for their players ; Name Flash runs. Answer N to "loading from a 1541?" : its turbo loader needs a real 1541, which C128 mode does not have |
| Hearts | Game, 80 columns | ✓ |  |  | Played : the hand of cards, and one played |
| Das Ding | Game, 80 columns | ✓ |  |  | Title, then the adventure takes commands |
| Phazer | Game, 80 columns | ✓ |  |  | Text adventure : takes a name, then choices in a bar |
| Uniquest | Game, 80 columns | ✓ |  |  | Played : the city, the forest, status and saving |
| Casino 128 | Game, 40 columns | ✓ |  |  | Played : roulette, with the ball going round |
| Baseball Trivia Quiz | Game, 40 columns | ✓ |  |  | The whole quiz, to its score |
| World at War | Game, 40 columns | ✓ |  |  | Played with 4 players : colours chosen, the countries shared out, and armies being placed on the map |
| The Fighter | Game, 40 columns | ✓ |  |  | Played : several rounds of the fight, with both energies going down. Its questions take one key, with no RETURN : a RETURN stops it with ?TYPE MISMATCH ERROR |
| Rocky Horror Show | Game, 40 columns | ✓ |  |  | Played with random joystick moves : Brad walks outside the house, lightning flashes, and the time counts down |
| Seeräuber (two copies) | Game, 40 columns | ✓ |  |  | Played : the harbour, and buying a ship |
| Solitaire 128 | Game, 80 columns | ✓ |  |  | Played : the cards dealt, and cards moved to the aces. Start it in 80 columns (GRAPHIC 5). It used to stop on its title, as a file name padded with shifted spaces was not found : put right |
| Tetris 80 | Game, 80 columns | ✓ |  |  | Played : shapes fall and are moved with the joystick |
| Wumpus 2.0 | Game, 80 columns | ✓ |  |  | The game screen, and the joystick moves the pointer |
| Klondike Jones | Game, 80 columns | ✓ |  |  | The cards dealt, the pointer moves, and it asks for a name. RUN"KLONDIKE*" in 80 columns (the first file on the disk is something else) |
| Ultimate Risk | Game, 80 columns | ✓ |  |  | Played : the map, and the computer's attacks |
| Dominoes | Game, 80 columns | ✓ |  |  | Played : the level chosen, the first bones laid, and a bone chosen to put down |
| Oh! Thello | Game, 80 columns | ✓ |  |  | Played : both sides move. (The PRG. The D64 stops with an error) |
| G-Empire | Game, 80 columns | ✓ |  |  | Played : two players, 20 worlds, the map drawn, and fleet orders asked for. Start it in 80 columns (GRAPHIC 5) |
| Unicron II | Game, 40 columns | ✓ |  |  | Played : an occupation chosen, 400 gold, then the castle and its exits, and it takes commands |
| Trinity | Text adventure, 80 columns | ✓ |  |  | Starts after changing to side 2, and takes commands |
| A Mind Forever Voyaging | Text adventure, 80 columns | ✓ |  |  | Starts after changing to side 2, and takes commands |
| Bureaucracy | Text adventure, 80 columns | ✓ |  |  | Starts after changing to side 2, and its form can be filled in |
| Beyond Zork | Text adventure, 80 columns | ✓ |  |  | Played : begun, after changing to side 2 when it asks, and the story follows to its first commands. In 80 columns |
| Thai Boxing 128 | Game, 40 columns | ✓ |  |  | Played with random joystick moves : the menu, then two boxers fighting, with the referee and the time. Start it with its full name, RUN"THAI BOXING 128" : it makes the next name from what was typed |
| Trader | Game | ✓ |  |  | Played : the map of the stars, a legal move made, and the next turn. Start it in 80 columns (GRAPHIC 5) |
| Adventures 128, disk 2 (D81) | Games, 40 and 80 columns | ✓ |  |  | Its menu of 11 games, all of which go on into the game. The password for Lost Information is DRITTER WELTKRIEG (in its help). Kolumbus takes its numbers from the joystick in port 2, fire to accept |
| Brett-Games 128, disk 13 (D81) | Games, 40 and 80 columns | ✓ |  |  | Its menu of 10 games, all of which go on into the game. Texas-Oil is written for a German C128 : it holds down what is CAPS LOCK here, so its first question ignores the keys. With POKE 1,115 done for it, it plays : dice thrown, piece moved, a refinery offered |

## C64 tests

| Test | Subsystem | Running | User tested | What it checks | What was seen |
| :--- | :--- | :---: | :---: | :--- | :--- |
| DesTestMax | Core System Sanity | ✓ |  | Broad CPU, CIA, VIC-II, and SID register/memory regressions | Every test ticked, 7 times round. DesTestFull and DesTestKernal start, and pass their first tests, but their later screens are not understood yet |
| VICE Testbench (Test/Demo Suite) | CPU / Bus Edge Cases |  |  | Instruction timing, interrupt edge behavior, and bus-read regressions | Only the parts in the next rows, so far |
| Lorenz C64 Test Suite | 6510 CPU Instructions | ✓ |  | Undocumented opcodes, addressing-mode wraparound, and processor flags | Disks 1, 2 (the C128's), 3 (CIA, the version for the newer CIA that a C128D has) and 4 : all OK. Caps Lock has to be down, as on a real C128 |
| CIA/IRQ Delay tests | CIA 6526 Timers / IRQs | ✓ |  | Timer underflow latency, NMI/IRQ jitter, and `CLI`/`SEI` pipeline skew | 24 run : all 15 for this chip (the later CIA) pass. 5 are for the older CIA, and fail as they should. 4 give no verdict |
| VIC-II latch/LP trigger tests | VIC-II Timing / DMA | ✓ |  | Light-pen latching, badline DMA stalls, and CPU/VIC bus synchronization | 3 run. The latency test passes. Test 1's picture is as VICE's. Test 2 wants the older 6569's value (02) : here it is 01, the same as VICE's 8565, the newer chip |
| SID Tester | SID 6581 / 8580 | ✓ |  | ADSR envelope bugs, waveform tables, filter resonance, and digi volume | VICE's : the 3 envelope tests, waveforms 10, 20 and 40, and voice 3's read-back pass. Waveform 80 looks as VICE's does. Filters and digis are not tested by these |
| Impossible Mission | SID Digi Playback | ✓ |  | Missing/quiet 4-bit `$D418` samples (especially on unboosted 8580 SIDs) | Played with random joystick moves : in the lift, with the map, clock and pocket computer working. It used to crash : it calls an instruction kept in a CIA register, which is now read from the chip. Past the introduction with SPACE, then H, R, N and SPACE |
| Skate or Die! | CIA NMI + SID Streaming | ✓ |  | Timer-driven sample streaming desyncing or distorting during title graphics | Played, from the copy "SKATE OR.D64" : the skate shop, and the skater moves about the map outside it. No event yet. The other copy ("skate_or_die!.eoa-side1") still crashes in its own loader : not known yet if the copy is bad |
| The Last Ninja | SID Analog Filters | ✓ |  | Incorrect low-pass/band-pass filter cutoff curves ruining lead instruments | Played with random joystick moves : the first screen of the Wilderness, the ninja walking about. In its menu, cursor down to START THE GAME, then RETURN |
| Last Ninja 2 | SID Analog Filters | ✓ |  | Incorrect low-pass/band-pass filter cutoff curves ruining lead instruments | Played with random joystick moves : Central Park, on the bandstand, 1,500 points. After the picture it waits for fire |
| Elite | VIC-II Raster Splits / CPU | ✓ |  | Mid-frame bitmap-to-text mode switch glitches and undocumented opcodes | The owner says that it works. Played : docked at Lave, status, inventory and data on planets, then launched with F1 and flying, with the planet ahead. PC and board, but flying was on the PC only. LOAD"ELITE*",8,1 then RUN ("*" alone finds a decoration in the directory, not the game). It used to crash, as its fast loader got 1 byte in 7 wrong : put right |
| International Karate + | PAL / NTSC Video Timing | ✓ |  | Raster split desync or crash when running PAL code on NTSC scanline counts | Played with random joystick moves : the fight, scores and bonus |
| Uridium | VIC-II Scroll / Sprites | ✓ |  | Hardware fine-scroll jitter, sprite multiplexing flicker, or collision errors | Played with random joystick moves : flying over the first dreadnought (Zinc), shooting, 35 points, ships lost. Past the introduction with RUN/STOP, then SPACE, H and R |
| Wizball | VIC-II Border Tricks | ✓ |  | Failure to open upper/lower borders via `$D011`/`$D016` cycle-exact writes | Played with random joystick moves : the wizard ball bouncing over the first level, enemies exploding, 250 points. Past the introduction with RUN/STOP, then its many cheat questions |
| Summer Games | 1541 IEC / Fastloaders | ✓ |  | Epyx Vorpal drive-code upload failures or bit-banged IEC clock/data desync | Played with random joystick moves : the pole vault, by "Practice one event" : bar height, pole grip, the run and the vault |
| California Games | 1541 IEC / Fastloaders | ✓ |  | Epyx Vorpal drive-code upload failures or bit-banged IEC clock/data desync | Played with random joystick moves : the half pipe, by "Practice one event". It asks for sides 3 and 1 in turn. Start with LOAD"CGAMES*",8,1 from side 1 |
| Test Drive | 1541 VIA / GCR Mechanics | ✓ |  | Half-track stepping errors or GCR sync-mark timing mismatches | Played with random joystick moves : the car chosen, then on the road with the mirror, wheel and dashboard moving. Change to disk side 2 only when it asks ("Please flip diskette") : changing sooner crashes it |
| Turrican | 1541 IRQ Streaming | ✓ |  | Custom IRQ disk loader crashing or stalling during active raster/SID IRQs | Played with random joystick moves : the first level, walking and shooting, 350 points. It needs SPACE at its cheats menu, then fire at the title |
| Katakis | 1541 IRQ Streaming | ✓ |  | Custom IRQ disk loader crashing or stalling during active raster/SID IRQs | Played with random joystick moves : area 1, 1,500 points, game over, and a name entered in the hall of fame. It starts with F1, which the earlier test did not press |
| Turrican II | SID Combined Waveforms | ✓ |  | Broken PWM, hard-sync, ring modulation, or combined waveform output | Played with random joystick moves : the introduction, title, and the first level scrolling, 500 points. In its menu, cursor down to START GAME, then RETURN |
| Creatures | VIC-II FLI / Raster Splits | ✓ |  | Mid-frame palette splits, FLI color-RAM DMA torture, and raster bar tearing | Played with random joystick moves : the first level scrolls, time counts down, points scored, "OUCH!" when hit |
| Creatures 2 | VIC-II FLI / Raster Splits | ✓ |  | Mid-frame palette splits, FLI color-RAM DMA torture, and raster bar tearing | Played with random joystick moves : torture screen 1 ("pressed for time"), two lives lost. Change to disk side 2 at "Press fire to load" : it does not say so, and crashes with side 1 still in |
| Mayhem in Monsterland | VIC-II Cycle-Exact Scroll | ✓ |  | 1-cycle raster drift causing background tearing, color glitches, or sprite shifts | Played with random joystick moves : stage 1 (Jellyland), running and jumping along the level, a life lost. On the PC and the board. The picture jumped 8 pixels sideways on some frames : put right, and the owner says that it works on the board |
| VSP Lab | VIC-II VSP / DRAM Refresh | ✓ |  | Variable Screen Position timing bugs and VSP-induced RAM corruption | Runs on the PC, and finds no errors in over a minute, as in VICE. The fault in some real C64s' RAM, which it looks for, is not emulated |
| Edge of Disgrace | Sustained Raster / DMA | ✓ |  | Cumulative IRQ/DMA timing drift across long multi-part demo routines | All three disks run, to the last picture, changing disks when it asks. It used to stick on side 1B : a bad line which the demo writes away in time still stopped the CPU |
| Crest/Oxyron edge-case demos | VIC-II / Bus Conflicts |  |  | Extreme FLI/DLE variants, open-bus reads, and cycle-exact border/sprite hacks |  |
| Comaland | Full-System Endurance | ✓ |  | Combined VIC-II, SID, CIA, and 1541 loader stress under sustained runtime | All four disks run, to the last picture (1 to 2 and 2 to 3 by changing disks, 4 started by itself). It used to crash : its loader signals the drive by turning pins into inputs, which now pull the line low |
| Coma Light 13 | Demo : sprites, bad lines, 1541 | ✓ |  | Sprite rows stretched and held, lines that are bad for a moment, and the disk turned over | Both sides run on the PC, to the credits, and it goes on by itself when the disk is turned. The coloured rings, the sprite letters and the disk turn were wrong, and are put right : the first two now look as VICE's do |
| Armalyte | Game | ✓ |  |  | Played with random joystick moves : waves of enemies, game over, the high scores, and a second game |
| Bubble Bobble | Game | ✓ |  |  | Played with random joystick moves : the first round, with the dinosaurs and enemies moving, lives lost, game over. Past the introduction with SPACE and RUN/STOP |
| Rainbow Islands | Game | ✓ |  |  | Played with random joystick moves : climbing on rainbows, and the score going up |
| Impossible Mission 2 | Game | ✓ |  |  | Played with random joystick moves : in the lift, with the pocket computer. After the title it is black for a while, loading |
| Elite 128 v0.8, v0.9 | Game | ✓ |  |  | Both played from C64 mode : launched from Lave with F1, and flying. In German |
| Elite 128 (en-de) | Game | ✓ |  |  | Played from C64 mode : docked at Lave, bought cargo, launched with F1 and flew |
| Bubble Mania | Game | ✓ |  |  | Played with random joystick moves : the player, the water and the score |
| Every type of banked cartridge that is here (14), and a function ROM | Cartridge | ✓ |  |  | Small ones made by `cartridges.py`, the same as in VICE for each bank and setting. A function ROM starts from BASIC, and is seen in the banks it should be |
| Alf | Cartridge | ✓ |  |  | Played : through the tunnels of the colour cave, with the maze scrolling |
| Alphabet Zoo | Cartridge | ✓ |  |  | Played with random joystick moves : the maze with its letters, and the time counting down |
| Avenger | Cartridge | ✓ |  |  | Played with random joystick moves : the invaders come down, shots both ways, a base lost |
| Radar Rat Race | Cartridge | ✓ |  |  | Played with random joystick moves : the maze and radar scroll, chased by the rats |
| Last Ninja Remix | Cartridge | ✓ |  |  | Played with random joystick moves : Central Park, on the bandstand, 1,500 points |
| Pang | Cartridge | ✓ |  |  | Played with random joystick moves : shooting the balloons, which split |
| Toki | Cartridge | ✓ |  |  | Played with random joystick moves : stage 1, Labyrinth of Caves, lives lost |
| Satan | Cartridge | ✓ |  |  | Played with random joystick moves : part 1, fighting in the cave |
| Geo | Cartridge | ✓ |  |  | Played : a German geometry course. One exercise on mirror lines answered, and marked |
| Simons' BASIC | Cartridge | ✓ |  |  | Starts, and HIRES and CIRCLE draw a circle |
| Zaxxon | Cartridge | ✓ |  |  | Played with random joystick moves : flying over the fortress walls, ships lost. Its scenery was wrong, as the cartridge must see every read of its ROM, instructions too : put right |
| Fun Play | Cartridge | ✓ |  |  | Played with random joystick moves : Pro Skateboard Simulator chosen from its menu, and skating. It used to drop to READY : writes to the SID at $D500 changed the cartridge's bank, put right |
| Final Cartridge 1 | Cartridge | ✓ |  |  | Starts, and RENUM renumbers a program. The same fault as Fun Play stopped it |
| Final Cartridge 3 | Cartridge | ✓ |  |  | Its desktop, with the menu bar. The same fault as Fun Play stopped it. The menus have not been tried yet |
| Myth | Cartridge | ✓ |  |  | Played with random joystick moves : level one, the Greek legend, fighting skeletons. It starts by itself only on a C64GS : on a C64 it is a black screen until SYS 3 MYTH is typed (VICE is the same) |

## CP/M tests

| Test | Subsystem | Running | User tested | What it checks | What was seen |
| :--- | :--- | :---: | :---: | :--- | :--- |
| CP/M 3.0 Boot Disk | Z80 CPU / Bus Arbitration | ✓ |  | Broken Z80 reset boot vector, 8502-to-Z80 bus handoff lockups, or GCR boot sector errors | Reaches the prompt, with the 1571's burst commands in use |
| ADM-3A / PerfectWriter / PerfectCalc | Z80 + VDC 80-Column |  |  | Terminal escape-code glitches, CP/M TPA banking bugs, or sustained 80-column text corruption |  |
| 1571 burst : formatting a two sided D71 | CIA1 SRQ/SP + 1571 VIA | ✓ | n/a | The 1571's burst format command, on both sides | FORMAT sees a 1571, and "C128 double sided" completes |
| 1571 burst : copying to a two sided D71 | CIA1 SRQ/SP + 1571 VIA | ✓ | n/a | Burst sector writes, on both sides | PIP copied 14 files. All were identical when compared with the originals |
| 1571 burst : starting from a two sided D71 | CIA1 SRQ/SP + 1571 VIA | ✓ | n/a | Burst sector reads, on both sides | It starts, and copies files off that disk (those copies weren't compared) |
| Changing disks in CP/M | 1571 status | ✓ | n/a | The "disk changed" status | The change is noticed, and DIR shows the new disk |
| MFM disks | 1571 WD1770 |  | n/a | WD1770 MFM sector read failures | Not emulated |
| ZEXDOC | Z80 | ✓ | n/a | Every documented instruction and flag | 67 of 67 passed. Run again on 24th December |

## Relative files

`python3 source/tests/relative.py`, on the PC, 26th December 2026 : all right. BASIC makes files in a directory and in each kind of image, with records of 33 to 254 bytes and up to 3000 of them, writes in any order, changes part of a record, reads them back, and copies them. Then a checker that uses nothing of the emulator's reads the image as the disk's format says : the chain, the side sectors, the 1581's super side sector, the block map, and every record. It wasn't compared with a real drive, or VICE.
