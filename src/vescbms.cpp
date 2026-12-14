/*
 * This file is part of the FlyingAdcBms project.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */
#include <string.h>
#include "params.h"
#include "vescbms.h"

#define PKT_V_TOT     38
#define PKT_I         39
#define PKT_AH_WH     40
#define PKT_V_CELL    41
#define PKT_TEMPS     43
#define PKT_STAT      45
#define MAX_CELLS     16

static CanHardware* can;

static void Tx(uint8_t pkt, const uint8_t* b, int len)
{
   uint32_t data[2] = { 0, 0 };
   memcpy(data, b, len);
   //The id is always >= 0x800 so it goes out as extended id
   can->Send(((uint32_t)pkt << 8) | Param::GetInt(Param::vescid), data, len);
}

void VescBms::Init(CanHardware* hw)
{
   can = hw;
}

void VescBms::Send()
{
   if (0 == can || !Param::GetBool(Param::vescen))
      return;

   uint8_t b[8];
   int i;
   float vtot = Param::GetFloat(Param::utotal) / 1000;
   //VESC counts current drawn from the battery as positive, we count charging as positive
   float idc = -Param::GetFloat(Param::idc);
   float ah = (Param::GetFloat(Param::chargein) - Param::GetFloat(Param::chargeout)) / 3600;
   int cells = Param::GetInt(Param::numchan);

   if (cells > MAX_CELLS) cells = MAX_CELLS;

   i = 0;
   PutFloat32Auto(b, i, vtot); //pack voltage
   PutFloat32Auto(b, i, vtot); //charge port voltage, same node
   Tx(PKT_V_TOT, b, i);

   i = 0;
   PutFloat32Auto(b, i, idc);
   PutFloat32Auto(b, i, idc);
   Tx(PKT_I, b, i);

   i = 0;
   PutFloat32Auto(b, i, ah);
   PutFloat32Auto(b, i, ah * vtot); //approximation
   Tx(PKT_AH_WH, b, i);

   for (int c = 0; c < cells; c += 2)
   {
      i = 0;
      b[i++] = c;
      b[i++] = cells;
      PutFloat16(b, i, Param::GetFloat((Param::PARAM_NUM)(Param::u0 + c)) / 1000, 1e3f);
      if (c + 1 < cells)
         PutFloat16(b, i, Param::GetFloat((Param::PARAM_NUM)(Param::u0 + c + 1)) / 1000, 1e3f);
      Tx(PKT_V_CELL, b, i);
   }

   //We only know min and max temperature
   i = 0;
   b[i++] = 0;
   b[i++] = 2;
   PutFloat16(b, i, Param::GetFloat(Param::tempmin), 1e2f);
   PutFloat16(b, i, Param::GetFloat(Param::tempmax), 1e2f);
   Tx(PKT_TEMPS, b, i);

   bool balancing = false;
   for (int c = 0; c < cells; c++)
      balancing |= Param::GetInt((Param::PARAM_NUM)(Param::u0cmd + c)) != 0;

   bool charging = -idc > Param::GetFloat(Param::idlethresh);
   bool chargeAllowed = Param::GetFloat(Param::chargelim) > 0;
   float soc = Param::GetFloat(Param::soc) * 2.55f;
   float soh = Param::GetFloat(Param::soh) * 2.55f;

   i = 0;
   PutFloat16(b, i, Param::GetFloat(Param::umin) / 1000, 1e3f);
   PutFloat16(b, i, Param::GetFloat(Param::umax) / 1000, 1e3f);
   b[i++] = soc < 0 ? 0 : soc > 255 ? 255 : (uint8_t)soc;
   b[i++] = soh < 0 ? 0 : soh > 255 ? 255 : (uint8_t)soh;
   b[i++] = (int8_t)Param::GetInt(Param::tempmax);
   b[i++] = charging | (balancing << 1) | (chargeAllowed << 2); //data version 0
   Tx(PKT_STAT, b, i);
}
