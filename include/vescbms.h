#ifndef VESCBMS_H
#define VESCBMS_H
#include <stdint.h>
#include "canhardware.h"

/** Emits the CAN_PACKET_BMS_* frames of the VESC firmware (extended id = (packet << 8) | bms id),
 *  so that a VESC can use this BMS for current limiting and display. */
class VescBms
{
   public:
      static void Init(CanHardware* hw);
      static void Send();

      //Big endian encoders, append at b[i] and advance i
      static void PutFloat32Auto(uint8_t* b, int& i, float number);
      static void PutFloat16(uint8_t* b, int& i, float value, float scale);
};

#endif // VESCBMS_H
