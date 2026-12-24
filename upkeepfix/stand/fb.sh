#!/bin/bash
# fb.sh <rec> <run name> <0|1: UpkeepFix on> [endtick] - a real replay in fastbench, CRC of every tick
FB=/mnt/dow2bench/dev/fastbench_1113; N=$2; E=$FB/run/$N/upper/Elite_DLLs; mkdir -p $E; DL=""
[ "$3" = 1 ] && { cp ${UFDLL:-/mnt/dow2bench/dev/dow2patches_upkeep_1224/build/UpkeepFix.dll} $E/UpkeepFix.dll; DL="UpkeepFix.dll"; }
export ELITEDLLS="$DL" GAME=elite; [ -n "$4" ] && export ENDTICK=$4
DISP=:$((470 + RANDOM % 25)) $FB/bin/play.sh $1 $N -H skip=Unique+Check,Parental+Control,Network -H fps=5 -H cut=vis,render,hud > $FB/run/$N/play.txt 2>&1
cp $E/UpkeepFix.log $FB/run/$N/ 2>/dev/null; python3 $FB/bin/reccmp.py $1 $FB/run/$N/crctrace.log > $FB/run/$N/cmp.txt 2>&1; echo "$N: $(tail -1 $FB/run/$N/play.txt) | $(head -1 $FB/run/$N/cmp.txt)"
