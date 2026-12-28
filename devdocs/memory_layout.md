# Memory layout

## Console RAM

|  From  |   To   | Description |
| ------ | ------ | ----------- |
| 0x0000 | 0x003F | IRQ vectors |
| 0x0040 | 0x1B7F | C data/BSS |
| ...... | 0x1B80 | C stack |
| 0x1B80 | 0x1FF7 | Screen #2 |
| 0x1FF8 | 0x1FFF | C data/BSS |
| 0x2000 | 0x3FFF | Tiles |
| 0x3800 | 0x3FFF | Screen 1 in WSC mode only |
| 0x4000 | 0xBFFF | WSC Tiles |
| 0xC000 | 0xFDFF | WSC-only C data/BSS (sector buffers/caches) |
| 0xFE00 | 0xFFFF | WSC palettes |

* The .WAV player engine uses `0x0014-0x001F` for state variables (IRQ 5-7).

## Cartridge PSRAM

* `asset_heap` is used to allocate banks of PSRAM from the top downwards
  for large, always required data (fonts, theme/wallpaper information).

## Cartridge SRAM

* File selector
  * Banks 1 .. 6 inclusive store file entries
    * Bank 6 0xF410 .. 0xFFF7 stores file selector indexes
    * Bank 6 0xFFFE stores file selector result count
