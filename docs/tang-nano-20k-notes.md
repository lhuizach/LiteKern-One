# Sipeed Tang Nano 20K: what the official pages say (checked 2026-12-04)
Pin numbers are NOT listed here: for milestone 5 they must be copied from Sipeed's schematic / official constraint files, never guessed.

## Facts from Sipeed's wiki (https://wiki.sipeed.com/hardware/en/tang/tang-nano-20k/nano-20k.html)
- FPGA: GW2AR-LV18QN88C8/I7. 20,736 LUT4, 15,552 flip-flops, 41,472 bits shadow SRAM, 828 Kbit block SRAM (46 blocks), 48 multipliers 18x18, 2 PLLs.
- SDRAM: 64 Mbit, 32-bit SDR (= 8 MB: matches the plan). Flash: 64 Mbit (holds the bitstream).
- 6 LEDs, 1 RGB LED (WS2812), 2 user keys (CNX Software also lists an "update" button), TF (microSD) slot, HDMI, 40-pin RGB LCD connector, audio amp.
- BL616 onboard debugger: JTAG programming, USB-to-UART (serial over the USB-C port), USB-to-SPI. 27 MHz crystal.
- Not stated on the wiki page: price, box contents, pin table text.

## Price and box (not official-wiki facts)
- Hackster (2023): $25.64 plus shipping at Sipeed's official AliExpress store (list price $26.99). CNX Software (2023): "$25 and up" on AliExpress. A reseller page (desertcart UK) lists 31.61 GBP with "Tang Nano 20K x1 + pin headers x2 + Type-C cable x1", headers NOT soldered. Prices today were not verified.

## Software (Sipeed wiki, install-the-ide page)
- Gowin IDE "Education Edition": free, no license, fewer devices. "Standard Edition": needs a license (Sipeed also lists a float license server). Windows: install with all components and the two drivers; Sipeed recommends its own programmer tool on Windows because the one bundled with the IDE may not work with the USB-JTAG.
