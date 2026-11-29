# Unit stats beside Retreat — how to do it (experiment, archived)

Request: grantovich, Elite Mod - Dev, 04.11.2026 — "dynamic DPS figures and other unit stats to the left of the retreat
button in that unused space: ranged DPS, melee DPS, melee skill, range, speed, sight radius".

v2 (05.11.2026, after the Discord review - grantovich "15 melee skill banshees", adila "tacs are also wrong",
nootersnooter "the real melee skill is in leveling_ext", grantovich "icons, not text" and "armor type there as well"):
melee skill now the one melee combat uses, icons of the game instead of words, the armour type, squad total plus the
per-model number, range as written in the data, speed with its modifiers. Checked under Elite (the mod the reviewers
play; v1 was checked only on vanilla data). Section "v2" at the end.

v3 / 0.3 (05-06.11.2026, grantovich: "further left, active buffs, resists, auras and so on - like in DoW1"): the active
effects on the squad as a third block left of the stat rows. Section "v3" at the end.

v4 / 0.4 (06.11.2026, grantovich: "the armour type's name is so long that not all the modifiers fit"; "the DPS is not
what I count by hand - shotgun 20 damage, cooldown 1.5, wind_down 0.5, 9 shots, reload 3 s: 8.6, not 10.3"): DPS by the
weapon's real firing cycle (the engine's weapon state machine, checked against the shots the engine fires on stand 1),
the armour type as icon + short name in the game's language, the effects in three compact rows when two do not hold
them. Section "v4" at the end; the old formula below is now only logged as "tooltip".

