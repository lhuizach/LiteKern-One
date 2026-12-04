# FPGA board alternatives to the Tang Nano 20K (researched 2026-12-04, UK buyer; nothing bought)
Reason: Tang Nano 20K is hard to find and the person will not wait ~3 weeks.

| Board | Seller page seen | Price | Stock / delivery as shown | Memory | LEDs / USB serial |
|---|---|---|---|---|---|
| Digilent Cmod A7-35T (Artix-7 XC7A35T) | RS UK (https://uk.rs-online.com/web/p/fpga-development-tools/1346483) | 105.34 GBP inc VAT (87.78 ex) | "87 unit(s) ready to ship" (+5 elsewhere); free delivery over 60 GBP; no date shown | 512 KB SRAM (IS61WV5128BLL-10), 4 MB QSPI flash, 1,800 Kbit block RAM | 2 LEDs + 1 RGB; FT2232HQ USB-UART + USB-JTAG over micro-USB |
| Digilent Arty A7 | RS UK | price not shown | "Currently unavailable", RS removing it | 256 MB DDR3L (needs a DDR controller) | 4 LEDs + 4 RGB; USB-UART |
| Digilent Arty A7-100T (410-319-1) | RS UK | 295.57 GBP inc VAT | back order, "shipping from 08 February 2027" | 256 MB DDR3L | 4 LEDs + 4 RGB; USB-UART |
| Digilent Nexys A7-100T | RS UK | 350.27 GBP inc VAT | out of stock, ships from 08 Feb 2027 | 128 MiB DDR2 | 16 LEDs; USB-UART |
Not confirmed: Farnell UK and Mouser UK pages did not load; DigiKey UK page loaded without price/stock; Terasic DE10-Lite (64 MB SDRAM, no USB serial) UK stock not checked.
Tools: Vivado (AMD), free "ML Standard" tier. AMD lists Artix-7 as "All" in the basic tier; AMD is dropping Linux from the free tier from 2026.1 (Windows stays). Confirm the XC7A35T is in the free tier in the installer.

## Cheaper options checked later (2026-12-04, UK buyer; stale pages marked)
- Tang Nano 20K, eBay UK listing 375541963508: ~29.03 GBP + 12.22 GBP postage (import fees included) = ~41 GBP, from Shenzhen. Delivery shown (14-23 Dec) was computed for a US address, so unreliable for the UK. Box contents not shown.
- Tang Nano 9K, OnBuy: 27.98 GBP free delivery, China; page marked "expired" with June dates (stale). 8,640 LUT4, about 58 KB block RAM: tight.
- Tang Nano 20K, OnBuy: 92.23 GBP for TWO boards; stale dates.
- Alchitry Cu (iCE40 HX8K, 7,680 LEs, 8 LEDs, USB serial), Robosavvy UK: 44.50 GBP but "online ordering currently disabled"; only ~16 KB RAM on chip: KernEdit will not fit.
- iCESugar-Pro (ECP5 LFE5U-25F, 32 MB SDRAM), OnBuy: 64.44 GBP, China, stale dates.
- No UK-dispatched second-hand board found (eBay UK search did not load).
- Idea (estimate): a slim KernEdit (about 80 KB: 16 KB buffer, 2 files) should fit the Tang Nano 20K's ~103 KB block RAM; the 8 MB SDRAM is only needed for LiteKern later.
- Recommendation given: order the Tang Nano 20K from the cheapest seller showing a UK delivery date, and do milestone 6 (KernEdit on KernCore) in simulation while it ships.
