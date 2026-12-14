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
#include <math.h>
#include "vescbms.h"

/* Same format as buffer_append_float32_auto() in the VESC firmware:
   sign, 8 bit exponent, 23 bit mantissa, big endian */
void VescBms::PutFloat32Auto(uint8_t* b, int& i, float number)
{
   if (fabsf(number) < 1.5e-38f)
      number = 0;

   int e = 0;
   float sig = frexpf(number, &e);
   float sigAbs = fabsf(sig);
   uint32_t sigI = 0;

   if (sigAbs >= 0.5f)
   {
      sigI = (uint32_t)((sigAbs - 0.5f) * 2.0f * 8388608.0f);
      e += 126;
   }

   uint32_t res = ((e & 0xFF) << 23) | (sigI & 0x7FFFFF);
   if (sig < 0)
      res |= 1U << 31;

   b[i++] = res >> 24;
   b[i++] = res >> 16;
   b[i++] = res >> 8;
   b[i++] = res;
}

void VescBms::PutFloat16(uint8_t* b, int& i, float value, float scale)
{
   float scaled = value * scale;
   int16_t s = (int16_t)(scaled < 0 ? scaled - 0.5f : scaled + 0.5f);
   b[i++] = s >> 8;
   b[i++] = s & 0xFF;
}