v6 / 0.6 (19.11.2026, SirItos: "show them in the replay, maybe as extra info when you hover a unit, if there's already
some tooltip there"): in a replay the numbers are in the game's tooltip of a squad icon of the players' panels, and the
selected squad's numbers stand right above the observer panel. Section "v6" at the end.

v7 / 0.7 (26.11.2026, grantovich: "on a transport the buffs / debuffs are drawn over the icons of the units inside"; "buffs to
speed, range, sight, damage, melee skill - change the number itself, green when buffed, red when debuffed"; "energy and HP
buffs into the bar under the portrait"): the effects colour the numbers, HP / energy ones go into the bars, the effect icons
keep clear of the native widgets. Section "v7" at the end.

v8 / 0.8 (26.11.2026, noofancy 24.11: "unit stats does not show the dogs' regeneration - an integer value there, it shows only
per cent"; Hormagaunts at a Brood Nest): flat (additive) HP / energy regeneration is shown, per second. Section "v8" at the end.

Status (0.8, 26.11.2026; 0.7 26.11.2026; 0.6 19.11.2026; 0.5 since 07.11.2026): **an add-on of the launcher store** - id `unitstats`, store version `unitstats-0.8`, category
experiment, off by default (addons.json, docs/store-texts.json). `make build/UnitStats.dll` (in `make all`). Code:
`unitstats/unitstats.c`. The DPS shown is the attribute editor's (section v5 at the end); 0.1-0.4 were the experiment
of the archive branch `archive/unitstats-experiment`. No ini is shipped: every setting has its default in the code;
`UnitStats.ini` next to the DLL (Elite_DLLs, or dow2-patches in vanilla) changes them, re-read live.

## The rule it follows

Only the game's own interface (docs/UI_RULES.md): a clip of ours (text fields + icon clips with the game's own textures) inside the game's selection panel movie,
written through the movie's own Scaleform API (common/gfxui.h). No Direct3D, no overlay, no new device.
Only reads: nothing is written into the simulation and no order is sent — no desync possible, only this player sees it.

## What is shown (v2)

```
[bolter] 44 (3x14.6)   [fist] 57 (3x19)   [red fist] 60          <- ranged DPS, melee DPS, melee skill
[armour icon] Heavy infantry   [arc] 38   [boot] 5.0   [eye] 40    <- armour type, range, speed, sight
```

Squad totals; the small "(3x14.6)" is models x per-model number when every model is the same - the number Elite's
unit tooltips quote ("Bolters (14.58 piercing DPS, 19 melee DPS)"). "-" = the squad has no weapon of that kind / no
melee extension (vehicles without melee: no melee skill).

Icons - all textures of the game itself, loaded into clips of the panel movie by the movie's own `Receive_LoadMovie`:

| Item | Texture | What it is in the game |
|---|---|---|
| ranged DPS | `ui/textures/space_marines/icon_movement/stance_ranged.dds` | the stance button of this panel (ranged): a bolter |
| melee DPS | `ui/textures/space_marines/icon_movement/stance_melee.dds` | the stance button (melee): a fist |
| melee skill | `ui/textures/generic/decorators/mod_melee.dds` | the decorator over a unit with a melee modifier: a red fist |
| armour | `ui/textures/generic/tooltips/ico_l_infantry / ico_h_infantry / ico_vehicles / ico_buildings.dds` | the weapon tooltip's "effective against" icons, by armour class |
| range | `ui/textures/generic/tooltips/ico_range.dds` | the weapon tooltip's range icon |
| speed | `ui/textures/eldar/icon_traits/eld_swift.dds` | the "Swift" trait: a boot |
| sight | `ui/textures/generic/fe/loading/tips/up_detector.dds` | the detector loading tip: an eye |

No exact "melee skill" icon exists in the game; the closest native one is the melee-modifier decorator (a red fist,
distinct from the yellow stance fist). Other candidates tried and rejected: the campaign attribute atlas
`ui/textures/generic/bridge/inv/attrib_icons.dds` (frameless bolter / fist - but one texture, and a cell cannot be cut
out: `setMask` is ignored by this GFx, the mask shows as a white square, screenshot `v2/rejected_atlas_mask.png`);
the melee attack cursor `ui/cursor/atk_melee.tga` (a fist in a crosshair - .tga is loaded garbled). Every icon path
can be changed in `UnitStats.ini [Icons]` ("img://data:UI/...dds|scale%"), re-read live.

Texture paths: **`img://data:UI/textures/....dds`** is what this game's GFx loader takes in `MovieClipLoader.loadClip`
(`Receive_LoadMovie(clip, path)` of every HUD movie); plain `DATA:UI/...` / `data:UI\...` (the form the movies import
their own bitmaps with) and paths without a prefix load nothing (stand 1, 05.11.2026). The image arrives a frame or
two later; its size is read back with the movie's `Receive_GetMovieClipWidth/Height`, then the clip is scaled.

Layout: our clip `us_box` in `core_actions` (depth 16110); per item a text field `t<k>` (+ black copy `s<k>` 1.2/1.5
lower right as a shadow, as the game's own counters) with `autoSize = "left"` and an icon clip `i<k>.h.img`. The rows
are right aligned 6 units left of Retreat (x 64.9 in core_actions), the first right under the order row (y 136.7),
line height 1.3 x FontSize + 4; the text widths are read back (`Receive_GetMovieClipWidth`) and the icons placed in
front of them. FontSize 22, icons 1.2x (26) fit two rows above the panel's bottom edge at 1280x800 in vanilla and
Elite (both movies have the same `core_actions`; Elite's movie is 2134x1200 instead of 1180x700, everything shifted).
`_visible` of `us_box` shows/hides the whole thing.

## Where it is shown

* Movie: `ui\movies\hud\selection_panel` (in the game data: `ui/movies/hud/selection_panel.gfx`; stage 1180 x 700).
* Its form: made in `0xB39850` (`push "ui\movies\hud\selection_panel"; call 0x681B50` = the base form ctor), vtable
  `0x01115490`. form + 4 = the GFxMovieView (as every HUD form).
* Per-frame hook: **slot 4 of that vtable, `0x011154A0`, holds `0xB3DA00`** (`__thiscall(form, float dt)`, `ret 4`) — the
  panel's own per-frame update. Chain it with `gfx_hook_slot()` (the game's first, then ours), as APM does for the
  minimap form (0x011160E8 / 0xB3F6E0) and MatchTimer for the Menu button (0x0110C55C).
* The Retreat button is `core_btn03` inside the root clip **`core_actions`** (root depth 122, at 1068.4,542.75, scale
  0.7187). In `core_actions` local space: the five order buttons `core_btn05, 04, 00, 01, 02` are a row at y 81.6
  (x −135.2 … 79.1, scale 0.83, 64 px buttons), Retreat `core_btn03` is at **70.9,146.9** (scale 0.95, ~61 x 61). The
  empty space is left of Retreat, under the order row.
* So the fields are made with `Invoke("_root.core_actions.createTextField", name, depth, x, y, w, h)` in
  `core_actions` coordinates — they move and scale with the panel at any resolution / UI scale. Right-aligned text whose
  right edge is 6 units left of Retreat; two lines; `$NormalFont`; a black copy 1.2/1.5 lower right as a shadow (as the
  game's own count digits have). `UnitStats.ini`: FontSize (17), OffsetX / OffsetY to tune, re-read while running.
* The movie shows nothing outside its stage, and children of `core_actions` are drawn with it; text fields take no
  clicks unless `selectable` — set it to false so the order buttons and tooltips keep working.

How the sprite tree was read: `ffdec -swf2xml selection_panel.gfx` (FFDec at /mnt/ssd/opt/ffdec on prod_gpu), then the
PlaceObject tags of the root and of `core_actions` (sprite 302) with their matrices (twips / 20).

## Which squad

Exactly what the game's own SCAR `Misc_GetSelectedSquads` (`0xAFAD10`) does:

* selection object = `*(*(*(0x01335720) + 8) + 0x20)`;
  entity ids: `begin = *(sel + 0x35C)`, `end = *(sel + 0x360)` (`DWORD` ids), guarded by its mutex at `sel + 0x39D`
  (`Plat::RecursiveMutex::Enter/Leave`, Platform.dll exports) — copy the ids under the mutex, nothing else;
* id → entity: `em = *(*(0x013356A4) + 0xF8)`, `entity = em->vtbl[4](id)` (`__thiscall`);
* keep entities with `(*(entity + 0x50) & 0x18) == 0x18`; `squad = *(entity + 0x38)`;
* one squad selected → numbers; none or several → the fields hidden. Clicking an enemy squad selects it too, so the
  numbers show for enemies as well (the panel shows them anyway).

## Where the numbers come from (DOW2.exe 3.19)

Entities of the squad: `Squad::GetAllEntities` + `EntityGroupTemp::begin/end` (SimEngine.dll exports).
Extensions: `entity + 0x3C` = EntityController, `EntityController::QI(ctrl, id)` (export). Ids seen in the game's SCAR
functions: 0 health, 4 sight, 6 combat, 7 production, 0xC upgrades, 0xE infiltration, 0x13 crush, 0x29 attribution …
(`Entity_ExtensionName(id)` = ext vtable +0x14 gives the class name for any id, 0..0x2C).

| Number | Source | Dynamic? |
|---|---|---|
| ranged DPS | sum over the squad's entities of every ranged weapon's DPS (all guns of a vehicle fire) | yes — damage, cooldown, reload through the game's modifier function |
| melee DPS | sum over entities of each entity's best melee weapon DPS (one melee attack at a time) | yes, same |
| melee skill (v2) | the game's own getter `0x862CB0` (ESI = entity, result EAX): leveling_ext attrib_levels[level].melee_skill, else melee_ext weapon_skill, then the entity modifiers type 0x2F; max over entities; "-" without MeleeExt (QI 0x20) | yes |
| melee skill (v1, wrong) | entity blueprint, `melee_ext` bag → `MeleeExtInfo + 0x04` (`weapon_skill`) - melee combat does not use it when leveling_ext exists | no |
| armour (v2) | `type_ext` bag (key 0x01301A84, TypeExtInfo vtable 0x010CFF8C) `+0x24` = armour type id; name: world tuning `armour_type_names` (LocStrings, 8 bytes each at tuning `+0x414..+0x418`, tuning = `0x445F50`, as `0x836F60`; c_str = DOW2.exe import 0x00F874C8), else the internal name `**0x013356B0 + 0xC83C` (0x100 each); the most common over entities | blueprint |
| range | max over ranged weapons of `Weapon::GetMaxRange` (weapon vtable slot 7, `+0x1C`, `__thiscall`, float in ST0) **minus the engine's range allowance**: at load the weapon bag postload `0x821E60` adds ModTuning CombatInfo `+0x2C` (1.0 in vanilla and Elite; CombatInfo = `0x7E2F50` with ESI = tuning group 7) to every weapon's max range, so the engine's number is the data +1 (bolter 39 for 38) - v1 showed that; v2 shows the range as written and quoted | yes (modifier 0x17) |
| speed | `moving_ext` `speed_max` through the entity modifier function `0x8A6AC0` (stdcall value, entity, type 6 = speed_maximum_modifier, 0; ret 0x10, xmm0 - what `0x928050` does; type 7 is the retreat speed), min over entities | yes (v2) |
| sight | `SightExt` (QI 4, vtable 0x010FA130) `+0x28` — what SCAR `Entity_GetSightRadius` (0x8C82B0) returns | yes |

Weapons: `CombatExt` = QI 6 (vtable `0x010DE6F0`): `+0x50` hardpoint pointer array, `+0x54` count; hardpoint `+0x50` =
its current `Weapon` (ShootingWeapon vtable 0x01105AC4 / MeleeWeapon 0x010FC2EC). Weapon: `+0x54` = `WeaponBag` (the
weapon blueprint as loaded, vtable `0x010D68B4`), `+0x4C` its PropertyBagGroup (`PropertyBagGroup::GetFilename` for
the log), `+0xAC` the hardpoint again (`+0x14` = the owning entity — pass this one to the modifier function).

WeaponBag fields (its loader is vtable slot 2, `0x8203F0`; times are sim ticks, 10 per second):
`+0x64` damage_hp, `+0x68` damage_courage, `+0xC0/+0xC4` range min/max, `+0xC8` is_melee, `+0xD4` moving accuracy
multiplier, `+0xE0` armour_penetration, `+0xF0` cooldown, `+0xF4` post_idle_delay, `+0xF8` setup, `+0x104` teardown,
`+0x10C` wind_up, `+0x110` wind_down, `+0x11C/+0x120` reload duration min/max, `+0x124/+0x128` reload frequency
(bursts until reload) min/max, `+0x170` burst on, `+0x174/+0x178` burst duration min/max, `+0x17C` burst rate of fire.

Blueprint bags: PropertyBagGroup `+0x0C` = array of `{key, bag}` pairs, `+0x10` = count (`+0x4C` type, `+0x55` loaded).
The key is the address of a .data slot holding the bag's name: `moving_ext 0x01301B60`, `melee_ext 0x01301B94`,
`sight_ext 0x01301BA4`, `combat_ext 0x01301B0C`, `weapon_bag 0x01301AB0`, `health_ext 0x01301B38` … (the slots
0x01301A84..0x01301BF8 hold the names; `0x436CDE` is the game's lookup for weapon_bag). Check the bag's vtable before
reading it (MovingExtInfo 0x010F1404, MeleeExtInfo 0x010F8F7C, SightExtInfo 0x010FA8F8, WeaponBag 0x010D68B4).

## DPS formula (the game's own tooltip formula; v1-v3 showed it, v4 shows the real cycle - section v4)

The game has it: Lua `Util_GetWeaponDPS(weaponPBG)` = `0x934D70`. Melee: `damage / (wind_down + wind_up + cooldown) * 10`.
Ranged: `0x81FC40` (usercall, EAX = WeaponBag, result in xmm0), constants 0.5 (0x0105BB74), 1.0, 10 (0x0107D78C):

```
freq  = (reload_freq_min + reload_freq_max) / 2           # bursts until a reload
reload = (reload_min + reload_max) / 2
if burst:
    burst_t = (burst_min + burst_max) / 2;  dmg *= rate_of_fire (if > 0)
    if freq > 0: time = reload + (cooldown + burst_t) * freq; total = freq * dmg * burst_t
    else:        time = cooldown + burst_t;                   total = dmg * burst_t
else:
    time = wind_up + wind_down + cooldown
    if freq > 0: time = time * freq + reload;                 total = freq * dmg
    else:                                                     total = dmg
DPS = max(0, total / time * 10)
```

"Dynamic": damage, cooldown and both reload times are passed through the game's weapon modifier function
`0x8A6790` — `__thiscall(weapon, float base, Entity *owner, int type)`, `ret 0xC`, **result in xmm0** (needs a small asm
thunk, see `us_mod` in unitstats.c). Types seen at its call sites: 1 min range, 2 reload, 3 cooldown, 5, 6, 7 damage,
8 armour penetration, 9, 0xA, 0xB courage damage, 0x17 max range, 0x1D setup, 0x1E teardown. So wargear swaps (a new
weapon on the hardpoint), upgrades and weapon buffs show; dead models drop out of the sum.

## What it does not count (approximations)

* Damage is the weapon's own `damage_hp` — no armour of a target (weapon_damage_bag vs armour type), no accuracy,
  no cover, no suppression, no setup time of heavy weapons, no knockback/special attacks. It is the same number the game's
  own `Util_GetWeaponDPS` gives, i.e. "DPS against no armour, every shot hitting".
* Melee DPS ignores melee skill contests and sync kills; ranged-in-melee penalties (`in_combat_ranged_damage_modifier`)
  are not applied.
* (v1 only) Speed and melee skill were blueprint values; v2 takes both through the game's own functions (see above).
* The level's damage multiplier (leveling_ext `melee_damage_modifier` / `ranged_damage_modifier` at the squad's level)
  is applied in v2 the way the damage code `0xA27720` does: `0x9688E0` (EDI = entity, byte melee on the stack,
  `ret 4`, xmm0; squad leveling QI 0xF `+0x2C` melee / `+0x28` ranged level index into the 0x20-byte entries,
  `+0x10` melee, `+0x1C` ranged multiplier; 1.0 without leveling). 1.0 at level 1 in Elite.
* Damage by distance (`damage_hp_range_modifier` short..distant, WeaponBag `+0x6C..+0x98`, used by `0xA27720`) is not
  applied - the game's Util_GetWeaponDPS ignores it too; most weapons have 1.0 everywhere.
* Abilities' own weapons, grenades and global abilities are not counted unless they sit on a hardpoint.
* A squad in a vehicle / building, a garrisoned squad: whatever the hardpoints of its entities say.

## Before it could be released (checklist)

1. Owner's decision: is it wanted at all (Elite's balance team may not want exact numbers on the HUD).
2. Its own add-on, its own tick (docs/ADDON_RULES.md), its own .ini / .log, `addons.json` entry, store texts.
3. Position checked by players at 1920x1080, 2560x1440, 4:3, UI scale changes; text does not cover the order buttons,
   the squad count or the level / owner lines; the font is the game's.
4. Elite: same DOW2.exe 3.19 (addresses match), but Elite blueprints may add hardpoints / special weapons — check
   several Elite squads of every race (vehicles with several guns, heroes with wargear, Tau if any).
5. Watch performance: it reads every 250 ms only; keep it that way, never per frame.
6. Long matches with many selection changes, observers and replays (the selection exists there too), alt-tab,
   `-dev`-less normal launch, the launcher's loader (Profiler.dll) and the vanilla loader (winmm.dll).
7. The fault guard must stay: any fault inside the reads ends the numbers for that game, never the game.
8. Decide labels / translation (ADDON_TEXTS.md) and whether enemy squads should show numbers.
9. Code review for D3D (`EndScene/Present/ID3DXFont/d3d9.h` must not appear) — UI_RULES.md.

## Stand test, 05.11.2026 (DOW2.exe 3.19 vanilla data, skirmish Eldar vs SM AI, under Wine)

`unitstats/stand/unitstats.scar` (appended to skirmish.scar through EliteAI.dll) spawns squads by the base, reveals the
map and selects one squad every 10 s with `Misc_SelectSquad`; the DLL logs each new squad with a per-weapon breakdown
(`unitstats/stand/UnitStats_stand1_0511.log`). What the panel showed:

| Squad | Ranged DPS | Melee DPS | Melee skill | Range | Speed | Sight |
|---|---|---|---|---|---|---|
| Farseer (hero) | 2.5 | 35 | 50 | 23 | 5.5 | 50 |
| Guardians (5) | 44 | 33 | 50 | 39 | 5.5 | 40 |
| Howling Banshees (5) | 12 | 135 | 15 | 23 | 5.5 | 40 |
| Falcon | 65 (3 guns) | 0 | 0 | 46 | 6.0 | 40 |
| Wraithlord | 12 | 85 | 60 | 45 | 4.5 | 40 |
| Warp Spiders (4) | 73 | 34 | 50 | 39 | 5.0 | 40 |
| enemy Tactical Marines (3) | 44 | 57 | 8 | 39 | 5.0 | 40 |
| enemy Assault Marines (3) | 23 | 81 | 10 | 23 | 5.0 | 40 |

Found on the way:
* Melee weapons are hardpoints of CombatExt like guns (MeleeWeapon is made in 0x87FA30, CombatExt code) — every
  infantry model has a gun and a melee weapon, so both DPS numbers are always there.
* The first layout (two lines centred on Retreat) lost its second line below the screen edge: the strip under the
  order row is only about two lines high at 1280x800. The fields now start right under the order row (y 135.7 in
  `core_actions`), `leading -2`.
* Enemy squads: selected only when visible (the SCAR test needed `FOW_RevealAll`); then the numbers show for them too.
* Melee "skill" of heroes (50) comes from their blueprint; the leveling tuning (`melee_skill` per level in the
  ModTuning tables, 0x886950) is not applied — a hero's skill may be higher in a real match.
* No faults, no visible frame cost (four reads a second).

## v2 - stand test under Elite, 05.11.2026

`unitstats/stand/session.sh` (stand 1, through stand_lock.sh): Elite `-modname Elite -dev -init`, Eldar (Farseer)
vs SM AI, Elite_DLLs = Elite's own four + EliteAI.dll (SCAR `unitstats/stand/unitstats_v2.scar` appended to
elite.scar: spawns 5 Eldar squads for us and 8 squads of 6 other races for the enemy, far away, enemy AI off with
`AI_Enable(false)`, reveals the map, selects one squad every 9 s) + UnitStats.dll; a screenshot 2 s after every
selection change. Log: `unitstats/stand/UnitStats_stand1_0511_v2_elite.log` (per weapon: damage, ticks, range).
Screenshots (media vault): `/var/www/media/dow2_shots/unitstats/v2/` (`full_*.png` 1280x800, `zoom_*.png` the panel
x3, `overview_*.png`).

Reference ("data"): `unitstats/stand/ref.py <sbps>` computes the same numbers straight from the blueprints (Elite
attrib over vanilla, gamedata of the stand's Elite 3.19.1): loadout x wargear weapons, the game's Util_GetWeaponDPS
with times in whole sim ticks, leveling_ext level 0 melee skill, moving_ext speed_max, sight_ext, type_ext armour.
(rd.py: an exact RBF tree dumper; key names of the dump are shifted in places - `caster_close_in_distance/max` is
range max, `type_ext/dca_action_name` is armour_type.) In-game = data for every squad below.

| Squad | was (v1 numbers under Elite) | now (v2 on the panel) | data |
|---|---|---|---|
| Farseer | ranged 12, melee 35, skill **50**, range **23**, speed 5.5, sight 50 | 12 / 35 / 70 / Commanders / 22 / 5.5 / 50 | 12.25 / 35 / 70 / commander / 22 / 5.5 / 50 |
| Guardians (5) | 44, 33, 50, **39**, 5.5, 40 | 44 (5x8.8) / 33 (5x6.7) / 50 / Infantry / 38 / 5.5 / 40 | 43.75 / 33.33 / 50 / infantry / 38 / 5.5 / 40 |
| Howling Banshees (5) | 12, 135, **15**, **23**, 5.5, 40 | 12 (5x2.5) / 135 (5x26.9) / 70 / Infantry / 22 / 5.5 / 40 | 12.35 / 134.62 / 70 / infantry / 22 / 5.5 / 40 |
| Falcon | 70, 0, **0**, **46**, 7.0, 40 | 70 / - / - / Vehicles / 45 / 7.0 / 40 | 69.63 / - / (no melee) / vehicle / 45 / 7.0 / 40 |
| Wraithlord | 12, 85, **60**, **39**, 4.5, 40 | 12 / 85 / 70 / Vehicles / 38 / 4.5 / 40 | 12.17 / 85 / 70 / vehicle / 38 / 4.5 / 40 |
| Warp Spiders (4) | 73, 44, 50, **39**, 5.0, 40 | 73 (4x18.3) / 44 (4x11) / 50 / Infantry / 38 / 5.0 / 40 | 73.04 / 44 / 50 / infantry / 38 / 5.0 / 40 |
| Tactical Marines (3) | 44, 57, **8**, **39**, 5.0, 40 | 44 (3x14.6) / 57 (3x19) / 60 / Heavy infantry / 38 / 5.0 / 40 | 43.75 / 57 / 60 / heavy_infantry / 38 / 5.0 / 40 |
| Assault Marines (3) | 23, 81, **10**, **23**, 5.0, 40 | 23 (3x7.7) / 81 (3x26.9) / 70 / Heavy infantry / 22 / 5.0 / 40 | 22.97 / 80.77 / 70 / heavy_infantry / 22 / 5.0 / 40 |
| Predator | 78, 0, **0**, **45**, 7.25, 40 | 78 / - / - / Vehicles / 44 / 7.2 / 40 | 77.77 / - / (no melee) / vehicle / 44 / 7.25 / 40 |
| Slugga Boyz (6) | 4.1, 150, **10**, **23**, 5.0, 40 | 4.1 (6x0.7) / 150 (6x25) / 60 / Infantry fire resist / 22 / 5.0 / 40 | 4.08 / 150 / 60 / infantry_fire_resist / 22 / 5.0 / 40 |
| Chaos Space Marines (3) | 40, 66, **15**, **39**, 5.0, 40 | 40 (3x13.4) / 66 (3x22) / 60 / Heavy infantry / 38 / 5.0 / 40 | 40.25 / 66 / 60 / heavy_infantry / 38 / 5.0 / 40 |
| Genestealers (6) | 0, 182, **9**, 0, 6.5, 38 | (log) - / 182 / 80 / Infantry fire resist / - / 6.5 / 38 | - / 181.5 / 80 / infantry_fire_resist / - / 6.5 / 38 |
| Fire Warriors (4) | 70, 10, **8**, **39**, 5.0, 40 | 70 (4x17.5) / 10 (4x2.5) / 50 / Infantry / 38 / 5.0 / 40 | 70 / 10 / 50 / infantry / 38 / 5.0 / 40 |
| Guardsmen (6) | 26, 12, **30**, **39**, 5.0, 40 | 26 (6x4.3) / 12 (6x2) / 50 / Infantry / 38 / 5.0 / 40 | 25.94 / 12 / 50 / infantry / 38 / 5.0 / 40 |

What was wrong and why:
* **Melee skill** (all infantry): v1 read melee_ext `weapon_skill`; melee combat uses leveling_ext
  `attrib_levels[level].melee_skill` whenever the entity has it (0x9762E0: squad leveling QI 0xF `+0x2C` = level index,
  entries of 0x20 bytes, skill at `+0x14`), plus melee skill modifiers. Tacs 8 -> 60, banshees 15 -> 70, sluggas 10 -> 60.
  It is live: a retreating squad gets +50 (tuning `on_toggled_retreat_actions_pvp`, skill_melee_modifier), the panel
  showed tacs 110 / assault 120 while the AI pulled them back.
* **Range**: v1 showed the engine's range = data + 1 (the range allowance above). v2 subtracts it.
* **"Tacs are wrong"**: their DPS was already right per model (14.58 / 19, the numbers of the Elite tooltip) but shown
  only as a squad total (44 / 57) next to a melee skill of 8; v2 shows "44 (3x14.6)" and the real skill. v1's published
  table was made on vanilla data, not Elite's (e.g. Falcon pulse laser and speed differ in Elite).
* DPS formula: unchanged, it is the game's Util_GetWeaponDPS (checked against the disassembly of 0x81FC40 again) on the
  weapon as loaded: times in whole 0.1 s ticks (truncated: wind_down 0.49 s = 4 ticks, bolt pistol 7.66 not 7.30), a
  `burst_info` table without duration = a 1-tick burst that skips wind up/down (pulse carbine 17.5 per model, not the
  12.6 a reading of the file without the burst would give). Suppression and buffs show live (suppressed guardsmen
  ranged 26 -> 2.9, speed 5 -> 1.75).

Not found / notes: genestealers were selected but the panel stayed empty in the final run (burrowed / infiltrated
squads are not in the selection); numbers from the earlier run's log. One run (e2) froze the game (main thread waiting
in the game loop, sim stopped) 2.5 min in, right after a dead start squad was deselected by the SCAR; three runs
(e1, e3, e4, 5-8 min each, the same DLL code) did not - not reproduced, not explained; the engine calls can be
switched off one by one in the ini (GameSkill / EntityMods / LevelMul) if it shows again.

## v3 - the active effects (0.3, 05-06.11.2026)

Request (grantovich, DM 05.11.2026 22:07): "further left show the active buffs, resists, auras and so on, like in DoW1".

### What is shown

Left of the two stat rows, in the same strip of `core_actions` (clips `e<k>` icon, `f<k>` text, `g<k>` its black shadow,
depths 300+k / 200+2k), up to `[Effects] Max` = 6 cells, filled from `Left` (-470, the left edge of the strip) towards the
stats, row 1 then row 2, never closer than `Gap` (14) to the leftmost stat item of that row (`layout()` records it in
`g_rowLeft[]`); what does not fit is dropped (the log says "not all fit"). A cell = a game icon + the net change in green
(good for the squad) or red (bad) + a small tag ("heavy", "vs veh", "no retreat"). Biggest change first.

| Modifier type(s) (the engine's names) | Icon (game texture) | Reads as |
|---|---|---|
| received_damage | icon_traits_xp2/damage_resistance (gold shield) | "-30%" damage taken |
| received_damage_melee (+light/heavy/power) | icon_traits_xp2/melee_def | "-70%" melee damage taken |
| received_damage_ranged / piercing / flame / explosive / plasma / detonation | icon_traits_xp2/ranged_def | "-50%" ranged damage taken |
| received_accuracy | icon_traits_xp2/force_shield | accuracy of shots at it |
| damage_weapon, damage_armor_* | icon_traits_xp2/damage (tag "vs inf"...) | "+30%" damage |
| damage_melee_weapon / damage_ranged(+projectile) | decorators/mod_melee / mod_ranged (what the game draws over a buffed unit) | melee / ranged damage |
| accuracy (+ranged / melee) | tooltips/ico_accuracy | its accuracy |
| cooldown, reload (as a rate: 1/x - 1), burst | icon_traits_xp2/rate_of_fire | "-95%" = fires 20x slower |
| range_maximum | tooltips/ico_range | range |
| speed_maximum | icon_traits_xp2/sprint | "-65%" or "+0.5" (an addition) |
| health_maximum / health_regeneration | health_generic / health_regeneration | |
| sight_radius | loading tip up_detector (eye) | |
| skill_melee | icon_traits_xp2/melee_paralyzes | "+50" |
| armour_penetration, courage_damage, setup | critical_hit, suppression, setup | |
| knockback_chance_* (5 kinds, one cell) | knockback_def | "-100%" |
| ability_recharge_time (entity, squad) | cool_down | |
| received_courage_damage (squad) | suppression_def | "-100%" = no suppression |
| energy_regen_rate / energy_maximum (squad) | energy | |
| camouflage_enable > 0 / shoot_enable < 0 / retreat_enable < 0 | invisibility / stun / fanaticism (IG) | "hidden" / "no fire" / "no retreat" |

All icons are game textures (`img://data:UI/textures/...dds`, vanilla 000_data.sga), `[EffectIcons]` in the ini overrides any.

### Where the numbers come from (DOW2.exe 3.19)

Modifiers in DoW2 are not kept per buff on a unit - every modifier extension keeps, per modifier TYPE, a 0x20-byte entry:
`+0` vector of `{handle, Modifier*}` pairs (each modifier applied, for exclusivity), `+0xC` multiplier, `+0x10` addition,
`+0x14/+0x18` the same of only the decorator-shown ones, `+0x1C` the enable sum - recomputed by `0x88B2B0` (usage 0 adds,
usage 1 multiplies **additively**: `1 + sum(v - 1)` - two x1.5 = x2.0, usage 2 sums the enable values; exclusive ones
counted once). Vectors: entity `ModifierExt` (QI 2, vtable 0x011013B0) `+0x14` entity types (0x39), `+0x20` weapon types
(0x1F); `SquadModifierExt` (`SquadController::QI(1)`, squad +0x48; vtable 0x01101470) `+0x14` squad types (0x18), `+0x20`
entity types, `+0x2C` weapon types, `+0x38` upgrade ones (dump: `0x9E8370` "SquadModifierExt: Entity Modifiers:...").
Type names: the game's own tables `0x8A7590` (entity), `0x8A7400` (weapon), `0x8A7910` (squad) - `jmp [eax*4+table]`,
`mov eax, "modifiers\entity_modifiers\received_damage_modifier"`. A Modifier (0x40, made by `0x8AD4D0`): `+0x10` value,
`+0x14` type, `+0x18` application (apply_to_entity / squad / weapon / player...), `+0x1C` class (0 entity, 2 squad,
3 weapon), `+0x20` usage, `+0x24` exclusive, `+0x28` exclusive type, `+0x3D` show_modifier_decorator.

The shown value is what the game's code gets, through the game's own functions, so player-level (research), entity,
squad and per-weapon (hardpoint-targeted, e.g. Guide's `hardpoint_01`) modifiers all count:
* entity types: `0x8A6AC0(value, entity, type, 0)` = `(value + add) * mul` over player (`0x7E6440`, per blueprint),
  entity and squad extensions; called with 1 and 0: `mul = f(1) - f(0)`, `add = f(0) / mul`;
* weapon types: `0x8A6790(weapon, value, entity, type)` the same way, per weapon of the entity; the weapon with the
  biggest change is shown (class-specific types - melee / ranged damage, accuracy - only touch weapons of that class);
* squad types: the squad extension's entry directly; enable types: the sums of the entries.
The model with the biggest change wins; the log says on how many models it is ("on 5/5").

### What is not shown: the time left

The timer of an applied modifier is a record (0x34: `+0` Modifier, `+4` handle, `+8` timer - vtable 0x010DDED8, `+0x50`
ticks left counted down by `0x91DC20`, `+0x4C` "while a condition holds" -, `+0xC` the Target, `+0x2C` the entity),
created by `0x91D7D0` and kept in the `ModifierActionState` (0x44, vtable 0x010DBC28, list at `+0x3C`, made by
`0x8547B0` from `ApplyModifiersAction::Execute 0x8545E0`). That state lives in the action tree of the CASTER: the
ActionUpdater of the ability that ran it, nested in Timed / Delay / Repeat / Requirement action states (each has its own
ActionUpdater: `0x9E19C0` +0x44, `0x94C4D0` +0x48, `0x94ADD0` +0xB8, `0x853FC0` +0x40; player abilities: ModPlayer
+0x3B8 -> per ability +0x14). Not on the buffed squad, not in the world's ActionUpdater (world +0x1E0 - only
`IsAliveAction` states, one per entity group, stand 1) and not in the world's modifier applier manager (+0x1DC - empty in a
skirmish). The squad's own ModifierExt has the pairs, not the time. Doing it: walk every squad's / player's ability
updaters (recursively through those action states) for 0x010DBC28 states whose records target the selected squad's
entities - read-only, but many more engine structures to trust; left for a later version.

### Stand test (stand 1, Elite, 05-06.11.2026)

`unitstats/stand/session_v3.sh` + `unitstats_v3.scar` + `init_v3.lua.in`: we are Eldar, the enemy IG with the Lord
Commissar (AI off); the script casts with `Cmd_Ability(..., skipCostPrereq = true)` and selects one squad at a time; log
`unitstats/stand/UnitStats_stand1_0511_v3_elite.log`, screenshots `/var/www/media/dow2_shots/unitstats/v3/` (`zoom_*`).

| Case | Shown | Data |
|---|---|---|
| Warp Spiders, nothing on them | nothing | - |
| Guardians + Fortune | damage taken -30% (and the lasting -50% melee / -50% ranged) | eld_buff_target_fortune: received_damage x0.7, 15 s (gone after 15 s) |
| + Guide | +30% damage, +30% range (5th cell did not fit) | eld_buff_target_guide: damage_weapon x1.3 hardpoint_01, range_maximum x1.3 |
| Banshees + exarch aura | speed +0.5 (stat row speed 5.5 -> 6.0) | eld_buff_aoe_auraexarch: speed_maximum, addition 0.5 |
| Guardians under heavy weapon fire | fire rate -95%, speed -65% (DPS 43.75 -> 6.7, speed 1.9) | suppression: cooldown x20, speed x0.35 |
| Nobz + Frenzy | suppression taken -100%, damage taken -75% | ork_buff_self_frenzy: received_courage x0, received_damage x0.25, 10 s |
| Guardsmen after the commissar's execution | damage +100% (ranged DPS 25.9 -> 43 for 5 models) | ig_commissar_execute_effects: damage_weapon x2 |
| Lord Commissar | melee damage taken -40% | lasting |
| fresh Guardians in the open | nothing | - |

The lasting "-50% melee / -50% ranged damage taken" (banshees, tactical marines -70% melee) shows on squads standing near
the bases and not on the same squads in the open - most likely cover; the engine's numbers, source not identified.
Stats (rows 1-2) as in v2 for every squad (same numbers as the v2 table). No faults.

### The freeze of v2 (one run in four): not UnitStats

Reproduced every time on the stand by the stand script itself: a squad is selected, `Squad_Kill` kills it, then SCAR
`Misc_SelectSquad` selects another squad -> simulation and UI both stop (the watchdog of 0.3: the panel's update stops
while our code is idle). The same with UnitStats switched off (`Enabled=0`, run e3off: the SCAR heartbeat stops right
after that select) and when the dead squad is not deselected first; killing the selected squad alone is fine (the game ran
on 10 s). v2's frozen run e2 was the same pattern ("gone start squad 2" = a dead squad, then a select). So it is a
game/Wine reaction to a script selection right after the selected squad died, not the DLL; the v3 stand script avoids it.
0.3 still hardens the DLL: the selection mutex is taken with `TryEnter` (never waits; busy = keep the last frame),
pointers are checked with VirtualQuery instead of IsBadReadPtr (inside the guard our own vectored handler would take
IsBadReadPtr's fault), a fault skips one update instead of ending the numbers (20 end them), and a watchdog thread logs if
the panel update stops ("watchdog: ..." in UnitStats.log, says where).

## v4 - DPS of the real firing cycle, short armour names, compact effects (0.4, 06.11.2026)

### Why the tooltip formula is not what a weapon does

grantovich counted by hand a shotgun of the newest Elite ("Hardened Veterans": 20 damage, cooldown 1.5 s, wind_down 0.5 s,
9 shots, reload 3 s) at 8.6 DPS; 0.3 showed 10.3. 0.3 used the game's own `Util_GetWeaponDPS` (0x81FC40): a weapon with a
`burst_info` table (even a one-tick one) goes through its burst branch, which has no wind_up / wind_down at all:
180 / (30 + (15 + 1) x 9) x 10 = 10.3. The engine's weapon does otherwise.

### The engine's firing cycle (DOW2.exe 3.19)

Ranged weapons: classes RangedWeapon (vtable 0x010FC38C, type 1) and ProjectileWeapon (0x010FC434, type 2), both with
the update `0xA4AA10` (vtable +0x5C); the state at weapon +0x58 (names from the debug printer 0xA4C8D0):

| State | Handler | What happens |
|---|---|---|
| 4 ready | 0xA4AE30 | aimed at the target (+0xD4 = 0, +0xB4 = 4): windup counter (+0x130) = wind_up, state 6 at once |
| 6 windup | 0xA4B590 | counter > 0: count down, return; else set up the burst - B = trunc(random(burst min, max)) ticks (>= 1), rate = burst rate_of_fire per tick (+0x150), the rest accumulator +0x154 = 1 - rate when rate < 1; no burst_info: B = 1, rate 1; state 7 (fires nothing this tick) |
| 7 firing | 0xA4B810 | per tick floor(acc + rate) shots (vtable +0x74, one call per shot), acc keeps the rest; ProjectileWeapon: projectiles_per_shot (bag +0x114) shots and the burst ends after this one tick; B ticks counted down (+0x14C), then vtable +0x78 = 0xA4A9C0 |
| burst end | 0xA4A9C0 -> 0xA4CB90 | reload due if the counter +0x148 <= 1 (and reload frequency min != 0); winddown end = now + wind_down; reload end = winddown end (+ reload); cooldown end = reload end + cooldown |
| 8 winddown | 0xA4B9A0 | at winddown end: counter +0x148 - 1, then reload (9) or cooldown (10) or, both over, ready (4: one more tick) |
| 9 reload | 0xA4BB60 | at reload end: counter = new F, cooldown |
| 10 cooldown | 0xA4BC30 | at cooldown end: windup (6) in the same tick |

* cooldown = trunc(trunc(cooldown x cooldown modifiers) x random(weapon_cooldown_randomization_min, _max) / 100)
  (`0x96E5A0`; tuning combat 80 / 120 in vanilla and Elite, CombatInfo +0xB8 / +0xBC) - on average about half a tick
  less than written;
* reload = trunc(min) + trunc(random x (trunc(max) - trunc(min))) (`0xA48F10`, both through the reload modifier);
* F (bursts per reload) = min + Random::GetMax(max - min) (`0x8221E0`; Util.dll `GetMax(n)` = rand % n, so max itself
  never comes: frequency 8-10 gives 8 or 9). The counter is checked at the burst's end and counted down at the
  winddown's end: a reload after every F-th burst - F, not F + 1;
* wind_up / wind_down are used as loaded (whole ticks), no modifier.

So per reload: F x (wind_up + B + wind_down + cooldown) ticks + reload, F x shots-per-burst x damage; without reloads
one burst per (wind_up + B + wind_down + cooldown) ticks, plus one tick when the cooldown is 0. Melee (MeleeWeapon,
update 0x9AAC70: 6 windup, 7 strike 0x9AAE10, 8 winddown 0x9AAEA0, 10 cooldown 0x9AAF20, start 0x9AB020):
max(wind_up, 1) + 1 + max(wind_down - 1, 0) + cooldown ticks per strike - the same as the tooltip's wind_up + wind_down
+ cooldown when wind_up and wind_down are >= 1. UnitStats takes the exact expectation over every random value the
engine can draw (`weapon_dps` in unitstats.c), damage / cooldown / reload through the modifier function as before, the
level multiplier as before; the tooltip number is still in the log ("tooltip").

grantovich's shotgun by this (wind_up 0 assumed): 1 + 5 + 14.5 = 20.5 ticks per shot, 9 x 20.5 + 30 = 214.5 ticks per
180 damage = **8.39 DPS** (his 8.6 has no firing tick and no cooldown truncation).

### Checked on stand 1 (06.11.2026)

`unitstats/stand/session_v4.sh` + `unitstats_v4.scar`: IG vs Eldar, AI off; nine of our squads (wargear / upgrade
applied by script: commander shotgun, devils with the guardsmen shotgun, scouts with shotguns), each attacking its own
target that cannot die (`SGroup_SetInvulnerable`) nor shoot (`shoot_enable_modifier` MUT_Enable -1); our squads take no
suppression (`Modify_ReceivedSuppression` 0). `ShotProbe.dll` (`unitstats/stand/shotprobe.c`, stand only) hooks the
fire-one-shot slots of both ranged classes and the weapon updates and logs every shot / strike / windup / reload with the
sim tick; `shots.py` gives the DPS per weapon over whole magazines (first windup after the first reload to the first
after the last). 4.5 minutes; logs `unitstats/stand/ShotProbe_stand1_0611_v4.log.gz`, `UnitStats_stand1_0611_v4_elite.log`,
table `shots_stand1_0611_v4.txt`.

| Weapon (squad) | kind | was (0.3, tooltip) | now (0.4) | measured | shots |
|---|---|---|---|---|---|
| ig_guardsmen_shotgun (devils, 12 weapons) | single, no reload | 8.82 | 8.57 | 8.57 | 1786 |
| ig_commander_shotgun (commander) | single, reload 8-10 x 4 s | 11.74 | 11.32 | 11.29 | 111 |
| sm_shotgun (scouts, 3) | single, reload 8-10 x 4 s | 14.67 | 14.15 | 14.12 | 325 |
| ig_guardsmen_lasgun (guardsmen, 12) | burst 1 s, reload 6-8 | 4.32 | 4.35 | 4.35 | 2366 |
| sm_bolter (tactical, 3) | burst 2 s, reload 6-8 | 14.58 | 14.66 | 14.63 / 14.78 / 11.72 | 736 |
| sm_bolter_devastator (2) | the same | 7.00 | 7.03 | 7.04 | 516 |
| sm_heavy_bolter (devastator, setup) | burst 2 s, reload 10-12 | 216.39 | 219.32 | 219.51 | 2400 |
| sm_autocannon_predator | projectile, reload every shot | 32.43 | 31.58 | 31.58 | 67 |
| sm_chain_sword_assault (assault, 3) | melee | 26.92 | 26.92 | 21.03 (86 % of strikes exactly 13 ticks apart) | 460 |
| ork_choppa (sluggas, 6) | melee | 25.00 | 25.00 | 22.56 (95 % exactly 10 ticks apart) | 1389 |

Ranged: within 0.3 % wherever the weapon kept firing (one tactical marine's 11.72: pauses in its fire, the other two
14.6 / 14.8). Melee: the strike cycle is exactly the formula's (13 / 10 ticks); the measured mean is lower because now
and then a melee unit stops striking for 3-5 s (repositioning, special attacks) - not a part of a weapon's own cycle,
not counted. The heavy bolter's setup is spent once per engagement, not in the cycle (not counted).

### Short armour names, language

`ARM_SHORT` in unitstats.c: infantry "Infantry / Пехота", infantry_fire_resist "Inf. (fire) / Пех. (огн.)",
heavy_infantry "Heavy inf. / Тяж. пех.", super_heavy_infantry, commander "Commander / Командир", vehicle "Vehicle /
Техника", building, building_light, building_defence, building_ig_turret. Russian when the game's own armour type names
(the LocStrings of the world tuning) contain Cyrillic, else English; `[UnitStats] Language=auto|en|ru`;
`[ArmourNames] <internal>=<text>` (UTF-8) overrides. The effect tags ("heavy", "vs veh", "no retreat") follow the same
language. The English game's $NormalFont draws Cyrillic (stand, `Language=ru`).

### Effects in three rows

Two rows at `[Effects] FontSize` (18) beside the stat rows hold about four cells; when a dry run at that size does not
hold all of them, the block switches to three rows at `CompactFontSize` (14) in the same height (back to two rows when
they fit again, 5 % margin). Grantovich's case (CQC infantry, fire resist, six effects): 0.3 showed 3 (his screenshot), two rows with the short
armour name 4 (`zoom_v4a_two_rows_4of6.png`), 0.4 all six
(screenshots `/var/www/media/dow2_shots/unitstats/v4/zoom_*`). Switching re-makes the cells on the next update (250 ms).

## v5 - the attribute editor's DPS (0.5, 07.11.2026), a launcher add-on

grantovich (balance, 07.11): "the shotgun - 20 damage, wind_up 0, cooldown 1.5, wind_down 0.5, 9 shots, reload 3 s - is
180 / (9 x (0 + 1.5 + 0.5) + 3) = 8.57 in the editor and in my sheet; 0.4 says 8.3, there is a term too many". He checks
balance with these numbers, so they must be the editor's, not the engine's.

### What was wrong

- 0.2/0.3 showed the game's tooltip formula (Util_GetWeaponDPS): for a weapon with a `burst_info` table it leaves out
  wind_up / wind_down and adds the burst's duration - a "burst" with no rate of fire is one shot that lasts one tick, so
  +0.1 s per shot: 180 / (9 x 1.6 + 3) = 10.3. His shotgun is such a weapon (as Elite's pathfinder carbines / ion rifle).
- 0.4 showed the engine's real cycle (section v4, checked against fired shots): +1 tick before the first shot of a burst,
  the randomised cooldown cut to ticks, a reload after F = min..max-1 shots (not the mean of min and max): with reload
  frequency 8-10 that is 8.5 shots per reload, (0 + 0.1 + 0.5 + 1.45) per shot: 170 / 20.4 = 8.3.
- Every weapon time was the engine's 0.1 s ticks, cut down at load: wind_down 0.49 (all bolt / plasma / melta pistols),
  0.83 (grenades), cooldown 0.75 (long rifle, plasma rifles) lost their last digit.

### The formula (shown)

    DPS = shots x damage / (shots x (wind_up + firing + wind_down + cooldown) + reload)

- shots = reload frequency (min + max) / 2 (as the editor numbers read and the game's own tooltip takes them); no reload
  frequency: one shot, no reload term;
- reload = reload duration (min + max) / 2;
- damage = damage_hp per shot; a projectile weapon x projectiles_per_shot; a real burst (rate_of_fire > 0) x rate_of_fire x
  burst duration (damage_hp is per second of firing); a `burst_info` without a rate of fire is one shot;
- firing = the burst duration (min + max) / 2 for a real burst, else 0;
- melee: damage / (wind_up + wind_down + cooldown), no reload (the game's melee tooltip);
- damage, cooldown and reload through the game's weapon modifiers (upgrades, wargear, buffs), times the level's damage
  multiplier; squad = the sum of its models (ranged: every gun; melee: each model's best), "(3x14.58)" per model;
- shown with two decimals under 100 (one under 1000), trailing zeros dropped: 8.57, 14.58, 25, 216.4.

The engine's real cycle (0.4's number) and the tooltip number are still in UnitStats.log ("engine", "tooltip");
`[UnitStats] ShowEngineCycle=1` shows the engine's instead (one number at a time, never both).

### The blueprint's own seconds

The WeaponBag loader (DOW2.exe 0x820C..0x821A) reads every time with prop::GetFloatWithDefault and stores only
SecondsToTicks::operator()(seconds) (SimEngine, IAT 0x00F8850C) - the float is gone after load. UnitStats puts its own
function into that one IAT slot of DOW2.exe at start: it calls the game's and returns its result unchanged; when the
return address is one of the loader's seven time fields (cooldown 0x820D6F -> bag+0xF0, wind_up 0x820F2B -> +0x10C,
wind_down 0x820F66 -> +0x110, reload min / max 0x821004 / 0x82103F -> +0x11C / +0x120 (bag in EBX), burst min / max
0x8219EE / 0x821A29 -> +0x174 / +0x178 (bag in EDI)) it notes the seconds by bag and field. The bags are loaded with the
match, after the DLL: on stand 1 all 2222 weapon bags of an Elite skirmish were noted. A noted value is used only while
it still gives the bag's ticks; anything else (a bag loaded earlier, an exe not as 3.19 - the seven call sites are checked
before the slot is touched) falls back to ticks / 10. Nothing of the simulation changes.

### Checked on stand 1 (Elite 3.2.1, 07.11.2026)

`unitstats/stand/session_v5.sh` + `unitstats_v5.scar` (squads spawned for player 1, selected one by one, a screenshot of
each), expected numbers by hand from the attribute files with `unitstats/stand/editor_dps.py` (Elite attrib over vanilla).
Screenshots: /var/www/media/dow2_shots/unitstats/v5/ (zoom_*, full_*), log `unitstats/stand/UnitStats_stand1_0711_v5_elite.log`.

| Weapon (squad) | kind | attributes | by hand | 0.5 shows | 0.4 | tooltip (0.3) |
|---|---|---|---|---|---|---|
| tau_pathfinder_pulse_carbine (pathfinders, 4) | "burst" with no rate = one shot, wind_down | 11 dmg, cd 0.5, wd 0.5, reload 3, 6-8 | 7 x 11 / (7 x 1.0 + 3) = 7.70 | 7.7 (4x7.7 = 30.8) | 7.28 | 10.69 |
| sm_shotgun (scouts + shotgun upgrade, 3) | single, wind_down, reload | 30 dmg, cd 1.0, wd 0.6, reload 4, 8-10 | 9 x 30 / (9 x 1.6 + 4) = 14.67 | 14.67 (3x = 44.02) | 14.15 | 14.67 |
| sm_bolt_pistol_asm (assault marines, 3) | single, wind_down 0.49 | 14 dmg, cd 1.0, wd 0.49, reload 3, 6-8 | 7 x 14 / (7 x 1.49 + 3) = 7.30 | 7.3 (3x = 21.89) | 7.32 | 7.66 |
| eld_long_rifle (rangers + long rifle) | wind_up, cooldown 0.75 | 27 dmg, wu 0.2, cd 0.75, wd 0.8, reload 2, 1 | 27 / (1.75 + 2) = 7.20 | 7.2 (3x = 21.6) | 7.20 | 7.30 |
| ig_kasrkin_plasma_gun (kasrkin + plasma) | burst 2 s x 4/s + wind_down | 43.75 dmg/s, cd 1.5, wd 0.5, reload 3, 6-8 | 7 x 87.5 / (7 x 4 + 3) = 19.76 | 19.76 | 19.83 | 22.27 |
| sm_bolter (tactical, 3) | burst 2 s x 2/s | 25 dmg/s, cd 1.0, reload 3, 6-8 | 7 x 50 / (7 x 3 + 3) = 14.58 | 14.58 (3x = 43.75) | 14.66 | 14.58 |
| sm_heavy_bolter (devastator) | burst 2 s x 16/s | 300 dmg/s, cd 0.5, reload 3, 10-12 | 11 x 600 / (11 x 2.5 + 3) = 216.39 | 216.39 (+ 2 bolters 7.00) | 219.32 | 216.39 |
| ork_rokkit_launcha (tankbustas) | projectile x 3 | 12.8 dmg, wd 4.0, no reload | 3 x 12.8 / 4 = 9.60 | 9.6 | 9.14 | 3.20 |
| sm_chain_sword_assault (assault marines) | melee | 35 dmg, wu 0.8, wd 0.5, cd 0 | 35 / 1.3 = 26.92 | 26.92 (3x = 80.77) | 26.92 | 26.92 |

Vanilla (stand 1, 07.11, `unitstats/stand/vsession_v5.sh`): UnitStats.dll alone in dow2-patches with the launcher's vanilla
loader (vloader-1), no ini - the panel as under Elite (scouts 22.75 (3x7.58), force commander 13.29 / 39.23), the weapon
times noted there too (the commander's bolt pistol, wind_down 0.49: 13.29, the tooltip's 13.95); log
`UnitStats_stand1_0711_v5_vanilla.log`. So the store entry is `games: ["elite", "vanilla"]`.

grantovich's own shotgun (Hardened Veterans, newer than the stand's Elite data) has the pathfinder carbine's shape:
180 / (9 x 2.0 + 3) = 8.57 with 0.5 (0.4: 8.3, 0.3: 10.3).

## v6 - replays (0.6, 19.11.2026)

SirItos: "We have the unit stats DLL - let's try to show them in the replay, maybe as extra info when you hover a unit, if
there's already some tooltip there." Option `[UnitStats] Replay=1` (default; the launcher's option "Also in replays"),
settings in `[Replay]`. Only in a replay (game type settings `*(0x01335A78) + 0x118` has 0x800 - also LiveReplay's games);
live matches and the selection panel are as in 0.5.

### What a replay shows (DOW2.exe 3.19)

A replay has no selection panel: its form's per-frame update (0xB3DA00 through vtable 0x01115490) never runs, so 0.5 showed
nothing. The replay HUD at the bottom is **`ui\movies\hud\observer_player_list`** (000_data.sga, Elite does not override it;
form made in 0xB3C780, vtable `0x01115D04`, slot 4 = the same generic per-frame update 0xB3DA00), filled every frame by
**`BindingObserverPlayerList`** (Mac symbols; vtable `0x01119224`, slot 6 = its update `0xB65020`):

* `player_list_mc.slot0<s>` - one panel per player (s = the UI slot), in it `multi_select.mini_portrait0<i>` (i = 0..6) the
  squad icons. UpdatePlayerSquads `0xB66FA0` walks `Player::GetSquads` and, for the i-th squad, takes the widget
  `binding + 0x128 + (s * 0x36 + i) * 4`, puts the **squad id at widget + 0x3C4** (`squad + 0x40`) and the icon's tooltip:
  type 2, title `+0x254` = the squad's name, brief `+0x25C` = "Level N" (`+0x250` = has a tooltip; `0x687500` sends it to
  the movie with `Receive_SetTooltipInfo`).
* `player_list_mc.unit_info_mc` (560 x 144 in its own units, above the right team) - the **selected** squad:
  UpdateSelectionAndPortrait `0xB66200` shows the front of the binding's selection container (+0x64): portrait, name,
  "Light Infantry (infantry fire resist armor)", level, health, models. In a replay a click on a squad icon or on a unit
  selects it exactly as in a game (stand: the panel shows it and stays) - the same selection object 0.5 reads.

Hovering an icon shows the game's own tooltip - not part of that movie: **`TooltipPanel`** (`ui\movies\message_boxes\tooltip`,
form made in 0xAE2030, vtable `0x0110D8AC`, slot 4 = OnUpdate `0xAE35F0`). Each frame OnUpdate reads the movie manager's
tooltip info `*(0x01335088) + 0x2C` (what `Receive_GetTooltipInfo` of the movie under the cursor gave): `+0x208` type,
`+0x204` the widget, `+0x20C`/`+0x214` title/description. Type 2 (the squad icons) -> the movie's `ShowUpgrade` every frame
(`upgrade_mc`: name_txt, brief_txt, description_txt one under the other) -> `ShowTooltip` -> `g_tooltip_frame0`
(a `TooltipFrame`) sized to it, `_level0.g_tooltip_width/height`; then `0xAE40E0` reads those two into the panel
(`+0x4C`/`+0x50`) and `0x682070` (ECX = the form) places the movie by the cursor through OnUpdateViewport `0xAE3D70`
(left/up of the cursor when it would leave the screen - with that size).

### What 0.6 does

* **Tooltip** (`[Replay] Tooltip=1`): our hook runs after the game's OnUpdate. Hovered widget (info type 2) = one of the
  binding's icon widgets (the binding pointer is taken in its own update, slot 6, chained) -> id at +0x3C4 -> the squad
  among `PlayerManager` (world +0x194) `GetPlayerAt` / `Player::GetSquads` (the container is its virtual base, as 0xB66FA0)
  by `squad + 0x40` - SimEngine exports only, read-only. Our clip `us_tt` goes into `upgrade_mc` right under the game's
  lines (their heights read back), the same two stat rows and effect icons as the panel (`TooltipFontSize=15`), then the
  frame is grown: `g_tooltip_frame0.m_client_width/height` + its own `UpdateFrame()`, `_level0.g_tooltip_*` from its
  `GetWidth/GetHeight`, the panel's +0x4C/+0x50 and `0x682070` again - so the bigger tooltip is kept on screen the
  game's way. Any other tooltip: `us_tt` hidden (the game sizes its frame anew every frame).
* **Selected squad** (`[Replay] Selected=1`): our clip `us_box` in `unit_info_mc`, its bottom 6 units above that panel,
  on a dark backdrop (`Backdrop=55`, the AS drawing API: `beginFill/lineTo` in a child clip), `FontSize=18`, effects
  wrap at `Width=520`. Exactly one squad selected, as 0.5. With three players a side `player_list_mc` is on its frame 4
  and `unit_info_mc` sits at the very top of the movie's stage (y -234 under player_list_mc at 234.65; the stage is
  1050 x 468) - the movie draws nothing outside its stage, so the box above was invisible (stand, 3v3): when
  `player_list_mc._y + unit_info_mc._y - box height < 0` the box goes left of the panel instead, top aligned.
