Tests of UpkeepFix 1 (24.12.2026), Elite 3.2.1. Stand files: /mnt/dow2bench/dev/upkeep_1224.
1. test_tax.c (native): 106000 shuffles of an army give the same bits; losing a model never raises the upkeep.
2. Stand 1 (session.sh through stand_lock.sh, the -DUF_RESEARCH build): uf.scar spawns armies in different orders and measures the
   real income of 20 s of game time (income with nothing taxed: 264 req/min). 6 pop of starting guardsmen are in every army.
     army (order)                               pop   off     on
     5 guardsmen squads, then the Baneblade     57    191.3   191.3
     2 squads, the Baneblade, 3 squads          57    160.7   191.3
     scouts, tacticals, terminators; scouts lost 42   225.7   229.0
     the librarian first, 5 squads (41 / 40 pop)      236.0   225.7   (he is the dearest: now taxed)
3. fb.sh: a real replay in fastbench (CRC of every tick): two runs with the add-on are the same on every tick; without it the run
   is the replay; with it the run leaves the replay when somebody first pays another upkeep.
