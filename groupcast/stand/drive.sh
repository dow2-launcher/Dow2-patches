#!/bin/bash
# drive.sh <log dir> <phases played with the add-on off> - waits for each "GC GO n", then the hotkey (+ a click for the teleport)
. /mnt/dow2bench/stand/env1.sh; export DISPLAY=:99; E="$GAMEDIR/Elite_DLLs"; OFF=${2:-0}; A=/mnt/dow2bench/dev/capq_1105/act.sh
set_on() { printf '[GroupCast]\r\nEnabled=%s\r\nVerbose=1\r\n' $1 > "$E/GroupCast.ini"; }
for n in 1 2 3 4 5 6; do
  for i in $(seq 1 1500); do grep -q "GC GO $n " "$E/EliteAI.log" 2>/dev/null && break; sleep 0.2; done
  grep -q "GC GO $n " "$E/EliteAI.log" || { echo "no phase $n"; break; }
  [ $n -le $OFF ] && set_on 0 || set_on 1
  sleep 0.8; xdotool mousemove 640 400; sleep 0.3
  bash $A shot gc_$n >/dev/null
  if [ $n -le 5 ]; then xdotool key q; sleep 0.5; xdotool click 1; else xdotool key q; fi   # Q = the first button (grid keys)
  sleep 1; bash $A shot gc_${n}b >/dev/null; echo "phase $n driven"
done
sleep 1
