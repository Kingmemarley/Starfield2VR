# Starfield2VR controls

This guide uses Meta Touch (Quest) names:

- **Left controller:** X (lower button), Y (upper button), the menu button (three lines).
- **Right controller:** A (lower button), B (upper button).
- **Both:** trigger (index finger), grip (middle finger), thumbstick (it also clicks), and **thumbrest**: the flat spot next
  to the face buttons where your thumb rests. The mod can tell when your thumb touches it.

Everything here is the **default layout**. The [old face-button layout](#face-buttons-the-old-layout),
[Alternative Joy Layout](#alternative-joy-layout), [left-handed play](#left-handed-play-swap-controller-inputs) and
[other controllers](#other-controllers) are at the end.
Parts that have not been tested yet say so.

## Contents

- [How the mod talks to the game](#how-the-mod-talks-to-the-game)
- [Moving and looking](#moving-and-looking)
- [Guns](#guns)
- [Melee](#melee)
- [Dual wielding (a weapon in your left hand)](#dual-wielding-a-weapon-in-your-left-hand)
- [Hands and grabbing](#hands-and-grabbing)
- [People](#people)
- [Powers](#powers)
- [Grenades](#grenades)
- [Hand scanner and flashlight](#hand-scanner-and-flashlight)
- [Climbing and ladders](#climbing-and-ladders)
- [Menus](#menus)
- [Conversations](#conversations)
- [Favorites wheel](#favorites-wheel)
- [Star map](#star-map)
- [Character creation](#character-creation)
- [Build mode](#build-mode)
- [The pilot's seat](#the-pilots-seat)
- [Eye modes, flat screen and the mod's menu](#eye-modes-flat-screen-and-the-mods-menu)
- [Face buttons: the old layout](#face-buttons-the-old-layout)
- [Alternative Joy Layout](#alternative-joy-layout)
- [Left-handed play (Swap Controller Inputs)](#left-handed-play-swap-controller-inputs)
- [Other controllers](#other-controllers)
- [Settings that change the controls](#settings-that-change-the-controls)

---

## How the mod talks to the game

The mod gives the game a virtual Xbox controller (no driver needed) and turns your VR controllers into its buttons.
So the game's own controller bindings still apply. The right-hand column shows Starfield's **default** gamepad action. If
you changed the game's bindings, that column changes too.

| VR input | Gamepad button it sends | Starfield's default action |
| - | - | - |
| Right **A** | A | Use / take / talk. Hold on an object: the game's own grab. In menus: select |
| Right **B** | RB in play (held while B is), or LB + RB tapped when set to Power (Buttons in play); B in menus | In play: grenade: hold to ready it (it shows in your hand while no weapon is out), let go to throw it with your swing (no swing: where the game aims); or your power when B is set to Power in Settings > VR > "Buttons in play" (aimed with your hand when no weapon is out, else as the game aims). In menus: back. With "Level view" off, and in the hand scanner: B (sneak; the scanner's back) |
| Left **X** | X | Reload. Hold: put your weapon away or draw it. In menus: drop, transfer (see the hints) |
| Left **Y** | LB in play, a tap; Y in menus | In play: hand scanner on or off. In menus: favorite (see the hints). With "Level view" off: Y (jump; in the air the boost pack) |
| Left trigger (default "Shift"), or left **X** and **Y** held together: the **shift** | Nothing by themselves | While held: right **A** = Start, left / right trigger = LB / RB, right thumbstick = D-pad, right **B** = nothing; with the left trigger (a button set to Shift) left **Y** = LB, and it works with the hand scanner up too (see below) |
| Left thumbstick | Left stick | Move |
| Left thumbstick click | Left stick click | Sprint |
| Right thumbstick left / right | Right stick | Turn (see [Moving and looking](#moving-and-looking)) |
| Right thumbstick up / down, on foot | Y / B | Jump (held while pushed) / crouch (a tap). Only with "Level view" on (default) |
| Right thumbstick click | Right stick click | Melee |
| Right trigger | RT | Fire |
| Right grip | LT | Aim |
| Left thumbrest, touched (only with "Thumbrests as LB/RB" on: off by default) | LB, a short tap | Hand scanner on or off |
| Right thumbrest, thumb resting (only with "Thumbrests as LB/RB" on: off by default) | RB, held while your thumb rests there | Grenade (thrown as your thumb lifts) |
| Left menu button | Start (Menu) | Data menu |
| Left grip held + left menu button (menus and build mode only) | Back (View) | The menu's View (for example missions in the star map). Never in play: first / third person can't be switched from the controllers |
| Shift + right **A** | Start (Menu), a tap | Data menu (in a menu: what Start does there, for example the pause menu from the Data menu). Works on every controller, also where the menu button doesn't reach the game (for example SteamVR) |
| Shift + left trigger | LB, a tap | Hand scanner on or off; in menus the previous tab (with the X + Y shift: the left trigger set to Shift is the shift itself) |
| Shift + right trigger | RB, held while pulled | Grenade (thrown as you let go); in menus the next tab. Left-handed with the left trigger as the shift: your gun hand's trigger is RB |
| Shift + right thumbstick | D-pad, one press for each push | Quick keys; in menus, moving through them |
| Shift + left **Y** (the left trigger or another button set to Shift held; in play and in the hand scanner) | LB, a tap | Hand scanner on or off (in the scanner: closes it). Not with the X + Y shift (Y is part of it); Y's own job is not sent for that press, and a Y pressed before the shift keeps its own job |
| Palm push (see [Powers](#powers)) | LB + RB together | Your power |
| D-pad | From the shift, or combos (see [Favorites wheel](#favorites-wheel)) | Quick keys |

- Each face button sends the game's button with the same letter, so the game's button prompts match your controllers.
  The old layout (right B = Y, left X = B, left Y = X) is one setting away: see
  [Face buttons: the old layout](#face-buttons-the-old-layout).
- **Buttons in play** (Settings > VR, "Buttons in play"; F11 > Advanced > Controller layout): A, B, X, Y, the left and the right
  trigger each have one job in play: Use, Grenade, Power, Reload / put weapons away, Hand scanner, Jump, Crouch, Fire, Shift or
  Nothing. Defaults: **A Use, B Grenade, X Reload, Y Hand scanner, left trigger Shift, right trigger Fire**. Two buttons may do
  the same job. Only in play with the face buttons as printed (not in menus, conversations, build mode, seats, the pilot's seat,
  on ladders; with the hand scanner up only a button set to the hand scanner, to close it, or to Shift works). The triggers keep
  their own jobs where they apply (the left hand's weapon, the flashlight and scanner at your temples, the left grip's favorites
  wheel and D-pad, a weapon you hold, guiding a thrown weapon). With "Level view" off, Y jumps and B crouches when no button is set
  to Jump or Crouch. With a button set to Shift, X and Y are sent at once in play and in the hand scanner (no wait for the X + Y
  shift there; it still works in menus).
- Each press keeps the job it started with until you let go (a binding changed meanwhile, or a menu opening, does not turn it
  into another): a trigger pulled before the left grip is squeezed stays its binding's, so squeeze the left grip first for the
  favorites wheel or the D-pad combo.
- **In play** (on foot in first person, with "Level view" on) **B is the grenade (or your power) and Y the hand scanner** by
  default: the right stick jumps and crouches instead. Each press keeps the job it started with until you let go. Y also closes the scanner; in the scanner
  B is its back. A B pressed within half a second after you back out of a menu, a conversation, build mode or the scanner, or
  while you climb, readies no grenade (let go and press again). Menus, conversations, build mode, seats, ladders and third
  person keep the letters' own jobs. The old layout is left as it was.
- The left trigger is the **shift** in play by default (held: right A = the Data menu, left Y = LB (the hand scanner on or off),
  the right trigger = RB, the right stick = the D-pad). Y pressed while it is held is LB for that whole press, also if you let go
  of the left trigger first. The shift works with the hand scanner up too: left trigger + right trigger = RB (held while pulled),
  left trigger + Y closes the scanner; the scanner's other buttons are as before (B its back). It keeps its own jobs (the left-hand
  weapon, the favorites wheel, the flashlight) where they apply.
- **The thumbrests send nothing by default.** Settings > VR > "Thumbrests as LB/RB" turns them on. Without them: the hand
  scanner is the right trigger at your right temple, a grenade comes from behind your right shoulder, your power is the
  palm push, and a menu's tabs are clicked with the pointer (in character creation, the star map and build mode the grips
  are LB and RB).
- The thumbrests never send LB and RB at the same time, because together they are your power. If one is already down, the
  other waits until it is let go.
- **The shift:** press left **X** and **Y** together (the second within about 0.1 s of the first) and keep them held. X and Y
  themselves are not sent then (no reload, no jump; in the old face-button layout, no B or X). A lone X or Y reaches the game about 0.1 s late (in menus, or in play when no button is set to
  Shift: by default none waits in play), for as long as you held it, so holding X still puts your weapon away. The shift works in play and in menus, not in the mod's F11 menu. While
  it is held, the right stick turns nothing; after letting go, the stick works again once it is back in the middle. The
  shift's D-pad works in play too, also with the favorites wheel on.
- While the shift is held the right **B** does nothing (it is not sent until you let it go), and the triggers are LB and RB
  only: no shot, aim or click, and none of the mod's trigger features (left weapon, favorites wheel, temples, equipping a weapon
  you hold). The right trigger's RB lasts until you let it go (the grenade is thrown then); neither trigger fires or clicks
  until released, also after you let go of X and Y. LB and RB are never sent together in play.
  The triggers' LB and RB work whatever "Thumbrests as LB/RB" says, and in the Alternative Joy Layout.
- A stick click goes to the game at once, also both sticks together. The mod's menu opens only with F11 on the keyboard.
- If you press no controller button for 30 s, the controllers count as idle and send nothing. Press any button to wake them.

---

## Moving and looking

| Input | What it does |
| - | - |
| Left thumbstick | Walk |
| Left thumbstick click | Sprint |
| Right thumbstick left / right | Snap turn, 45 degrees (default), or smooth turn. Push past about 70%, and let the stick come back before the next snap |
| Right thumbstick up | Jump (the game's Y, held as long as you push: push again in the air for the boost pack). On foot, with "Level view" on (default) |
| Right thumbstick down | Crouch (a tap of the game's B: each push switches it). On foot, with "Level view" on |
| Left **Y** / right **B** | With "Level view" off only: jump (again in the air: the boost pack) / sneak (crouch). With it on (default) they are the hand scanner and the grenade, and the right stick jumps and crouches |
| Crouching | The view drops to your crouched body's eyes ("Crouch button lowers your view") |

- The turn mode, snap angle and smooth speed are in the game's Settings > **VR** tab (on F11's Main tab only when that tab
  cannot be added, for example on another game version).
- The right stick's jump and crouch count a push that is mostly up or down (a turn's push is sideways), and the stick must
  come back before the next. They are off in menus, conversations, build mode, the hand scanner, seats and the pilot's seat,
  on ladders and in third person. With "Level view" off the stick's up and down tilt your view instead, as before.
- In menus, in the pilot's seat and in third person, the right stick is the game's own.
- First / third person can't be switched from the controllers: the game's View button is only sent in menus and build mode.
- Your body turns with your head ("Pawn Control Rotation", on by default).

---

## Guns

| Input | What it does |
| - | - |
| Right trigger | Fire. With your weapon put away, the game draws it |
| Right grip | Aim (the game's LT) |
| Left grip, squeezed at the gun's front | Two-handed aim: the gun points along the line between your hands until you let go. A left hand only resting near the gun is drawn on it but does not steer it |
| Left **X**, tap | Reload |
| Left **X**, hold | The game puts your weapons away, or draws them (both hands' weapons) |

- With the weapon out, shots follow your right hand and leave from the gun's muzzle.
- The red dot or laser shows where shots go.
  - With DLSS, the dot lands on what you point at.
  - Without DLSS, the dot sits at a fixed distance (15 m by default).
  - Turn the game's own crosshair off in Settings > Interface.

---

## Melee

| Input | What it does |
| - | - |
| Swing hard (fist, blade or gun, weapon out) | Hits what your hand or weapon swept through. With "instant hits" (default) every swing counts, with no attack animation and no oxygen cost |
| Right thumbstick click | The game's own melee: a jab where your right hand is |
| Right trigger, melee weapon in your right hand | Nothing: you swing to strike instead. With the weapon put away the trigger still draws it |
| Right grip, melee weapon out | Sends the game's LT, which blocks with a melee weapon (not tested yet). It also gets the weapon ready to throw |
| Your blade in the path of an enemy's melee hit | The hit misses and the attacker recoils (the hand buzzes) |

**Throwing your melee weapon** (a lightsaber, sword, axe...):

| Input | What it does |
| - | - |
| Squeeze the grip, swing, and let go of the grip during the swing | Throw it. The swing must be fast (at least 2.5 m/s) |
| Keep the grip squeezed before throwing | Locks onto the person nearest the line your hand points along (a buzz). The throw flies at them |
| Hold the trigger after the throw | Guide it: it turns toward where your hand points |
| Let go of the trigger | It comes back |
| Squeeze the grip again | It comes back at once |
| Do nothing | It flies on, and comes back after 20 m or 2 s. It is caught by itself when it reaches your hand |

- It hits each person on the way out and on the way back, and it bounces back off walls and the ground.
- It stays equipped: it never leaves your inventory.
- While it is away, your empty hand does not strike and the right trigger does nothing in the game.

---

## Dual wielding (a weapon in your left hand)

The game has one weapon slot. Your left-hand weapon is the mod's own copy of a melee weapon you carry.

| Input | What it does |
| - | - |
| In the **inventory**: point your **left** hand at a melee weapon, pull the **left** trigger | It goes to your left hand. Do it again on the same weapon to take it out. The left trigger on anything else does nothing |
| **Favorites wheel**: left hand on a melee weapon's slice, let go of the left trigger | It goes to your left hand |
| The game's own **favorites menu** (when the wheel is off): left trigger on a melee weapon | It goes to your left hand |
| Left trigger, in play | Draws your left-hand weapon when it is put away |
| Left **X** twice quickly (within 0.4 s) | Puts the left weapon away, or draws it again. Each press is still a reload tap for the game |
| Left **X** held 0.35 s while only the left weapon is out | Puts the left weapon away on its own |
| Swing your left hand | Strike with it |
| Left grip, swing, let go | Throw it. The left trigger guides it, and the left grip calls it back |

- To hold the same weapon in both hands you must carry two of it.
- The left weapon hides while you sit, in menus, in conversations, in the pilot's seat and on ladders.

---

## Hands and grabbing

These work with your **weapon put away, or with only your fists out**.

| Input | What it does |
| - | - |
| Squeeze a grip next to a loose object | Grab it. It sits in your hand and turns with it |
| Let go of the grip | Drop it |
| Let go while swinging | Throw it, at your hand's speed |
| Other hand: squeeze its grip on the held object | Hold it with both hands |
| Other hand: squeeze its grip away from the held object | Grab something else: one object in each hand |
| Squeeze a grip with nothing near your hand | **Gravity gloves** aim. What they will pull gets a blue mark, and turns white once locked on (with a buzz) |
| ...then flick your hand back toward you | It flies to your hand. Keep the grip squeezed, or squeeze it again within about a second, to catch it |
| Hold food or a drink at your mouth (a steady buzz), let go | Eat or drink it |
| Let go of an item behind a shoulder or at a hip (a light buzz) | It goes in your inventory |
| Hold a weapon you found, pull its trigger | Take it and equip it. Drop it, or put it in your bag, to get your old weapon back |
| Right hand near something, press right **A** | Use it. With your weapon put away, the "Take / Open / Talk" prompt is for whatever is near your hand (within 35 cm) |
| Point your hand at something, press right **A** ("Target with your hand", on by default) | Use it, out to the game's own reach, with a weapon out too (see below) |
| Hold right **A** on an object | The game's own grab. Squeezing a grip then takes it into that hand |

- **Target with your hand** (Settings > VR, on by default): the prompt is always for what your main hand points at (the
  left one when left-handed), never for what your head looks at. With your weapon put away, what is near your hand still
  comes first, and while you squeeze a grip only what is near your hand counts (grabs, the gloves and climbing work as
  before; a grab then starts a moment later, about 3 frames). With a weapon out, the gun hand's pointing line picks, with
  the game's own reach. Off: with a weapon out the prompt is for what your head looks at. Menus, conversations, build mode,
  the pilot's seat and the hand scanner stay as they are. Shooting and the gun sight do not change.
- Something too heavy for the gloves gives a long soft buzz, and the gloves skip it after that.
- The gloves reach 5 m by default. "Gloves point with" lets you aim with your hand (default), your palm, or by sighting
  along your hand.
- With any weapon out other than fists, the grips do not grab.

---

## People

With your **weapons put away** (punches: fists out).

| Input | What it does |
| - | - |
| Squeeze a grip on a standing person | Hold them standing, their arm bent toward your hand. Walk to drag them |
| Squeeze a grip on a body, or on someone knocked down | Drag them by the limb you touched. They are let go if stretched too far (0.7 m) |
| Push an open hand into someone | Bump them (light push) or make them stagger (firm push) |
| Fists out, punch hard (6 m/s by default) | Knock them down. The game gets them back up |

- Shoving or knocking down the same people again and again makes them angry (the game's assault alarm).
- Followers, children, and people sitting or talking are never staggered or knocked down. Your hand's hits never hurt your
  followers.

---

## Powers

| Input | What it does |
| - | - |
| With an empty hand (not the gun hand): squeeze its grip, turn your palm outward, and push the hand briskly toward the target | Uses your equipped power (the game's LB + RB), aimed along your push |

To count as a push:
- squeeze the grip as the push starts, at most 0.25 s after it begins;
- move the hand at least 22 cm within 0.35 s, at 1.5 m/s or more (setting "Push speed");
- keep the palm facing within 40 degrees of the push, and start at least 30 cm from your eyes;
- wait 1 s between powers.

There are no powers in the hand scanner, in build mode, while climbing, or for 1 s after the favorites wheel closes. Choose
your power on the favorites wheel or in the game's Powers menu.

---

## Grenades

Equip a grenade first (it has its own slot).

| Input | What it does |
| - | - |
| Reach your right hand slowly behind your right shoulder and squeeze the right grip | Take a grenade (a buzz) |
| Bring the hand forward | The game readies it (RB held) |
| Let go of the grip as you throw | Thrown along your hand's throw. A throw slower than 1 m/s uses the game's own direction |
| Let go before your hand leaves the shoulder | Put it back |
| Rest your right thumb on the right thumbrest, then lift it ("Thumbrests as LB/RB" on only) | The game's own grenade throw (RB held while your thumb rests) |

A copy of the grenade shows in your hand while you hold it. It cannot be picked up.

---

## Hand scanner and flashlight

| Input | What it does |
| - | - |
| Touch the left thumbrest ("Thumbrests as LB/RB" on only) | Hand scanner on or off (LB tap). It does nothing while the left grip is squeezed |
| Right hand beside your right temple, pull the right trigger | Hand scanner on or off |
| Left **Y** (by default), or left **Y** while the left trigger (the shift) is held | Hand scanner on or off (LB tap) |
| Left hand beside your left temple, pull the left trigger | Flashlight on or off. No helmet needed |

**In the hand scanner:**

| Input | What it does |
| - | - |
| Left grip | LB: closes the scanner |
| Right grip | RB: the surface map |
| Left trigger (the shift) held + right trigger | RB while pulled: the surface map |
| Left trigger (the shift) held + left **Y** | LB: closes the scanner |
| Right thumbrest | Nothing (its RB would open the surface map by accident) |

The trigger used at a temple does not also fire or aim. It is kept from the game until you let go.

---

## Climbing and ladders

**Climbing walls, rocks and ledges** (weapon put away or fists only):

| Input | What it does |
| - | - |
| Put a hand against a wall, rock face or ledge, squeeze its grip | Hold on (a short buzz) |
| Pull the hand | Move yourself the other way, so the hand stays where it holds. With both hands holding, their pulls are averaged |
| Let go of every grip | Drop: a normal fall, with the game's fall damage from where you let go |

- While you hold on, the right trigger, right **A**, right **B** (no grenade) and the left stick are kept from the game. Jump (the
  right stick up; left **Y** only with "Level view" off) is not, so leave it alone while you hold on.
- If an object or a person is next to your hand, the grip grabs that instead.
- "Climbing pull" makes each pull move you further (useful seated).

**Ladders** (you stay in first person, seeing from your body's eyes):

| Input | What it does |
| - | - |
| Stand at a ladder's end, press right **A** | Get on |
| Squeeze a grip and pull down | Climb up |
| Squeeze a grip and push up | Climb down |
| Hold the hand still | Stop |
| Left thumbstick up / down | Climb as well |
| Right thumbstick | Turn your view |

The game takes you off at the top or the bottom.

---

## Menus

Menus show on a panel that stays where it was put. Recenter (the mod's or your headset's) to bring it in front of you.

| Input | What it does |
| - | - |
| Point either hand at the panel | A beam and a dot. If both hands point, the hand that clicked last wins |
| Pointing hand's trigger | Click |
| Right thumbstick up / down while pointing | Scroll |
| Left thumbstick | Move through the menu as on a gamepad. The pointer steps aside until you move your hand or pull a trigger. A trigger then picks the highlighted item (as A) |
| Left thumbstick left / right, in menus with side tabs (missions, crew, skills, research, almanac, ship; also trading and containers) | The menu's left / right step |
| Left / right thumbrest (while not pointing; "Thumbrests as LB/RB" on only) | LB / RB: the menu's previous / next tab. Without them: point at a tab and click it |
| Right **A** | Select |
| Right **B** | Back / close |
| Left **X**, left **Y** | The menu's own X and Y actions, as the hints at the bottom show (in the inventory: X drops the item, Y makes it a favorite). In Settings, Y is Defaults |
| Left menu button | Start: the Data menu. From the Data menu, the pause menu |
| Shift (left **X** + **Y** held) + right **A** | Start: the Data menu; in the Data menu, the pause menu (as the menu button) |
| Shift + left / right trigger | LB / RB: the previous / next tab, also while you point (the triggers click nothing then) |
| Shift + right thumbstick | D-pad: one press for each push |
| Left grip + left trigger + left thumbstick | D-pad |

- The hints at the bottom name the buttons as printed on your controllers.
- In menus a lone X or Y (drop, favorite...) waits about 0.1 s for the X + Y shift (in play only when no button is set to Shift).
  With the left trigger as the shift (the default), left trigger + right A opens the Data menu in play; inside the Data menu (a
  menu) the pause menu is X + Y + A (or the menu button).
- While you point, the sticks, triggers and thumbrests are kept from the game, so a resting thumb does not switch tabs.
- A thumbrest touch that starts within half a second after a menu, a conversation, build mode or the hand scanner closes
  is not LB or RB. Lift the thumb and touch again. (Backing out with right **B** brings your right thumb back to its rest,
  which in play would ready a grenade. In the old layout, backing out with left **X** brings your left thumb back, which
  would toggle the hand scanner.)
- In the game's favorites menu the left thumbstick alone moves through the slots. A fresh trigger pull picks the selected
  favorite: the right trigger for the right hand, the left trigger for a melee weapon in the left hand.
- **The VR tab:** Pause > Settings > VR has the main VR settings: recentring, eye mode, mono in menus, sharpness, the body,
  turning, left-handed, target with your hand, the gun sight, scopes, face buttons, vibration, the HUD's size and climbing.
- **Gun sight** (Settings > VR, Laser by default): Laser is the red beam from your gun and its dot where your shots go; Dot
  only is just the dot; Off shows nothing (use the game's own crosshair: Settings > Interface > Crosshair).
- **Scopes** (Settings > VR, on by default): aim down a scoped gun's sights with the right grip, then bring the scope's
  line to your dominant eye (F11 > Advanced > HUD and the aim's look > Dominant eye: Right by default), within about 5 cm
  of it (once you look through it, it stays until 8 cm). That eye sees through the scope: a round eyepiece with black
  around it, magnified, and a crosshair exactly where your shots land at every distance; your other eye keeps its own view,
  and the gun sight's dot and laser are hidden meanwhile. In full stereo with the right eye dominant
  it is a real view through the scope; in mono, or with the left eye dominant, a magnified part of the picture. Not with the
  eyes taking turns yet (the game's own overlay then). The game's flat scope overlay is not shown. Off: the game's overlay
  as before. More in F11 > Advanced > Aiming, powers and grenades (eyepiece size, eye box, the magnification used when the
  game's zoom is not known, the scope's height above the barrel when the gun's scope part is not found).
- **Mono in menus** (Settings > VR, off by default): menus stay in stereo when you play in stereo (more video memory and
  fewer fps in menus; a menu opened with video memory nearly full is still shown in mono). On: menus show one picture for
  both eyes, which is lighter. Turned off, it counts from the next menu.

---

## Conversations

The conversation shows on its own panel in front of the person speaking (60 cm from your eyes by default).

| Input | What it does |
| - | - |
| Point a hand at an answer, pull that hand's trigger | Choose it |
| Right thumbstick up / down while pointing | Scroll the answers |
| Right thumbstick left / right | Turn smoothly, whatever your turn mode |
| Push your index finger into an answer | Choose it. Off by default (setting "press an answer by pushing your index finger into it") |
| Right **A** | The game's own choose |

---

## Favorites wheel

A wheel at your left hand, in place of the game's favorites menu (on by default).

| Input | What it does |
| - | - |
| Hold the **left grip**, then squeeze the **left trigger** (left stick in the middle) | Opens the wheel at your left hand. Time slows, as in the game's own favorites |
| Move a hand over a slice | That hand picks it: a buzz, and its name shows in the middle. The middle circle picks nothing |
| Right trigger on a slice | Use it now. The wheel stays open (several medpacks in a row) |
| Let go of the **left trigger** | Choose and close (see below) |

What letting go of the left trigger does:
- the right hand's slice goes to the right hand: a weapon is drawn, an item used, or a power chosen;
- a melee weapon under the left hand goes to the left hand. Anything else under it is used as usual;
- with no slice picked, the wheel closes and nothing is chosen.

- Only the left hand's wheel is shown. Your right hand picks on an unseen copy, centred where your right hand was when the
  wheel opened. Its pick lights up on the wheel you see.
- While the wheel is open, no trigger, grip, shoulder button or D-pad reaches the game.
- The wheel does not open:
  - in menus, build mode, conversations, the pilot's seat, or on loading screens;
  - while the F11 menu is open;
  - while your left hand holds something, has its weapon thrown, or has the gravity gloves locked on something.
- It is off with the Alternative Joy Layout, with Swap Controller Inputs, and without OpenXR.
  - The game's own favorites menu then works as before.
  - Its D-pad is left grip + left trigger + left stick (in the alternative layout: left grip + left stick).
- While the wheel can be used, the D-pad combo sends nothing in play.

---

## Star map

The star map (and a planet's view) is a menu: point and click with the triggers as above.

| Input | What it does |
| - | - |
| Left grip | LB (a planet's view: its resources) |
| Right grip | RB (a planet's view: its surface map) |
| Right thumbstick up / down | Zoom in / out, whether you point or not |
| Right thumbstick left / right | The game's own turn |
| Left grip + left trigger + left thumbstick | D-pad (moves around the map) |
| Left grip + left menu button | View (missions) |

The left grip's LB waits 0.15 s, so that a combo (trigger, menu button, stick click) can join it first.

---

## Character creation

When a new game reaches character creation, it shows on the menu panel like other menus: the game's own picture of your
character, in the game's 16:9 box, with a soft light around the panel. Point and click works as in any menu.

| Input | What it does |
| - | - |
| Point and pull a trigger | Click: the tabs, the lists, the arrows, the sliders (hold the trigger and move to drag) |
| Left thumbstick up / down | Move through the rows |
| Left thumbstick left / right | Change the highlighted value, one step a push |
| Left grip / right grip | LB / RB: the tab before / the next tab, whether you point or use the stick |
| Left / right thumbrest | Nothing here (the tabs switch as the button is let go, so a resting thumb would switch them). With "The grips as LB and RB" off: LB / RB while you neither point nor use the left stick |
| Right thumbstick left / right (while you do not point at the panel) | Turn your character |
| Right thumbstick up / down (while you do not point at the panel) | Zoom in / out (the game's RT / LT). While you point: scroll |
| Right **A** | Choose, open a face part, confirm |
| Right **B** | Back |
| Left **X** | Finish (then the name and pronouns) |
| Right thumbstick click | On the Body tab: see the spacesuit |

- Left and right on the stick always change the highlighted value (the game's own controls), so here they do not switch
  tabs. Use the grips for that.
- The name is typed with the PC's keyboard.

---

## Build mode

Ship decorating and outpost building. These are the buttons the mod sends for the game's own build-mode controls. Not
all of them have been tried in VR yet. Your hands' own features (grab, gloves, powers, grenades, temples, swing melee,
the left weapon, the wheel) are off here.

| Input | What it does |
| - | - |
| Left grip / right grip | LB / RB: change category |
| Left trigger (without the left grip) | LT: rotate left |
| Right trigger | RT: rotate right |
| Left grip + left trigger + left thumbstick | D-pad: move through the list, choose variants |
| Left grip + left menu button | View |
| Left thumbstick | Walk |
| Right **A** | Place / build (the game's A) |
| Left **X** | Delete (the game's X) |
| Right thumbstick click | Precise placement (the game's right stick click) |

The build menu shows as panels low in front of you ("Build mode as a console").

---

## The pilot's seat

The buttons go to the game as in [the table at the top](#how-the-mod-talks-to-the-game). Use Starfield's own ship
controls. The right thumbstick is the game's own here (no snap turning). The favorites wheel, the left-hand weapon and the
hand gestures are not used in the seat.

Sitting in a chair, or in the pilot's seat while the ship is landed, the game shows your own body sitting. With Settings > VR >
"Seat: view at the body's eyes" (on by default) your view starts at that body's eyes a moment after you sit down. If you lean
more than 15 cm away from where you sat, the view follows less and less, and never goes past 30 cm. In flight the game's
own seat camera is used.

---

## Eye modes, flat screen and the mod's menu

| Input | What it does |
| - | - |
| Left grip held + right thumbstick click | Next eye mode: stereo > mono > stereo (a short buzz means mono, a long buzz stereo). With F11 > Advanced > "Include AER in the eye-mode button" on: stereo > mono > AER > stereo (a short buzz means mono, a long buzz AER, a medium buzz stereo). AER chosen in Settings > VR > "Eye mode" goes to stereo at the next click. Two short buzzes: refused, because video memory is full |
| Left grip held + left thumbstick click | Flat screen on or off: no VR camera, the game on a flat virtual screen. Only when the left grip is not holding, aiming or climbing |
| **F12** (with the game's window in front) | Flat screen on or off. F12 is also Steam's screenshot key |
| **F11** | The mod's menu on or off (only F11 opens it; clicking both thumbsticks no longer does). In the headset it is on a panel of its own: point a controller at it, its trigger clicks (the tabs too), its stick scrolls; its close button at the top right closes it. On the monitor, use the mouse |

In F11 > Advanced > "Eye modes and recentring" you can also bind keyboard keys: "Recenter key (keyboard)", "Set standing origin
key (keyboard)" and "Eye-mode key (keyboard)". The eye mode itself is chosen in Settings > VR > "Eye mode".

---

## Face buttons: the old layout

Settings > VR > "Face buttons as printed" (on by default). Turned off, the face buttons work as in earlier versions
of the mod. The game's prompts then do not match the letters on your controllers (only A does).

| Button | As printed (default) | Old layout |
| - | - | - |
| Right **A** | A: use / take / talk; in menus select | A (the same) |
| Right **B** | In play (with "Level view" on): RB, the grenade; else B: sneak; in menus back | Y: jump, boost pack; in menus favorite, Defaults |
| Left **X** | X: reload, hold to put weapons away; in menus drop, transfer; in build mode delete | B: sneak; in menus back |
| Left **Y** | In play (with "Level view" on): an LB tap, the hand scanner; else Y: jump, boost pack; in menus favorite, Defaults | X: reload, hold to put weapons away; in menus drop, transfer; in build mode delete |

- In the old layout, back (left X) and drop (left Y) are both under your left thumb.
- The left-hand weapon's quick double press and hold follow the reload button (the game's X): left X as printed, left Y in
  the old layout.

---

## Alternative Joy Layout

F11 > Advanced > "Controller layout and vibration" > "Alternative joy layout" (off by default). It is for controllers without thumbrest sensors, or for
shoulder buttons on the triggers. Not tested yet.

| Input | Default layout | Alternative layout |
| - | - | - |
| Thumbrests | LB tap (left), RB held (right), with "Thumbrests as LB/RB" on | Nothing |
| Left grip + right trigger | Fire | RB (no fire) |
| Left grip + left trigger | Favorites wheel | LB |
| Left grip + both triggers | Favorites wheel | LB + RB: your power |
| D-pad | Left grip + left trigger + left thumbstick | Left grip + left thumbstick. Not while a left-hand weapon is held: that grip throws it |
| Favorites wheel | On | Off: the game's own favorites menu |
| Grips as LB / RB in the scanner, star map, build mode and character creation | On | Off |

---

## Left-handed play (Swap Controller Inputs)

Settings > VR > "Left-handed" (saved as Swap Controller Inputs; off by default). Not tested yet.

The two controllers swap jobs:
- the left controller fires, aims and turns, and your left shoulder is the grenade shoulder;
- the right controller walks.

The face buttons keep their printed letters (A and B on the right controller, X and Y on the left), so the game's prompts
still match. So use (A) stays on the right controller, while the "Take / Open / Talk" prompt follows your main (left) hand.
To keep use on your main hand, turn "Face buttons as printed" off: the face buttons then swap with the controllers (the left
controller does what A and B do, the right one what X and Y do), and the prompts no longer match the letters.

What the code shows:
- The thumbrests stay on their own side: the left thumbrest is still LB, the right one RB.
- The D-pad combo still reads the physical left thumbstick.
- The shift stays on the printed buttons: hold left X + Y, then the right A or the triggers; its D-pad is the right controller's stick
  (here the walking stick: no walking while the shift is held). The right-stick jump and crouch move with the turning, to
  the left controller's stick.
- The favorites wheel is off (the game's own favorites menu instead).
- In menus, each hand's own trigger clicks for that hand.

---

## Other controllers

The mod has OpenXR bindings for Meta Touch, Valve Index, HTC Vive, Windows Mixed Reality, the Steam Frame controllers and the
basic OpenXR controller.
Only Meta Touch has been tested.

- **Index:** see [Valve Index controllers](#valve-index-controllers) below.
- **Vive wands and Windows Mixed Reality:** clicking the touchpad near an edge stands in for the face buttons:
  - left pad: bottom = X, right = Y, top = stick click;
  - right pad: bottom = A, left = B, top = stick click.
  - Their grip is a click: a click counts as a full squeeze (grabbing and climbing work with it).
- F11 > Debug > "Headset and runtime" > Bindings can change the OpenXR bindings.

### Valve Index controllers

Not tested yet.

| Index input | What it does (the Touch button it stands for) |
| - | - |
| Left **A** / left **B** | As Touch X / Y (the lower and upper buttons), so in the old layout B and X |
| Right **A** / right **B** | As Touch A / B |
| **System** button (either hand) | Start: the Data menu; in the Data menu, the pause menu. With the left grip held, in menus and build mode: View (never in play). Not on SteamVR, which keeps it for its dashboard: use the shift there (left A + B held, then the right A: Start) |
| Left **trackpad**, pressed | LB, a tap: the hand scanner; in menus (while not pointing) the previous tab |
| Right **trackpad**, pressed | RB, held while pressed: a grenade (thrown as you let go); in menus (while not pointing) the next tab |
| Sticks, triggers, grips | As on Touch |

- The trackpads count as pressed past about half of their press sensor, and let go below about a third. They are always on,
  whatever "Thumbrests as LB/RB" says, also on SteamVR, with the grip held and in the Alternative Joy Layout. They never send LB and RB at
  the same time: your power is the palm push.
- The grip button (aiming, the left grip's combos, the favorites wheel) counts from about three quarters of a squeeze and lets
  go below about 40%, as grabbing does. On SteamVR, SteamVR's own controller bindings decide it instead.
- The hand gestures work as on Touch: the hand scanner with the right trigger at your right temple, the flashlight at your left
  temple, a grenade from behind your right shoulder, your power by pushing your palm.
- The shift is the left **A** and **B** held together (they stand for Touch X and Y).

### Steam Frame controllers

On SteamVR the mod uses the Steam Frame controllers' own buttons (XR_VALVE_frame_controller_interaction), not the Touch
remap. Not tested yet.

| Frame button | What it does (the Touch button it stands for) |
| - | - |
| Right **A**, **B**, **X**, **Y** | The game's A, B, X, Y, as their letters (Touch's A, B, X, Y). All four are on the right controller |
| Right **Menu** | Start: the Data menu. With the left grip held: View (as the Touch menu button) |
| Left **View** | View (Back), in menus and build mode only (the star map's missions). Nothing in play: first / third person can't be switched |
| Left / right **bumper** | LB / RB, as the thumbrests (the left one a tap: the hand scanner; the right one held: a grenade; in menus the tabs; never both at once). Always on, whatever "Thumbrests as LB/RB" says, also in the Alternative Joy Layout and with the left grip held |
| Left **D-pad** | The game's D-pad (in menus; in play only with the favorites wheel off, as the D-pad combo) |
| Sticks, triggers, grips | As on Touch |

- The gestures that use left X and Y on Touch (two quick presses of X put the left weapon away; X held puts your weapons away)
  are on the right controller's X on the Frame.
- A trigger set to Shift does nothing here either (no shift on these controllers).
- The shift is off with these controllers (X and Y are next to A under one thumb): X and Y are sent at once, and Menu and View
  are their own buttons.

### When the menu button does nothing (SteamVR, PlayStation VR2)

Some runtimes keep a controller's menu button for themselves, so the game never gets it:
- **SteamVR** opens its own dashboard with the left menu button of Touch controllers (Quest through Steam Link, Quest Link
  with SteamVR, Virtual Desktop in SteamVR mode), and with the Index controllers' system button.
- **PlayStation VR2** on SteamVR: the PS button opens SteamVR's dashboard, and the Options and Create buttons get nothing in
  the game by themselves.

Use **the shift**: hold left **X** and **Y** together (on Index: the left **A** and **B**) and press the right **A** for the
Data menu (and, in the Data menu, the pause menu); the triggers are then LB and RB, and the right stick the D-pad. It works on every headset. The log (`sfvr_log.txt`)
has a `[Headset]` line that says which buttons the menu button's action got; when it got none, a warning follows.

Other ways:
- **Quest:** use a runtime that passes the menu button through: Virtual Desktop's own runtime (VDXR) or Meta Quest Link's.
- **PlayStation VR2:** bind Options to the mod's menu action in SteamVR. With the game running: press the PS button >
  Settings > Controllers > Manage Controller Bindings (or "Show old binding UI") > choose Starfield > Custom > Edit this
  binding. Untick "Mirror mode". On the right controller, Options: "+" > Button > Click > **SystemButton** (in the
  "Default" set). Save Personal Binding. Then Options opens the Data menu (and, in menus, the left grip + Options is
  View). Press Options briefly: holding it resets your view (Sony's PC app).

---

## Settings that change the controls

The main ones (turning, left-handed, face buttons, vibration) are on the game's Settings > VR tab; the rest are in F11 >
Advanced. (On another game version, where the VR tab cannot be added, the main ones are on F11's Main tab. If the tab is
not shown, for example because another mod replaces the Settings menu, turn on F11 > Advanced > "Show the main VR settings
here too".)

| Setting | Default | What it changes |
| - | - | - |
| Turning (right stick) | Snap | Snap or smooth |
| Snap angle | 45 degrees | 15 to 90 degrees, in steps of 5 |
| Smooth turn speed | 1.0 | 1 is the game's own look speed |
| Level view | On | The right stick's up / down does not tilt your view on foot |
| Body height / Body forward / back (Settings > VR) | -7 cm / -5 cm | Moves your body down or up, back or forward against your head (each -15 to +10 cm, in whole cm). Your view, your hands and the gun stay where they are, and so do the zones placed from your head (the grenade behind your shoulder, the temples, the mouth, the bag); the arms reach your hands from the new shoulders. Lowered, the knees bend to keep the feet on the ground |
| Hide upper neck (Settings > VR) | On | The upper half of your body's neck is not drawn, as its head is not, so no neck sits under your view. The base of the neck and a suit's collar stay |
| Thumbstick dead zone | 0.15 | How far a stick moves before it counts |
| Motion controls idle time (s) | 30 s | No button pressed this long: the controllers count as idle |
| Face buttons as printed | On | Off: the old layout (see above) |
| Thumbrests as LB/RB | Off | On: the left thumbrest's touch taps LB (the hand scanner), the right one's rest holds RB (a grenade), in menus their tabs (never both at once). The Steam Frame's bumpers and the Index trackpad presses are LB and RB either way |
| Buttons in play | A Use, B Grenade, X Reload, Y Hand scanner, left trigger Shift, right trigger Fire | Each button's job in play (Use, Grenade, Power, Reload, Hand scanner, Jump, Crouch, Fire, Shift, Nothing). Menus unchanged |
| Alternative joy layout | Off | See above |
| Left-handed (Swap Controller Inputs) | Off | See above |
| Include AER in the eye-mode button | Off | On: the eye-mode button cycles stereo, mono and AER |
| Field of view limit (Settings > VR) | Off | Lower: each edge of the view drawn that share of the way out (black beyond), each eye's picture smaller with it: more fps |
| Square pixels (F11 > Advanced > The view's framing) | On | Each eye's picture shaped like its view, as many pixels as the headset recommends. Off: the headset's recommended shape |
| Parallel views (F11 > Advanced > The view's framing) | On | Canted headsets (older Pimax with Parallel Projections off, StarVR, WMR) drawn with both eyes facing straight ahead, so the eyes line up |
| HUD size / HUD depth | 40% / 150 | As on a Quest 3's picture: the same size (about 58 degrees) and depth (about 0.31 m for eyes 63.5 mm apart) on every headset |
| Flashlight and scanner at your temples | On | The left temple: the flashlight; the right: the hand scanner |
| The grips as LB and RB in the scanner | On | Also the star map, build mode and character creation. Off: the grips grab as usual there |
| Impact melee / Hit the moment a swing connects | On / On | Swing to hit; swing speed 2.2 m/s |
| Throw your melee weapon | On | Grip, swing, let go |
| Aim throws at people | On | The throw flies at the person your hand points at |
| Gravity gloves | On | Reach 5 m |
| Gloves point with | Your hand | Or your palm, or sighting along your hand |
| Powers by pushing your palm | On | Push speed 1.5 m/s |
| Grenades from your shoulder | On | From behind your right shoulder |
| Dual wielding | On | The left trigger's choice in the inventory |
| Favorites wheel | On | Off: the game's own favorites menu |
| Climbing with your hands | On | Climbing pull 1.0x |
| Ladders in first person | On | Climb with your hands |
| Hand interaction | On | Reach 0.35 m from the controller |
| Target with your hand | On | The prompt is always for what your hand points at, with a weapon out too. Off: with a weapon out, what your head looks at (Settings > VR) |
| Menus: the left stick moves through them | On | |
| Trading: the left stick switches sides | On | |
| Conversations: point and pull the trigger | On | |
| Conversations: press answers with a finger | Off | |
| Conversations: the right stick turns smoothly | On | |
| Point and click with the controllers (F11 > Advanced > Game menus' panel) | On | |
