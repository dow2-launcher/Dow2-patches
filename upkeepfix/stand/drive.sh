#!/bin/bash
# drive.sh - phases 1-5 with the add-on off, 6-10 with it on (research build: UpkeepFix.ini Enabled)
. /mnt/dow2bench/stand/env1.sh; E="$GAMEDIR/Elite_DLLs"
w() { printf '[UpkeepFix]\r\nEnabled=%s\r\n' $1 > "$E/UpkeepFix.ini"; echo "enabled=$1"; }
w 0; for i in $(seq 1 1800); do grep -q "UF SWITCH" "$E/EliteAI.log" 2>/dev/null && break; [ -d "$E.bk_upkeepfix" ] || exit 0; sleep 0.2; done; w 1
