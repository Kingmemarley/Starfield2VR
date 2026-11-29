# Starfield2VR

A VR mod for **Starfield** on PC. You play the whole game in a PC VR headset with motion controls, in the style of
Skyrim VR and Fallout 4 VR mods: you see your own body, hold your gun in your hand, grab and throw things, climb with
your hands, and use the game's menus on a panel in front of you.

The mod is built on [Mutar's starfield2vr](https://github.com/mutars/starfield2vr). It runs on an open VR layer
(`extern/vrcore`), which is based on praydog's [REFramework](https://github.com/praydog/REFramework). Everything is MIT
licensed.

**Download:** [Releases](https://github.com/Kingmemarley/Starfield2VR/releases). The release is for **Starfield 1.16.244
(Steam)** only, and holds two files: `dxgi.dll` and `openxr_loader.dll`. For Starfield 1.16.236, build the mod from source
(see [Building from source](#building-from-source)).

---

## Contents

- [Features](#features)
- [Requirements](#requirements)
- [Headsets and controllers](#headsets-and-controllers)
- [Installation](#installation)
- [First start](#first-start)
- [Controls](#controls)
- [Settings](#settings)
- [Compatibility](#compatibility)
- [Known limitations](#known-limitations)
- [Troubleshooting](#troubleshooting)
- [Uninstall](#uninstall)
- [Reporting bugs](#reporting-bugs)
- [Building from source](#building-from-source)
- [Credits](#credits)
- [License](#license)

---

## Features

**Seeing**
- Full 6DoF head tracking, in your headset's own resolution.
- Three eye modes: **full stereo** (both eyes drawn every frame: real depth), **mono** (one picture for both eyes:
  fastest, but flat) and **AER** (one eye drawn each frame). Choose one in the F11 menu; a button combo switches between
  stereo and mono in game.
- Snap or smooth turning. Optional level view (look up and down with your head only).
- Menus on a panel that stays in the room. Many menus are see-through, with the live world behind them.
- Conversations on their own panel, in front of the person who is talking.
- The game's messages (notifications, mission updates, level-ups) gathered just below the middle of your view.
- Build mode laid out as a console in front of you.

**Your body and hands**
- A visible body. Your arms follow the controllers, your legs step as you walk, and the spine leans toward your head.
- Fingers follow the trigger, grip and thumb. Quest body tracking and hand tracking are used when the runtime gives them.
- Guns are held in your hand and shots leave from the muzzle. For two-handed aim, squeeze the left grip with your left hand at the gun's front (a left hand only resting near the gun no longer steers it).
- A red dot or laser sight on your gun.
- Scopes you look through: aim down a scoped gun's sights and bring the scope to your dominant eye. That eye sees a magnified,
  round view with a crosshair where your shots land (in full stereo a real view through the scope; in mono a magnified picture).
- Controller vibration for shots, hits and reloads, and the game's own rumble passed on.

**Hands-on play**
- **Grab** loose objects with a grip, turn them in your hand, throw them. Hold one object with both hands, or one in each hand.
- **Gravity gloves**: point at something far away, flick your hand back, and it flies to you.
- **Bag and food**: let go of an item behind your shoulder or at your hip to put it in your inventory. Let go of food at your
  mouth to eat it.
- **Pick up weapons**: hold a weapon and pull the trigger to equip it.
- **Hand interaction**: with your weapon put away, the "Take / Open / Talk" prompt is for whatever is near your hand.
  With Settings > VR > "Target with your hand" (on by default), the prompt is always for what your hand points at,
  also with a weapon out, never for what your head looks at.
- **Melee by swinging**: swing your fist, blade or gun hard to hit what it passes through.
- **Throw your melee weapon** (lightsaber style) and call it back. Guide it in the air with the trigger.
- **Dual wielding**: a melee weapon in your left hand as well.
- **Powers**: hold a grip and push your open palm out toward the target.
- **Grenades**: reach behind your right shoulder, grab a grenade, and throw it with your arm.
- **Temple gestures**: trigger at your left temple for the flashlight (no helmet needed), at your right temple for the scanner.
- **Climbing**: put a hand on a wall, rock or ledge, squeeze the grip and pull yourself along.
- **Ladders** in first person, climbed with your hands.
- **People**: grab and drag bodies, hold people by the arm, shove them, knock them down with a hard punch, and block
  melee attacks with your blade.
- **Favorites wheel**: a wheel at your left hand (as in Spell Wheel VR) instead of the game's favorites menu.

**Menus**
- Point at a menu with either controller and pull the trigger to click. The thumbstick scrolls.
- The left thumbstick can also move through menus the way a gamepad does.
- A **VR tab** in the game's own Settings menu with the main VR settings: eye mode, mono in menus, sharpness, recentring,
  body, turning, left-handed, target with your hand, the gun sight, scopes, face buttons, vibration, HUD size and climbing.
- The mod's own settings window (**F11**): in the headset on a panel of its own, used with a controller's pointer; on the
  monitor with the mouse: everything else, by feature.

---

## Requirements

| What | Notes |
| - | - |
| **Starfield 1.16.244, Steam** | Check it: right-click `Starfield.exe` > Properties > Details. It should say `1.16.244.0`. On any other version the mod's own features switch themselves off, and the log and the F11 window say so. The Game Pass / Microsoft Store version is not supported by this release. |
| **A PC VR headset with an OpenXR runtime** | Developed and tested with a Meta Quest 3 over Virtual Desktop (VDXR). Other OpenXR runtimes (Meta Quest Link, SteamVR's OpenXR runtime, Windows Mixed Reality) should work, but have not been tested yet. Your runtime must be set as the active OpenXR runtime. |
| **Motion controllers** | Made for Meta Touch controllers (A/B/X/Y, grips, triggers, thumbsticks). The code also has bindings for Valve Index, HTC Vive, Windows Mixed Reality and Steam Frame controllers. Those have not been tested yet. The thumbrests are not needed (off by default; see [CONTROLS.md](CONTROLS.md)). On Index controllers the trackpad presses are LB and RB, and the system button opens the Data menu (not on SteamVR). |
| **Microsoft Visual C++ runtime (x64), 14.51 or newer** | The installer checks it and offers Microsoft's download. Installing by hand: get the [latest x64 runtime](https://aka.ms/vc14/vc_redist.x64.exe) from Microsoft. |
| **No ViGEmBus driver needed** | The mod gives the game its own virtual Xbox controller through Windows' gamepad list. If that ever fails, it falls back to the [ViGEmBus](https://github.com/nefarius/ViGEmBus/releases/tag/v1.22.0) driver when it is installed (the log says which way it used). |
| **Windows 10 or 11, 64-bit, a CPU with AVX2** | The release is built with AVX2. A CPU that runs Starfield should have it. |
| **A strong graphics card** | The code has no minimum, but VR is heavy. An NVIDIA RTX card is recommended: each eye keeps its own DLSS history, and the laser sight's dot lands on what you point at only with DLSS. Without DLSS (FSR, TAA) the game still runs, but the dot sits at a fixed distance. Foveated shading needs a card with variable rate shading tier 2. |

SFSE and the Address Library are **not** needed.

---

## Headsets and controllers

What has been run so far, and what each setup needs. "Reported" means a player has run it; "not tested" means the mod has
bindings for it but nobody has confirmed them yet. Please report how your setup works (attach `sfvr_log.txt`).

| Headset / controllers | Runtime | Status | What to set or know |
| - | - | - | - |
| **Meta Quest 3** (Touch controllers) | Virtual Desktop (VDXR) | Developed and tested | The reference setup. The left menu button opens the Data menu. |
| **Meta Quest 2 / 3** (Touch) | Meta Quest Link (Meta's OpenXR runtime) | Should work, not tested | As with VDXR. |
| **Meta Quest 2 / 3** (Touch) | SteamVR (Steam Link, or Virtual Desktop in SteamVR mode) | Reported | SteamVR keeps the left menu button for its dashboard: open the Data menu with the **shift: hold the left trigger and press A** (in menus, or with a left-hand weapon chosen: hold X and Y together, then press A). If the controllers do nothing at all, **turn off Steam Input for Starfield** (Steam > Starfield > Properties > Controller > Disable Steam Input). Using VDXR or Quest Link instead avoids both. |
| **PlayStation VR2** (Sense controllers) | SteamVR | Reported | The PS button is SteamVR's: open the Data menu with the shift (hold the left trigger and press cross; in menus: hold square and triangle together, then press cross), or bind Options to the mod's **SystemButton** in SteamVR's controller bindings ([how](CONTROLS.md#when-the-menu-button-does-nothing-steamvr-playstation-vr2)). |
| **Pimax Dream Air** (Valve Index controllers) | Pimax Play's OpenXR runtime | Reported | **Turn passthrough off** in Pimax Play, or the headset shows a black screen. The Index's system button opens the Data menu; its **trackpad press** is LB/RB; the grip counts at a normal squeeze. |
| **Valve Index** (Index controllers) | SteamVR | Not tested | SteamVR keeps the system button: use the shift for the Data menu (hold the left trigger and press the right A; in menus: hold the left A and B together, then press the right A). Trackpad press = LB/RB. |
| **Steam Frame** (Steam Frame controllers) | SteamVR | Not tested | Its own bindings: A/B/X/Y on the right controller as printed, bumpers = LB/RB, the left D-pad, View = Back in menus, Menu = Data menu. |
| Vive wands, Windows Mixed Reality | SteamVR / WMR | Not tested | Bindings exist; their click grips count as a full squeeze. |

**Settings every setup needs:**
- Starfield **1.16.244 (Steam)**; your headset's software set as the active **OpenXR runtime**.
- In the game: **Display Mode: Windowed** (required: full screen gives a black screen) and **Frame Generation off**. DLSS recommended.
- **Pimax:** passthrough off.
- **SteamVR:** the Data menu by the shift (hold X and Y, then press A); Steam Input off for Starfield if the controllers do nothing.
- **VectorXR:** keep its Frame Generation off for Starfield for now (it can hang the graphics card when it switches on).
- Controllers without thumbrests (Index, Frame, Vive, WMR) get LB/RB from the trackpad press (Index) or the bumpers (Frame); on
  any controller the gestures also work (grenade from your shoulder, palm push for powers, scanner at your right temple).

**The view on every headset.** The mod draws each eye with the field of view, eye distance and shape your headset reports, so
nothing needs setting for the picture to line up:
- Each eye's picture takes the shape of the view it is drawn with, with as many pixels as your headset recommends (F11 >
  Advanced > "The view's framing" > "Square pixels", on). The HUD is not stretched, and the picture is as sharp across as up and
  down. This matters most on headsets with a lopsided view (PlayStation VR2, Vive Pro 2, Valve Index, Pimax).
- The HUD has the same size and depth on every headset. The HUD size and HUD depth settings mean what they do on a Quest 3.
- **Canted headsets** are headsets whose eyes face slightly outward: older Pimax 5K, 8K and 8KX with Parallel Projections off,
  StarVR One, and Windows Mixed Reality by a fraction of a degree. On these the mod draws both eyes facing straight ahead, each
  a little wider, so the eyes line up in every eye mode ("Parallel views", on). The fps stay the same and the picture is a
  little less sharp, because the same pixels cover a wider view. You can turn **Parallel Projections on in Pimax Play** for
  these models (and use StarVR's Compatible mode); the result is the same.
- Headsets whose eyes face straight ahead are not changed: Quest, Valve Index (SteamVR reports it that way), Steam Frame,
  PlayStation VR2, Pimax Crystal and Dream Air, Vive, Bigscreen Beyond, Varjo, Pico.
- **Very wide headsets** can draw less of the view for more fps: Settings > VR > "Field of view limit" (off by default). At
  80%, each edge is drawn 80% of the way out with black beyond, and the picture has about 64% of the pixels.
- The log (`sfvr_log.txt`, lines starting "[Headset] (fix214) framing") lists what your headset reports. Please attach it when
  you report how a headset looks.

---

## Installation

### 1. The installer (recommended)

Download `Starfield2VR-Setup-<version>.exe` from the [release](https://github.com/Kingmemarley/Starfield2VR/releases) and run it with the game and Mod Organizer 2 closed. It offers two install types:
- **Star Wars Genesis (Mod Organizer 2)**: adds the mod to the modlist as its own mod with a `Root` folder (for Root Builder) and turns it on in the profiles.
- **Steam game folder**: copies the files next to `Starfield.exe`.

It finds the folders itself (or lets you browse), checks the game version, moves another mod's `dxgi.dll` aside only if you agree (and puts it back on uninstall), and offers Microsoft's Visual C++ runtime if yours is too old. Uninstall it from Windows Settings > Apps. Then set your OpenXR runtime (step 2) and check the game settings (step 4).

To install by hand instead, follow steps 2 to 4.

### 2. Set your OpenXR runtime

Make your headset's software the active OpenXR runtime:
- **Virtual Desktop**: in the streamer's settings, choose VDXR as the OpenXR runtime.
- **Meta Quest Link**: Meta Quest Link app > Settings > General > OpenXR Runtime > set as active.
- **SteamVR**: SteamVR Settings > OpenXR > set SteamVR as the OpenXR runtime. SteamVR keeps Touch's left menu button (and Index's system
  button) for its own dashboard: open the Data menu with the shift: hold the left trigger and press A (in menus: hold X and Y together, then press A; see
  [CONTROLS.md](CONTROLS.md#when-the-menu-button-does-nothing-steamvr-playstation-vr2)).

### 3. Copy the two files

From the [release](https://github.com/Kingmemarley/Starfield2VR/releases), copy **`dxgi.dll`** and **`openxr_loader.dll`**
into the folder that holds `Starfield.exe`. On Steam that is usually:

```
<your Steam library>\steamapps\common\Starfield\
```

### Mod Organizer 2

Both files must end up next to `Starfield.exe`, not in `Data`.
- **With Root Builder**: make a mod with a `Root` folder, put the two files in `Root`, and enable the mod.
  Files the mod writes while the game runs (its `sfvr` folder) then end up in MO2's `overwrite\Root\sfvr`.
- **Without Root Builder**: copy the two files into the real game folder by hand.

### Vortex

Not tested yet. The two files must end up next to `Starfield.exe`, not in `Data`. If you are not sure Vortex puts them
there, copy them into the game folder by hand.

### 4. Game settings

- **Display mode: Windowed (required).** Settings > Display > Display Mode. Full screen results in a black screen in the
  headset: the mod resizes the game's window to each eye's picture size, which is usually taller than your monitor, and
  full screen can't take that size.
- **Pimax headsets: passthrough off (required).** In Pimax Play, turn passthrough off before starting the game, or the
  headset shows a black screen.
- **Frame Generation: off.** It is not supported.
- DLSS is recommended (see Requirements).
- Using the gun sight? Turn the game's own crosshair off (Settings > Interface).
- Keep the game's controller vibration on if you want to feel hits and explosions.
- The original starfield2vr also suggests: V-Sync off, motion blur off, depth of field off, and dynamic resolution off.
  These have not been re-tested with this mod.

---

## First start

1. Start your VR runtime (for example Virtual Desktop) first, then start Starfield the way you usually do (Steam, or MO2).
2. At the main menu the game window fits your monitor, and the menu is on a panel in the headset. Point a controller at it
   and pull the trigger to click.
3. **Recenter.** The mod recenters your view after every loading screen (Settings > VR > "Recenter after loading screens", on
   by default). To recenter at any time: Settings > VR > tick **Recenter now** (it unticks itself). Sit or stand the way you
   will play, and look straight ahead.
4. **Seated or standing** is worked out by itself after each recenter, from how high your eyes are above the floor:
   - below 1.3 m you count as **seated**, and your movement is used 1:1;
   - standing, your head and hand movement are scaled so your eye height matches your character's ("Match your height to the
     character's", on by default);
   - "Real crouch" (bend the body when you crouch in real life) is off by default. It is meant for standing play.
5. **The VR tab: the main VR settings.** Pause > Settings > **VR** (also from the main menu's Settings), used with the
   controllers like the rest of the game's Settings:
   - **Recentring**: Recenter now, Recenter after loading screens.
   - **View**: Eye mode, Mono in menus (off by default: menus stay in stereo when you play in stereo, which costs more video
     memory and fps in menus; on: menus show one picture for both eyes, lighter), Sharpness (resolution).
   - **Body**: Body and motion controls; Body height and Body forward / back (move your body down or up, back or forward
     against your head, in cm; by default 7 cm lower and 5 cm back, 0 and 0 the older placement; your view and hands stay
     put and the arms follow; also in F11 > Advanced > Body, where you can drag them in play and watch the body move); Hide
     upper neck (on by default: the upper half of the neck is not drawn, as the head is not; the collar stays); Seat: view
     at the body's eyes (sitting in a chair or the pilot's seat of a landed ship, your view starts at your seated body's
     eyes; leaning more than 15 cm from where you sat is held back softly, never past 30 cm).
   - **Turning**: Turn mode, Snap angle, Smooth turn speed.
   - **Controllers**: Left-handed, Target with your hand (on by default: below), Gun sight (Laser by default: the red
     beam from your gun and its dot where shots go; Dot only: just the dot; Off: nothing, use the game's crosshair, Settings >
     Interface), Scopes (on by default: below), Face buttons as printed, Thumbrests as LB/RB (off by default), Controller vibration,
     Vibration strength.
   - **Buttons in play** (a group of its own): what A, B, X, Y and the two triggers do in play (Use, Grenade, Power, Reload,
     Hand scanner, Jump, Crouch, Fire, Shift, Nothing). Defaults: A Use, B Grenade, X Reload, Y Hand scanner, left trigger
     Shift, right trigger Fire. Menus unchanged.
   - **Scopes**: on (the default), aiming down a scoped gun's sights (the right grip) no longer shows the game's flat black
     scope overlay. Bring the scope's line to your dominant eye (within about 5 cm of it, up to 45 cm behind your hand; once you
     look through it, it stays until 8 cm) and that eye sees through the scope: a round eyepiece, black around it, magnified by
     the game's own zoom for that scope, with a crosshair exactly where your shots land at every distance (the gun sight's dot and
     laser are hidden meanwhile). In full stereo with the right eye
     dominant this is a real view through the scope (the right eye's view is drawn from the scope: no fps cost); in mono, or
     with the left eye dominant, it is a magnified part of the picture (softer; in mono the scope itself is hidden while you
     look through it). Not with the eyes taking turns yet (the game's own overlay then, as before). Off: the game's own
     overlay, as before. The eyepiece's size, the eye box and the magnification used when the game's zoom is not known are in
     F11 > Advanced > Aiming, powers and grenades.
   - **Target with your hand**: on (the default), the "Take / Open / Talk" prompt is always for what your main hand points at (the left one
     when left-handed), out to the game's own reach, also with a weapon out: never for what your head looks at. What is near
     your hand still comes first. While you squeeze a grip (a grab, the gravity gloves, climbing) only what is near your hand
     counts, as before. Off: with your weapon put away the prompt is for what is near your hand, with a weapon out for what
     your head looks at. Menus, conversations, build mode, the pilot's seat and the hand scanner stay as they are.
   - **HUD**: HUD size. **Climbing**: Climb with your hands, Climbing pull.

   The game's Defaults button resets every row of that tab to the mod's defaults, the eye mode (Full stereo) and the
   sharpness (1.0) too. They are saved in the mod's own settings file, with the F11 menu's settings. (If the VR tab cannot
   be added, for example on another game version, they are on F11's Main tab instead. If the tab is not shown, for example
   because another mod replaces the Settings menu, turn on F11 > Advanced > "Show the main VR settings here too".)
6. **The mod's menu (F11).** Press **F11** on the keyboard (only F11 opens it). In the headset it is
   on a panel of its own, put in front of you each time it opens: point a controller at it and pull the trigger to click,
   push that controller's stick up or down to scroll. On the monitor, use the mouse. The game gets no input while it is open.
   It has three tabs:
   - **Main**: this menu's own size and distance in the headset, and Save settings (and a line saying the main VR settings
     are in the game's Settings > VR tab).
   - **Advanced**: everything else, in groups by feature (body details, hands and gravity gloves, melee, people, aiming,
     climbing, the HUD, eye-mode options, DLSS, drawing for performance, menus and conversations, controllers). At its top,
     "Show the main VR settings here too" (off by default) shows the VR tab's settings in this menu as well.
   - **Debug**: tests, diagnostics and troubleshooting. Leave these as they are unless you are testing something.
7. **Eye modes and their cost.** Choose one in Settings > VR > **Eye mode**. In game, hold the **left grip** and click the
   **right thumbstick** to switch between stereo and mono: a short buzz means mono, a long buzz back to stereo. With
   F11 > Advanced > "Include AER in the eye-mode button" on, each click moves on stereo > mono > AER > stereo instead (a
   short buzz means mono, a long buzz AER, a medium buzz stereo). AER chosen in the menu goes to stereo at the next click.

   | Mode | What you see | Cost |
   | - | - | - |
   | **Full stereo** (default) | Both eyes drawn every frame: real depth | The heaviest: the world is drawn twice each frame |
   | **Mono** | One picture for both eyes, a new one every frame: no depth | The lightest |
   | **AER** | One eye drawn each frame, the other eye's last picture shown with it | One view a frame, like mono, so it should run close to mono's frame rate (not measured yet). Each eye gets a new picture every other frame |

   - The eye mode "Stereo, eyes take turns" is cheaper than full stereo, but each eye gets a new picture only every other
     frame.
   - Menus are shown in the eye mode you play in by default: in stereo when you play in stereo (full stereo's eyes take
     turns in menus; AER shows menus in mono either way). That costs more video memory and gives fewer fps in menus than
     mono. A menu opened with video memory nearly full (less than about 0.75 GB left), or going over it, is shown in mono
     anyway. For mono in every menu (lighter, more fps in menus), turn on Settings > VR > "Mono in menus" (also F11 >
     Advanced > "Mono while a game menu is shown"); turned off again, it counts from the next menu.
   - When video memory is full, a switch to a heavier mode (from mono to stereo or AER, or to full stereo) is refused and you
     feel **two short buzzes**. Try again a few seconds later. A switch to a lighter mode is always made.
   - Mono and AER need OpenXR.
   - The mod also lowers some costs by default:
     - foveated shading (the lens edges shaded coarsely);
     - the right eye reusing the left eye's sun shadows;
     - cheaper clouds and grass shadows. These are changed in memory only, never in your INI files.
   - **Sharpness** (Settings > VR; the OpenXR resolution scale) is 1.0 by default: the size your runtime asks for. A change
     is applied when you close the menu (changed at the main menu, you see it once a save is loaded), so the headset's images
     are remade once, not at each step. Higher is sharper but costs frame rate and video memory; lower gives more fps but a
     blurrier picture (1.0 has about 1.56 times the pixels of 0.8, the default before this version; a config that still had 0.8
     starts at 1.0 once, and 0.8 chosen again after that stays).

---

## Controls

The full guide is in **[CONTROLS.md](CONTROLS.md)**. The basics (default layout):

| Input | What it does |
| - | - |
| Left thumbstick | Move. Click: sprint |
| Right thumbstick | Turn (snap 45 degrees by default). Up: jump, down: crouch (on foot, with "Level view" on). Click: melee |
| Right trigger | Fire |
| Right grip | Aim (weapon out). Grab (weapon put away) |
| Left grip | Grab. Hold it for combos |
| Right **A** | Use / activate / talk. In menus: select |
| Right **B** | Grenade: hold to ready it (in your hand while no weapon is out), let go to throw it with your swing (or your power, with B set to Power in Settings > VR > "Buttons in play": aimed with your hand when no weapon is out). In menus: back. (With "Level view" off: sneak) |
| Left **X** | Reload. Hold: put weapons away or draw them. In menus: drop, transfer |
| Left **Y** | Hand scanner on or off. In menus: favorite. (With "Level view" off: jump) |
| Left thumbrest (touch) | Hand scanner on or off. Only with Settings > VR > "Thumbrests as LB/RB" on (off by default) |
| Right thumbrest (rest your thumb) | Grenade button. Lift your thumb to throw. Only with "Thumbrests as LB/RB" on |
| Buttons in play | Settings > VR: choose what A, B, X, Y and the triggers do in play (Use, Grenade, Power, Reload, Hand scanner, Jump, Crouch, Fire, Shift, Nothing). Defaults as in this table. Menus unchanged |
| Left menu button | Data menu. With the left grip held, in menus: the menu's View. First / third person can't be switched from the controllers |
| Left trigger (held), or left **X** + **Y** held together (the shift) | While held: right **A** = Data menu (in the Data menu: the pause menu), left / right trigger = LB / RB, right stick = D-pad, right **B** = nothing; with the left trigger, left **Y** = LB (the hand scanner), also with the hand scanner up (left trigger + right trigger = RB there). Works on every headset, also where the menu button doesn't reach the game (for example SteamVR). The left trigger is the shift in play by default (left trigger + right A: the Data menu); in the Data menu (a menu) use the X + Y shift + A for the pause menu (there a lone X or Y waits about 0.1 s). No shift on the Steam Frame (it has Menu and View) |
| Palm pushed out, grip held | Your power |
| Right grip behind right shoulder | Take a grenade, throw it with your arm |
| Trigger at left / right temple | Flashlight / hand scanner |
| Left grip, then left trigger | Favorites wheel |
| Left grip + right stick click | Eye mode: stereo or mono (AER too, if included in F11 > Advanced) |
| Left grip + left stick click, or F12 | Flat screen on or off |
| F11 (keyboard) | The mod's menu; in the headset its close button closes it too |

The game actions above are Starfield's default gamepad actions for the buttons the mod sends. If you changed the game's
controller bindings, they change here too.

The face buttons send the game the button printed on them, so the game's button prompts match your controllers. The
layout of earlier versions (right B = jump, left X = sneak and back, left Y = reload) is Settings > VR > "Face buttons as
printed", turned off.

---

## Settings

Everything is saved in the **`sfvr`** folder next to `Starfield.exe` (with MO2 and Root Builder: `overwrite\Root\sfvr`):

| File | What it is |
| - | - |
| `config.txt` | All the mod's settings (plain text). Delete it to go back to the defaults. |
| `sfvr_log.txt` | This session's log. |
| `sfvr_log_previous.txt` | The previous session's log. |
| `imgui.ini` | The F11 window's layout. |
| `stereo_*_left.jpg` / `_right.jpg` | Stereo screenshots (F11 > Debug > Stereo (diagnostics) > Save Stereo Screenshot). |

Settings are saved when the F11 menu opens or closes, when you change a setting on the VR tab, and when the game exits.
There is also a "Save settings" button (F11 > Main). The settings on the game's Settings > VR tab are the same ones.

Some defaults worth knowing:

| Setting | Default | Where |
| - | - | - |
| Turning (right stick) | Snap, 45 degrees (smooth speed 1.0) | Settings > VR |
| Level view | On | F11 > Advanced > View on foot |
| Body and motion controls | On | Settings > VR |
| Body height / Body forward / back | -7 cm / -5 cm (minus is lower / further back; 0 and 0: the placement of earlier versions) | Settings > VR (also F11 > Advanced > Body) |
| Hide upper neck | On | Settings > VR (also F11 > Advanced > Body) |
| Seat: view at the body's eyes | On | Settings > VR (also F11 > Advanced > Body) |
| Real crouch | Off | F11 > Advanced > Body |
| Face buttons as printed | On (off: the old layout) | Settings > VR |
| Alternative joy layout | Off | F11 > Advanced > Controller layout and vibration |
| Left-handed | Off | Settings > VR |
| Target with your hand | On | Settings > VR (also F11 > Advanced > Hands) |
| Eye mode | Full stereo | Settings > VR |
| Include AER in the eye-mode button | Off | F11 > Advanced > Eye modes and recentring |
| Mono in menus | Off (menus in your eye mode; mono when video memory is nearly full) | Settings > VR (also F11 > Advanced > Eye modes and recentring) |
| Sharpness (resolution scale) | 1.0 | Settings > VR |
| Menu size / distance in the headset | 1.1 m tall / 1.75 m | F11 > Main |
| Favorites wheel | On | F11 > Advanced > Aiming, powers and grenades |
| Climbing | On (pull 1.0x) | Settings > VR (also F11 > Advanced > Climbing, ladders and workbenches) |
| Gravity gloves | On (reach 5 m) | F11 > Advanced > Hands |
| Impact melee | On (2.2 m/s, instant hits) | F11 > Advanced > Melee and throwing |
| Powers by pushing your palm | On (1.5 m/s) | F11 > Advanced > Aiming, powers and grenades |
| Grenades from your shoulder | On | F11 > Advanced > Aiming, powers and grenades |
| Gun sight, with its laser | On (Laser) | Settings > VR > "Gun sight": Laser / Dot only / Off (also F11 > Advanced > Aiming, powers and grenades) |
| Scopes (look through a scope with your dominant eye) | On (eyepiece 30 degrees, eye box at least 5 cm, 4x when the game's zoom is not known) | Settings > VR (also F11 > Advanced > Aiming, powers and grenades) |
| The grips as LB and RB in the scanner (also the star map, build mode and character creation) | On | F11 > Advanced > Conversations, the scanner and menus |
| Recenter after loading screens | On | Settings > VR |
| HUD size | 40% (of a Quest 3's view: about 58 degrees across on every headset) | Settings > VR |
| HUD depth | 150 (a Quest 3's pixels: about 0.31 m for eyes 63.5 mm apart, the same on every headset) | F11 > Advanced > HUD and the aim's look |
| Field of view limit | Off (the whole view) | Settings > VR (also F11 > Advanced > The view's framing) |
| Square pixels | On | F11 > Advanced > The view's framing |
| Parallel views (canted headsets) | On | F11 > Advanced > The view's framing |

---

## Compatibility

- The game loads the mod as **`dxgi.dll`**. Only one file can have that name, so another mod that also needs its own
  `dxgi.dll` in the game folder cannot be installed at the same time. ReShade is often installed that way. Running ReShade
  under another file name alongside this mod has not been tested yet.
- The mod needs no SFSE, no Address Library and no plugin (`.esm` / `.esp`). It should work alongside SFSE, its plugins and
  normal data mods, but that has not been tested yet.
- Each feature checks the game's code before it uses it. If the game is another version, or another mod changed the same
  code, that feature stays off and the log says why. Some of these log lines name 1.16.236 even in the 1.16.244 build.
- If Steam updates Starfield past 1.16.244, the mod's features switch off until there is a new build. To stay on 1.16.244,
  set Steam's update option for Starfield to "Only update this game when I launch it", or play from a copy of the game folder.

### VectorXR

[VectorXR](https://github.com/DienerTech/vectorxr) is an OpenXR layer (a separate program) whose Frame Generation makes
extra headset frames from the game's. It has had a first test with this mod (Quest 3, Virtual Desktop). If you use it:

- Use VectorXR **0.20.2 or newer** (it fixed a crash when a game restarts VR on Virtual Desktop, which this mod can do).
- Use Frame Generation only with the eye mode **mono** or **full stereo**, never **AER**: it makes new frames from the
  first picture of both eyes, and AER's frames carry one new eye and one older one. The mod warns in its log, and on the
  F11 Main tab, when it sees Frame Generation running with AER.
- Follow VectorXR's own setup: **Virtual Desktop's SSW set to Disabled** (not Automatic), the headset at its full refresh
  rate, the game reaching at least half the refresh rate on its own first, and a restart of the game after turning Frame
  Generation on. With SSW on, Frame Generation keeps switching itself on and off; if it still does, try VectorXR's frame
  rate **Auto** instead of Dynamic.
- While Frame Generation may run, menus over the world as it was (the opaque ones) show the soft light or darkness behind
  their panel instead of the world, and see-through menus keep the live world behind them: the mod keeps the frame laid out
  as in play, because Frame Generation hung the graphics card with the layout used behind menus before. With Frame
  Generation off for Starfield in VectorXR, menus look as without VectorXR.
- Leave VectorXR's **Pivot**, **Depth** and **Turbo** off for Starfield: the mod does its own head tracking, eye placement
  and frame pacing. VectorXR's on-screen display is fine.
- The mod's log lists the OpenXR layers it sees at start ("OpenXR API layers: ..."), and, with VectorXR's layer present,
  Frame Generation's state as it changes ("VectorXR: ...").

---

## Known limitations

- **The 1.16.244 build has had little testing.**
  - It is the same code as the 1.16.236 build. Every place the mod uses in the game is looked up in a table made from both
    versions' `Starfield.exe`.
  - In a short test on 1.16.244 every feature started. Most play-testing was done on 1.16.236.
  - Please report anything that behaves differently.
- **Full stereo is heavy**: it draws the world twice per frame. Use mono or AER if your frame rate is too low.
- **Frame Generation**: the game's own (DLSS Frame Generation) does not work with the mod. VectorXR's, an OpenXR layer,
  has had a first test: see [VectorXR](#vectorxr) below.
- **SteamVR's own API (OpenVR)** is not part of this release. Use an OpenXR runtime (SteamVR has one too). Mono, AER, full
  stereo, the menu pointer and the favorites wheel need OpenXR.
- The **favorites wheel** is off with "Left-handed" (Swap Controller Inputs) or the alternative joy layout. The game's own favorites
  menu is used instead.
- **Left-handed play** (Settings > VR > "Left-handed") and **controllers other than Meta Touch** have not been tested yet.
- **Build mode** is only partly tested:
  - full stereo stands down while you build (the eyes take turns);
  - outdoor outpost building and some build menus (such as the fabricator) have not been tried.
- The **star map** (and a planet's view) shows its own 3D scene, not the live world behind it.
- **Climbing on moving lifts** does not move with the lift.
- The **gravity gloves** do not pull bodies.
- The **F11 menu** is used with a controller's pointer only on its own panel in the headset (OpenXR, an 8-bit game picture).
  Otherwise (OpenVR, or HDR on) it is drawn into the game's picture and needs the mouse.
- In busy cities the "people near your hands" checks cost a little frame time.
- The laser sight's dot lands on surfaces only with DLSS.

---

## Troubleshooting

- **The headset shows a black screen, or the picture is the wrong shape.** Set the game's display mode to Windowed (Settings >
  Display). With a Pimax headset, also turn passthrough off (below).
- **Pimax: the headset shows a black screen.** Turn off passthrough in Pimax Play, then restart the game. (With a Pimax
  headset the mod says so at the top of the game window for the first 30 seconds, and in F11.)
- **The controllers do nothing in the game (SteamVR).** Turn off Steam Input for Starfield (Steam > Starfield > Properties >
  Controller > Disable Steam Input), then restart the game.
- **The Data menu does not open with the menu button** (SteamVR, PlayStation VR2): hold the left trigger and press the right A
  (in menus: hold left X and Y together, then press A; with the shift the triggers are LB and RB, the right stick the D-pad). See
  [CONTROLS.md](CONTROLS.md#when-the-menu-button-does-nothing-steamvr-playstation-vr2).

---

## Uninstall

1. Installed with the installer: uninstall Starfield2VR in Windows Settings > Apps (it puts back what it moved aside). By hand: delete `dxgi.dll` and `openxr_loader.dll` from the game folder (or disable the mod in MO2).
2. Delete the `sfvr` folder next to `Starfield.exe` (with MO2: `overwrite\Root\sfvr`).
3. If you installed ViGEmBus for an earlier version of the mod, you can uninstall it (Windows Settings > Apps) if nothing else uses it.

Possible leftovers (not tested yet):
- **Field of view.** While it runs, the mod sets the game's field of view and aspect limits to the headset's. It does not
  write them to your INI files, but the game might save them when you change a setting. If your field of view looks
  wrong after uninstalling, set it again in Settings > Display.
- **Weapon and grenade copies.** The left-hand weapon and a grenade in your hand are shown as copies in the world. The mod
  removes them when a save brings one back. Without the mod, a save made while one was shown might have a loose copy
  lying in the world. Put the left weapon away and save again before you uninstall.

---

## Reporting bugs

Open an [issue](https://github.com/Kingmemarley/Starfield2VR/issues) and attach **`sfvr\sfvr_log.txt`**. If you
restarted the game after the problem, attach `sfvr_log_previous.txt` too. Please say:

- what you did and what you saw: what looked wrong, or what did not work;
- roughly when it happened, so it can be found in the log;
- your headset and runtime (for example Quest 3 + Virtual Desktop), and the eye mode (stereo, mono or AER);
- your game version, and whether you use MO2 or Vortex.

The log starts with the game version the mod found and which features started.

---

## Building from source

You need Visual Studio 2022 or newer with "Desktop development with C++", Git, and internet access for the first
configure. From an **x64 Native Tools Command Prompt**:

```
:: Starfield 1.16.244 (the release build)
cmake --preset build-release-no-debug-msvc-1.16.244
cmake --build --preset release-no-debug-msvc-1.16.244

:: Starfield 1.16.236
cmake --preset build-release-no-debug-msvc
cmake --build --preset release-no-debug-msvc
```

- The DLL is `build/<preset folder>/dxgi.dll`. `openxr_loader.dll` is in `shipping/`.
- Details: [BUILDING.md](BUILDING.md).
- How the 1.16.244 port table is made from the two versions' `Starfield.exe`, and how to port to another version:
  [docs/PORTING.md](docs/PORTING.md).

---

## Credits

- **Mutar**, [starfield2vr](https://github.com/mutars/starfield2vr) (MIT): the VR mod this project is built on. The
  1.16.244 offsets of its core come from pull request #9 on that repository.
- **AetherianArtificer**, [starfield2vr fork](https://github.com/AetherianArtificer/starfield2vr) (MIT): the visible body and
  its IK (`src/CreationEngine/body`), the tracking-space mapping (`src/CreationEngine/vr/TrackingSpace`) and the muzzle
  code (`src/CreationEngine/MuzzleFire`) were ported from it.
- **Homard**, StarfieldVR3 (another starfield2vr fork; its source used with permission): the model for the face buttons as
  printed, the F11 menu as a panel in the room, the body's place behind the eyes, the weapon steadiness work (the grip lock, the
  virtual stock) and the mining cutter's beam along the barrel, and a check of the virtual controller against its own.
- **praydog**, [REFramework](https://github.com/praydog/REFramework) (MIT): the VR layer in `extern/vrcore` (the D3D12
  hooks, the OpenXR runtime code, eye submission) is based on it.
- **Nefarius**, the [ViGEmBus](https://github.com/nefarius/ViGEmBus) driver, the fallback way to give the game a controller.
- Several features are modelled on Skyrim VR and Fallout 4 VR mods, as the code's comments note:
  - HIGGS and PLANCK: grabbing, the gravity gloves, physical people;
  - ROCK: hands in Fallout 4 VR;
  - Spell Wheel VR: the favorites wheel;
  - Weapon Throw VR: melee throws;
  - VR Climbing: climbing;
  - Resident Evil 4 VR's laser sight.

Libraries built into `dxgi.dll`, and the OpenXR loader shipped beside it. The full texts are in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

| Library | License |
| - | - |
| [bddisasm](https://github.com/bitdefender/bddisasm) | Apache 2.0 |
| [DirectXTK12](https://github.com/microsoft/DirectXTK12) | MIT |
| [GLM](https://github.com/g-truc/glm) | Happy Bunny or MIT |
| [Dear ImGui](https://github.com/ocornut/imgui) (with parts of stb) | MIT (stb: MIT or public domain) |
| [kananlib](https://github.com/cursey/kananlib) | Boost Software License 1.0 |
| [OpenVR](https://github.com/ValveSoftware/openvr) (headers and import library) | BSD 3-Clause |
| [OpenXR SDK](https://github.com/KhronosGroup/OpenXR-SDK) and its loader, `openxr_loader.dll` (with JsonCpp) | Apache 2.0 (JsonCpp: MIT or public domain) |
| [safetyhook](https://github.com/cursey/safetyhook) | Boost Software License 1.0 |
| [spdlog](https://github.com/gabime/spdlog) (with fmt) | MIT |
| [ViGEmClient](https://github.com/nefarius/ViGEmClient) | MIT |
| [Zydis](https://github.com/zyantific/zydis) (with Zycore) | MIT |
| [nlohmann/json](https://github.com/nlohmann/json) (`extern/vrcore/third_party`) | MIT |

---

## License

MIT. See [LICENSE](LICENSE), [extern/vrcore/LICENSE](extern/vrcore/LICENSE),
[extern/vrcore/LICENSE.REFramework](extern/vrcore/LICENSE.REFramework) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
The game-structure headers in `sdk-lite/` very likely derive from CommonLibSF and are under GPL-3.0-or-later with CommonLibSF's
modding and linking exceptions (see [sdk-lite/LICENSE.md](sdk-lite/LICENSE.md)). The compiled mod includes them, and its full
source is in this repository.

Starfield is a trademark of Bethesda Softworks / ZeniMax Media. This is a fan-made mod, not affiliated with or endorsed by
them.
