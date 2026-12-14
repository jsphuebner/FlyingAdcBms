#!/bin/bash
# Configure static CAN TX mappings on a FlyingAdcBms master so that a VESC
# (BMS_TYPE_VESC) accepts it as a BMS. Uses the /canmap endpoint of the
# esp32-web-interface (can-backend branch).
#
# VESC frames are extended IDs: (CAN_PACKET_ID << 8) | BMS_ID, big endian.
# Only CAN_PACKET_BMS_SOC_SOH_TEMP_STAT (45) is mapped by default; it is the
# frame VESC uses for its BMS current limiting (cell min/max V, SoC, max temp).
#
# Alternative to the built-in VESC emitter (vescen=1): do not use both, they
# would send the same CAN ids.
#
# Usage: HOST=192.168.4.1 BMS_ID=32 CLEAR_FIRST=0 ./vesc_bms_canmap.sh
set -eu

HOST=${HOST:-192.168.4.1}
BMS_ID=${BMS_ID:-32}          # 0..255, low byte of the extended CAN id
CLEAR_FIRST=${CLEAR_FIRST:-0} # 1 = wipe ALL existing external CAN mappings first
SAVE=${SAVE:-1}               # 1 = store the map to flash at the end
MAP_BAL=${MAP_BAL:-0}         # 1 = also map CAN_PACKET_BMS_BAL (see note below)

# Unique parameter/value ids from include/param_prj.h
ID_NUMCHAN=4
ID_UMIN=2003
ID_UMAX=2004
ID_TEMPMAX=2077
ID_SOC=2071
ID_SOH=2086
ID_U0CMD=2022 # u0cmd..u15cmd are 2022..2037

PKT_BMS_SOC_SOH_TEMP_STAT=45
PKT_BMS_BAL=42

can_id() { echo $(( ($1 << 8) | BMS_ID )); }

# add_map <canid> <paramid> <bitpos> <length> <gain>
# length < 0 = big endian. For big endian fields "bitpos" is the bit number of
# the last bit of the field, i.e. 15 for a 16 bit value in bytes 0-1.
add_map() {
   local json
   json=$(printf '{"isrx":false,"id":%d,"paramid":%d,"position":%d,"length":%d,"gain":%s,"offset":0}' "$@")
   echo "map: $json"
   curl -fsS -G "http://$HOST/canmap" --data-urlencode "add=$json" -o /dev/null
}

if [ "$CLEAR_FIRST" = 1 ]; then
   curl -fsS -G "http://$HOST/canmap" --data-urlencode "clear=1" -o /dev/null
fi

# --- CAN_PACKET_BMS_SOC_SOH_TEMP_STAT (0x2D) ---------------------------------
# b0-b1 v_cell_min [mV]   (our umin is mV, VESC scale 1e3 on V -> gain 1)
# b2-b3 v_cell_max [mV]
# b4    SoC 0..255        (soc is %, *2.55)
# b5    SoH 0..255
# b6    t_cell_max [degC, int8]
# b7    status bits (not mappable statically, left 0 -> frame DLC is 7)
ID=$(can_id $PKT_BMS_SOC_SOH_TEMP_STAT)
add_map "$ID" $ID_UMIN    15 -16 1
add_map "$ID" $ID_UMAX    31 -16 1
add_map "$ID" $ID_SOC     32   8 2.55
add_map "$ID" $ID_SOH     40   8 2.55
add_map "$ID" $ID_TEMPMAX 48   8 1

# --- CAN_PACKET_BMS_BAL (0x2A), optional --------------------------------------
# b0 cell count, b1..b7 bitfield; cell n is bit n of a 56 bit big endian number,
# so cells 0-7 are bits 56-63 of the frame (byte 7), cells 8-15 are byte 6.
# Caveat: uNcmd is 0=None 1=Discharge 2=ChargePos 3=ChargeNeg and a 1 bit field
# keeps only bit 0, so ChargePos (2) shows up as "not balancing".
if [ "$MAP_BAL" = 1 ]; then
   ID=$(can_id $PKT_BMS_BAL)
   add_map "$ID" $ID_NUMCHAN 0 8 1
   for n in $(seq 0 15); do
      if [ $n -lt 8 ]; then pos=$((56 + n)); else pos=$((48 + n - 8)); fi
      add_map "$ID" $((ID_U0CMD + n)) $pos 1 1
   done
fi

if [ "$SAVE" = 1 ]; then
   curl -fsS -G "http://$HOST/cmd" --data-urlencode "cmd=save"; echo
fi

echo "Resulting map:"
curl -fsS "http://$HOST/canmap"; echo