* The squad's numbers are the same functions as 0.5 (squad_stats, eff_values, four times a second); the boxes are their own
  layout (`RBox` in unitstats.c), the panel's code is unchanged except that the item texts come from one function now.

### Checked on stand 1 (19.11.2026)

`unitstats/stand/replay_session.sh` + `replay_drive.sh` (replay from the -init script through `SetGamePlayback`, the DLLs in
Elite_DLLs or, for vanilla, dow2-patches with the launcher's loader; xdotool hovers and clicks the squad icons from a command
file), `CrcTrace.dll` beside it, `fastbench_1113/bin/reccmp.py` against the replay's own per-tick sync hashes.
Screenshots and logs: /var/www/media/dow2_shots/unitstats/replay_1119/.

| Replay | data | run | CRC vs the replay's hashes |
|---|---|---|---|
| 67343d34 MrCrow vs Adila, 2p_calderisdunes, 1v1 | Elite 3.2.1 | 16 min, 12 min of it hovering all icons (471 hover changes, 14 selections) | 10549 ticks, equal except tick 0 |
| 1bef8d8a FreshMangoJuice + 2 vs 3, 6p_fen_dunloch, 3v3 | Elite 3.2.1 | the whole replay (14700 ticks, partly at 4x), 10.5 min hovering all 6 panels (509 / 12) | 14699 ticks, 0 differ |
| a53ddae9 anadi_ch vs Jötunn, 2p_calderisrefinery, 1v1 | vanilla | 7.5 min, 5.5 min hovering (233 / 11) | 4996 ticks, equal except tick 0 - the same without the DLL (CrcTrace alone: tick 0 differs too, the two traces equal on all 1082 common ticks) |

