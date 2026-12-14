# Flying ADC BMS
This BMS senses up to 16 channels per board. Boards can be stacked to sense any number of cells. Each board has a current sensor input therefor the current sensor can be located where it is most convenient. In addition each board has two temperature sensor inputs.

For cell voltage sensing a single channel, high precision delta/sigma ADC is used in conjunction with a 16 channel multiplexer. Each cell is sensed with a differential input with an accuracy 0.5 mV. The ADC is paired with a full bridge connected to its 5V isolated power supply. This allows sending current into a low cell and also draining current from a high cell. Only small balancing currents are used over a long time thus omitting large power resistors.
Due to its architecture the cell inputs are somewhat tolerant to miswiring, i.e. a swapped cell lead or multiple cells across one input won't damage the circuitry and will instead be reported by software.

# Wiring
Each board has 17 inputs for cell taps labeled V0 to V16. The very first input of the first board is connected to B-, i.e. the negative pole of the most negative cell. V16 of the first board is connected to the positive pole of the 16th cell. The latter is also connected to V0 of the second board.
Not all channels of a board need to be used if it is more convenient

A common CAN bus and 12V supply is connected to each module. In addition each module has an enable input an output. The first enable input must be connected to 12V whenever you want the BMS to run. subsequent enable inputs are connected to the enable output of the previous module.

Further documentation can be found here: https://openinverter.org/wiki/16-cell_BMS

# OTA (over the air upgrade)
The firmware is linked to leave the 4 kb of flash unused. Those 4 kb are reserved for the bootloader
that you can find here: https://github.com/jsphuebner/stm32-CANBootloader/

When flashing your device for the first time you must first flash that bootloader. After that you can
use the ESP32 CAN module and its web interface to upload your actual application firmware.

The web interface is here: https://github.com/jsphuebner/esp32-web-interface/tree/can-backend

Binaries are here: https://github.com/jsphuebner/FlyingAdcBms/actions

# VESC BMS protocol
The master module can emit the BMS frames of the [VESC firmware](https://github.com/vedderb/bldc)
(`CAN_PACKET_BMS_V_TOT`, `_I`, `_AH_WH`, `_V_CELL`, `_TEMPS`, `_SOC_SOH_TEMP_STAT`) as extended CAN IDs
`(packet << 8) | vescid`. Set `vescid` to the BMS ID and `vescen` to 1, then set the BMS type to VESC on the VESC side.

Only cells and min/max temperatures of the master module are reported. The VESC-to-BMS commands are not supported.
If you only need current limiting, `tools/vesc_bms_canmap.sh` configures a static CAN map for the
`SOC_SOH_TEMP_STAT` frame via the esp32-web-interface instead (leave `vescen` at 0 then).

# Compiling
You will need the arm-none-eabi toolchain: https://developer.arm.com/open-source/gnu-toolchain/gnu-rm/downloads
On Ubuntu type

`sudo apt-get install git gcc-arm-none-eabi`

The only external depedencies are libopencm3 and libopeninv. You can download and build these dependencies by typing

`make get-deps`

Now you can compile stm32-<yourname> by typing

`make`

And upload it to your board using a JTAG/SWD adapter, the updater.py script or the esp8266 web interface.

# Editing
The repository provides a project file for Code::Blocks, a rather leightweight IDE for cpp code editing.
For building though, it just executes the above command. Its build system is not actually used.
Consequently you can use your favority IDE or editor for editing files.

# Adding classes or modules
As your firmware grows you probably want to add classes. To do so, put the header file in include/ and the 
source file in src/ . Then add your module to the object list in Makefile that starts in line 43 with .o
extension. So if your files are called "mymodule.cpp" and "mymodule.h" you add "mymodule.o" to the list.

When changing a header file the build system doesn't always detect this, so you have to "make clean" and
then make. This is especially important when editing the "*_prj.h" files.
