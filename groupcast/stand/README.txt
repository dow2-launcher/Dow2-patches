Stand 1 test of GroupCast (24.12.2026), Elite 3.2.1 skirmish, files copied to /mnt/dow2bench/dev/groupcast_1224:
  DLL=<GroupCast.dll> [EXTRA=JumpRetry.dll] bash stand_lock.sh groupcast-test bash session.sh <name>
gc.scar spawns the squads, selects them phase by phase and logs how far each moved and its energy; drive.sh presses the first
ability button (Q, grid keys) and clicks the ground, so the order comes from the HUD. Phase 1 is played with Enabled=0.
Results: Enabled=0 - the hero teleports 29 m, both Warp Spider squads stay (0 m, energy 100). Enabled=1 - hero 30 m, squads
37 m, energy spent by all; a squad that is not selected stays; the hero alone or the squads alone work as before. Fleet of
Foot from the Farseer: the rangers run; guardians without the Battle equipment upgrade are refused by the game itself.