No fault, no watchdog line, no crash in any run. 0.5 in the same replay: nothing at all (`00_v05_replay_nothing_shown`).

## v7 - effects in the numbers and the bars, clear of the native widgets (0.7, 26.11.2026)

grantovich (Discord, 26.11, screenshot of a Chimera with two squads inside: our "-25%" over the first of their portraits):
1. "the buffs / debuffs of a transport are drawn over the icons of the units inside it";
2. "buffs and debuffs to speed, range, sight, damage and melee skill: change the number itself - 113 grows by the buff and turns
   green, a debuff lowers it and turns it red; no separate lines";
3. "energy and HP buffs: into the bar under the portrait".

### The numbers (what they are, how the colour is decided)

The numbers were already the engine's modified values; 0.7 compares each with the same number without any modifier:

| Number | shown (the engine's, as before) | compared with (no modifier) | effects it takes in (no icon of their own any more) |
|---|---|---|---|
| ranged / melee DPS | the editor's formula with damage, cooldown, reload through the weapon modifier function `0x8A6790` (type 7 damage already multiplies in the melee / ranged / projectile damage types 0xE / 0xF / 0x10 - `0x8A65C0`), x the level multiplier | the same formula with the weapon bag's raw damage / cooldown / reload (same level multiplier) | damage_weapon, damage_melee / ranged / projectile_weapon, cooldown_weapon, reload_weapon |
| range | the weapon's GetMaxRange - the range allowance | the weapon bag's max range - the allowance | range_maximum_weapon |
| speed | moving_ext speed_max through the entity modifier function `0x8A6AC0` type 6 | moving_ext speed_max | speed_maximum |
| sight | SightExt +0x28 | that value with the entity modifiers of type 0x0A taken out: `0x8A6AC0` gives (v + add) x mul, f(1) - f(0) = mul, f(0) / mul = add, base = v / mul - add | sight_radius |
| melee skill | the game's getter `0x862CB0` (leveling skill + type 0x2F) | the same, type 0x2F taken out | skill_melee |

Green when the shown number is above the base by more than half a percent, red when below (float noise of the modifier
functions stays white). A level-up is not an effect (its multiplier is in both). Permanent modifiers from upgrades count as
effects too (the number differs from the blueprint's) - the same as the effect icons always did.

### The bars

`status_bars.health` / `.energy` (vanilla and Elite movies alike): `amount_txt` "500 / 500" (DefineEditText 151 / 160, white,
centred over the bar; the game sets it with `.text` through `Receive_SetText`). max HP (entity health_maximum) / max energy
(squad energy_maximum) changed: the native text is coloured green / red with the movie's own `Receive_SetTextColor`, back to white
when the effect is gone, nothing or another squad is shown. Green on the green HP bar was unreadable (stand run b), so while it is
coloured a dark backing (our clip `us_bg` at depth 9 of the bar - over the fill, under `amount_txt` at 10 - drawn with the AS
drawing API, sized to `amount_txt.textWidth`) stands behind the number. HP / energy regeneration (entity health_regeneration / squad
energy_regen_rate) changed: our clip `us_n` inside the bar - the effect's icon and "+100%" - right aligned at the bar's right
end; when the centred native number would reach it, `amount_txt._x` is moved left just enough (and put back with the note).
`[UnitStats] BarEffects=0`: these four stay icons. In the replay boxes (no such bar there) they stay icons.

### The icons left: clear of the native widgets

The effect icons kept are those no number shows (damage / suppression / accuracy taken, accuracy, armour penetration, burst,
vs-armour damage, knockback, recharge, hidden / no fire / no retreat). The squads inside a transport or a building are the
portraits `main_panel.multi_select.mini_portrait00..07` - in the same strip as the effect rows (core_actions x -483 + 67 per
portrait, y 146..207, stand 1). Every update their boxes are read back from the movie (`_visible` of the clip and every parent;
its `_x/_y/_width/_height` in its parent, every parent's `_x/_y/_xscale/_yscale` up to `_root`, then into core_actions' units with
core_actions' own `_x/_y/_xscale/_yscale`) and a row of icons starts `[Effects] Gap` right of every visible portrait it overlaps
by more than 30 % of the height. What does not fit then is dropped as before (the log says "not all fit").
Not taken as obstacles: `main_panel.reinforce_queue_btn` and `squad_full` / `squad_partial` - their boxes read back x -478..-299,
y 51..230 (hidden progress dial and rollover frames) while what they draw stays above the strip; taking them pushed every icon off
an infantry squad's panel (stand run a).

`[UnitStats] BuffColors=0` is 0.6 exactly: white numbers, every effect an icon (the portraits are still avoided).

### Checked on stand 1 (26.11.2026)

`unitstats/stand/session_v7.sh` (Elite 3.2.1) / `vsession_v7.sh` (vanilla 3.19, the launcher's loader) + `unitstats_v7.scar`:
Eldar (Warlock) vs IG (Lord Commissar), AI off; effects from abilities (Guide, Fortune, exarch aura, suppression by a heavy weapon
team, the commissar's execution, Frenzy) and from SCAR modifiers (Modify_UnitSpeed / ReceivedDamage / WeaponDamage /
WeaponAccuracy / SightRadius, Modifier_Create health_maximum / health_regeneration / skill_melee / energy_maximum /
energy_regen_rate); a Chimera and a Falcon with a squad loaded by Cmd_InstantGarrison. Screenshots
/var/www/media/dow2_shots/unitstats/v7/ (raw runs in raw/, replay in replay/), logs there too.

| Case | shown | without effects (log) |
|---|---|---|
| Chimera + guardsmen inside, speed x0.75, damage taken x0.75 | speed 6.0 red; "-25%" icon right of the two portraits (core_actions x -483..-355 read back) | speed 8.0 |
| Falcon + guardians inside, damage x1.2, accuracy x1.5, damage taken x0.6, melee taken x0.8 | ranged DPS 83.56 green; "+50%" "-40%" right of the portraits (third did not fit) | 69.63 |
| Guardians + Guide + Fortune | ranged 56.88 / melee 43.33 / range 49.7 green; Fortune "-30%" and cover "-50%" "-50%" icons | 43.75 / 33.33 / 38 |
| Banshees + exarch aura | speed 6.0 green | 5.5 |
| Guardians under heavy weapon fire (cooldown x20, speed x0.35) | ranged 6.69 red, speed 1.9 red | 43.75 / 5.5 |
| Guardians, sight x0.7, melee skill +20 | sight 28 red, skill 70 green | 40 / 50 |
| Guardsmen after the execution (damage x2) | ranged 43.24 / melee 20 green | 21.62 / 10 |
| Warp spiders, max HP x1.25, regeneration x2 | "950 / 950" green on its backing, regeneration icon + "+100%" | - |
| Warlock, max energy x1.5, energy regeneration x0.5 | "57 / 150" green, energy icon + "-50%" red | - |
| fresh guardians after all that | everything white, the bars as the game draws them | - |

Vanilla (vsession_v7.sh, the Elite-only abilities left out): the same numbers and colours (Falcon 77.63 green / 64.69 - vanilla
data), the Chimera's icon right of its portraits. Replay (Elite 1v1 67343d34, the 0.6 harness): tooltip and selected-squad box
as in 0.6. No fault, no watchdog line in any run. The first vanilla run froze 15 s in: its SCAR asked for the exarch aura, which
vanilla does not have under that name - in -dev that stops the simulation (no panel update at all, ours idle); the script now
leaves those abilities out for vanilla.

## v8 - flat regeneration (0.8, 26.11.2026)

noofancy's screenshot (0.6): Hormagaunts beside a Brood Nest, 463 / 640, only their own "-40%" (melee damage taken) shown. The
Brood Nest (`ebps/pvp/race_tyranid/buildings/tyr_spawning_pool`, always-on `tyr_heal_aoe_broodnest`) puts
`health_regeneration_modifier`, usage addition, **0.1** on allied infantry in radius 30 - its tooltip says "1 HP/s". The
regeneration the engine reads (`0x85C3C0`, `0x8A6AC0` type 1) is per sim tick, so are the additions: Elite's data has 121
health_regeneration additions (98 of them 0.05..0.35, up to 2.4) and 80 energy_regen_rate additions (0.05..0.35). The effect
reader got mul 1, add 0.1 right, but the "is there an effect" score counted an addition as |add| / 100 (made for +50 HP,
+10 melee skill): 0.001 against the 0.004 cut - never shown, in 0.6 (an icon) as in 0.7 (the bar).

0.8: `eff_score` - any addition above 1e-4 scores at least 0.005 (no addition gives an exact 0: `(0 + 0) x mul`); the mode
`EM_REGEN` for health_regeneration / energy_regen_rate writes an addition x 10 per second ("+1/s", "-0.5/s", "+0.25/s"), a
multiplier as before ("+100%"), both "+100% +1/s". The other additions of the data were already above the cut (max HP 50..900,
energy max 20..100, range 4..15, melee skill 1..50, knockback 100); speed additions 0.15..0.25 only colour the speed number
(compared with the blueprint, no score involved).

Stand 1, Elite 3.2.1 (`unitstats/stand/session_v8.sh` + `unitstats_v8.scar`: Tyranids, a real Brood Nest made by
Entity_Create, six Hormagaunt broods at half HP, model 0 HP logged every 2 s). Screenshots /var/www/media/dow2_shots/unitstats/v8/.

| Squad | shown at the HP bar | HP of model 0 |
|---|---|---|
| X at the Brood Nest | regeneration icon + "+1/s" green | +1.5 per s |
| Y nothing of ours (in the nest's radius too) | "+1/s" | +1.5 per s |
| Z SCAR addition 0.1 (+ the nest's) | "+2/s" | +2.5 per s |
| M regeneration x2, damage taken x0.75 | "+100%"; the "-25%" icon as before | - |
| B regeneration x2 and +0.1 | "+100% +1/s" | - |
| N addition -0.05, out of the nest's radius | "-0.5/s" red | stays (its own 0.05 per tick minus 0.05 = 0) |

Each 0.1 of addition = 1 HP/s more (Z - Y), the per-second factor 10 confirmed; the half HP/s more than the additions is the
Hormagaunt's own regeneration (0.05 per tick, which N's -0.05 cancels). No fault, no watchdog line.

## v9 - regeneration among the stats (0.9, 26.11.2026)

noofancy (launcher feedback, 26.11): "I'd like these stats - the per cent and the addition [of regeneration] - shown not at the HP but
with all the other stats". Max HP / max energy stay in the bars (grantovich, 0.7); only regeneration moves.

- HP regeneration (entity health_regeneration) and energy regeneration (squad energy_regen_rate) are two more items of the panel's
  stat rows (`I_HPREG`, `I_ENREG` - panel only, after the seven of `NITEMS`; the replay boxes keep their icons): the game's trait
  icon the effects list used for them before 0.7 (`icon_traits_xp2/health_regeneration.dds`, `energy.dds`; `[EffectIcons]
  Regeneration` / `Energy`) and the 0.8 text ("+1/s", "+100%", "+100% +1/s", "-0.5/s"), green / red by what it means for the squad.
  Only while an effect changes it: no effect, no item, the other stats stay where they were. Fold kind `FOLD_REGEN` (with
  `BuffColors=1`; `BuffColors=0` = 0.6, an icon); `BarEffects` is now only max HP / max energy. The bar's note clip `us_n` is gone.
- Where: the stats keep their places right aligned at Retreat; a regeneration item goes to the left end of the row with more room,
  room counted to the native widgets of the strip (the cargo portraits read back as in v7) or, with none, to `[Effects] Left`.
  `scan_native` runs before the stats now (it set only the effects' layout before).
- Fit: an item at the stats' size takes ~180 units ("+100% +1/s") of the ~535 between `[Effects] Left` and Retreat. A hero with HP and
  energy regeneration and three passive resistances (stand run a: Chaos Lord) left room for one of the three effects even in three
  compact rows. Now, when a full placement of the effects in compact rows still drops some while a regeneration item is shown, the
  regeneration items go to 3/4 size (icon too, centred in the row) until another squad is selected (log "v9: 1 of 3 effects fit -
  the regeneration items at 3/4 size"); run b: all three effects shown.

Stand 1, Elite 3.2.1 (`unitstats/stand/session_v9.sh` + `unitstats_v9.scar`: Tyranids, a real Brood Nest, hormagaunts with
regeneration modifiers, our hero (index 0 of the player's squads came out a Chaos Lord) with HP regeneration x2, energy regeneration
+0.05, max energy x1.5, damage taken x0.8, and an IG Chimera of ours with guardsmen loaded by Cmd_InstantGarrison, regeneration +0.1,
speed x0.75, damage taken x0.75). Screenshots /var/www/media/dow2_shots/unitstats/v9/ (raw runs in raw/a, raw/b), logs there too.

| Squad | stat rows | bars / effect icons |
|---|---|---|
| hormagaunts at the Brood Nest | regeneration icon + "+1/s" green, left end of the top row (DPS) | HP bar as the game draws it; "-40%" melee taken icon |
| regeneration x2, damage taken x0.75 | "+100%" | "-40%" "-25%" icons |
| x2 and +0.1 | "+100% +1/s" | "-40%" |
| -0.05 | "-0.5/s" red | "-40%" |
| nothing | no regeneration item, no gap | "-40%" |
| Chimera with guardsmen inside | "+1/s" (top row), speed 6.0 red | two cargo portraits (x -483..-355), "-25%" right of them, nothing covered |
| Chaos Lord: HP x2 (+ the nest's +0.1), energy +0.05, max energy x1.5 | "+100% +1/s" and "+0.5/s" at 3/4 size, both in the top row | energy "150 / 150" green on its backing; "-70%" "-50%" "-20%" in three compact rows |
| the hormagaunts again | "+1/s" at full size again | - |

No fault, no watchdog line.

## v10 - a live match as an observer (0.10, 26.11.2026)

noofancy (fb 2117): "as an observer UnitStats does not work". His log: the replay boxes worked in a replay (00:33), then a live
3v3 he joined as an observer (00:35-00:40, PerfLog "match") had no UnitStats line at all. An observer in a LIVE match gets the
replay HUD - `observer_player_list` with the squad icons and `unit_info_mc`, the squad icon tooltips, no selection panel - but the
game type (settings `*(0x01335A78) + 0x118`) is the match's own (4 for a custom game with computers), not 0x800, and 0.6 drew
the boxes only for 0x800.

0.10: `is_obs_view()` instead of `is_replay()` in both box paths (the observer panel's update and the tooltip): 0x800, or the
match's GameInfo (`settings + 0x118 + 0x810`, count `+0x814`, 0xA8 a slot, `+0` type - the table MatchSpeed reads) has a slot
of type 2 (local observer) and none of type 0 (local player). Re-read once a second; logged when it changes ("v10: ...").

The watchdog (v3) counts frames of the panel updates; the panel's update stops whenever the game leaves a match, so it logged
"has not run for 5 s ... last in idle" after every replay or observed match - not a hang. It now stays quiet while `g_where`
is "idle" (a real hang is inside a step of ours or of the game's panel update).

Stand 1 (`unitstats/stand/session_v10.sh`, the menus clicked through `ui.sh`): Multiplayer -> Custom Games -> Private -> Ready,
Observers 1 "Open this slot" + "Move to this slot", Expert computers in the four team slots, Start Skirmish. Log: "game type 4,
8 slots, 1 local observer, 0 local player"; hovering an icon - the tooltip with the numbers; a click - the box over the panel.
Screenshots /var/www/media/dow2_shots/unitstats/v10/shots/ (m15 tooltip, m16 both).

## v11 - max HP / max energy among the stats (0.11, 26.11.2026)

noofancy (launcher feedback fb 2135, a screenshot of Hormagaunts with Adrenal Glands, the bar "704 / 704" on our dark backing): "max
HP is not shown in the HP bar, there is just a dark strip; I want it where all the other stats are, not in the HP bar". The same
move as v9 for regeneration, now for the last two effects that were in the bars.

- Two more items of the panel's stat rows: `I_HPMAX` (entity health_maximum; `icon_traits_xp2/health_generic.dds`, `[EffectIcons]
  Health`) and `I_ENMAX` (squad energy_maximum; `energy.dds` + a small "max" / "макс" - energy regeneration has the same icon and
  "/s"). Text as the effect cells: "+10%", an addition "+40", both "+10% +40"; green / red. Only while an effect changes it. Order of
  the extra items: max HP, HP regeneration, max energy, energy regeneration (`NITEMS..NPITEMS`), each to the left end of the row
  with more room, as v9; the 3/4 size step of v9 covers all four.
- The bars are the game's own again: `bars_update` gets `on = 0` (puts a tint back to white, hides `us_bg`). `[UnitStats]
  MaxInBars=1` = 0.7-0.10 (the coloured bar number). The old key `BarEffects` is not read: every earlier ini shipped it `=1`.
- The replay / observer boxes are unchanged (no bar there, these effects were and stay icons).
- Hero armour wargear in Elite is a health_maximum modifier (79 wargear blueprints carry one), so a geared hero has the max HP item
  most of the time. Room: one or two extra items leave the effects their place (hormagaunts: "+10%" and two effect icons; "+10%" and
  "+100%" in the other row). Four extra items on a hero (the stand's worst case) take the strip: even at 3/4 size the three
  resistance icons did not fit (log "0 of 3 effects fit"); the stats and the four items are shown, the effects dropped, as any
  "not all fit" before.

Stand 1, Elite 3.2.1 (`unitstats/stand/session_v11.sh` + `unitstats_v11.scar`, Tyranids, AI off; screenshots
/var/www/media/dow2_shots/unitstats/v11/raw/a):

| Squad | stat rows | bar |
|---|---|---|
| A hormagaunts, max HP x1.1 (as Adrenal Glands) | "+10%" green | "435 / 704" white, no backing |
| D, max HP +40 | "+40" green | "552 / 960" |
| B, max HP x1.1 and regeneration x2 | "+10%" (top row), "+100%" (bottom row) | "546 / 704" |
| N, max HP x0.8 | "-20%" red | "377 / 512" |
| K, nothing | no extra item, no gap | "465 / 640" |
| hero (Chaos Lord) max HP x1.2, HP regen x2, energy regen +0.05, max energy x1.5 | "+0.5/s" "+100%" "+20%" / "+50% max", at 3/4 size | both bars white |

No fault, no watchdog line.

## v12 - icons beside the coloured numbers, rows end at the stats (0.12, 29.11.2026)
noofancy in the launcher's feedback 29.11 (fb 2199; fb 2137 27.11).
- **The gap.** `eff_place` fills the icon rows from `[Effects] Left` (or right of the native widgets of the strip) and the stat items are
  right aligned, the max HP / regeneration items at their left end (`layout`, v9 / v11) - so there was empty space between the last
  icon and the first item. `layout_eff` now shifts each row of the final placement right so that it ends `[Effects] Gap` before
  `eff_row_right` of that row (the dry run that picks two / three rows is unchanged; a shift only moves right, inside the room
  `eff_row_left`..`eff_row_right` already clear of the cargo portraits). `[Effects] Align=left` = as 0.3-0.11.
- **Battle Cry.** Since 0.7 `compose` got `FOLD_STAT` with BuffColors=1: damage / melee / ranged damage, cooldown, reload, range, speed,
  sight and melee skill effects only coloured their number. With `[UnitStats] BuffIcons=1` (default) the fold leaves `FOLD_STAT` out -
  those effects are cells again (the number keeps its colour), both in the panel and in the replay boxes. The speed number is the
  absolute speed, the cell the per cent (Move! Move! Move!) or the addition. The card has a launcher option for the key.
- Stand: unitstats/stand/session_v12.sh + unitstats_v12.scar (`/mnt/dow2bench/dev/unitstats12_1129`), screenshots
  /var/www/media/dow2_shots/unitstats/v12/raw/a.
