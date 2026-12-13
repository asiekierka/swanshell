---
title: 'Configuration'
weight: 10
---

You can use the settings view to configure many aspects of swanshell's functionality.

Settings configured here are stored in `/NILESWAN/CONFIG.INI`.

## Interface

This section contains configuration options regarding how the user interface is displayed.

- **Display orientation** - Configures the orientation used by the user interface. By default, Auto tries to detect the way in which the user is holding the console. [Auto, Horizontal, Vertical]

![The vertical display orientation mode.](/swanshell/img/vertical.png)

- **Theme** - Configure the look and feel of the user interface. Explained in detail in the [Theming](theming/) section.
- **Text reader font** - Selects the font used when reading text files. [Small, Large]

### File browser

- **View** - Selects the method of listing files in the file browser. [Large list, Small list]

2![Small list (top), Large list (bottom).](/swanshell/img/small_large_font.png)

- **File order** - Selects the order in which files should be listed in the file browser. [Filesystem, Name ↑, Name ↓, Date ↑, Date ↓, Size ↑, Size ↓]
- **Initial path** - Choose the path opened on file browser start. [Last directory, Storage root]
- **Scroll long file names** - Enable automatically scrolling long names, such as file names, in the list view. [Yes, No]
- **Show save files** - Shows or hides files used for save data (.ram, .flash, .eeprom, .rtc). [Yes, No]
- **Show hidden files** - Shows or hides files with the "hidden" attribute. [Yes, No]
- **Hide icons** - Shows or hides icons to the left of the file in the list view. [Yes, No]

## Controls

This section contains configuration options regarding how user input is processed.

- **Repeat delay** - The delay between the press of a button and its first repeat. [120 ms - 490 ms]
- **Repeat rate** - The rate of subsequent button press repeats. [70 ms - 480 ms]

## System

This section contains configuration options regarding the cartridge's operation.

- **Verify written save data** - If enabled, verifies save data when copying it from the cartridge to the storage card. Allows detecting storage card damage.
- **RTC date and time** - Configure the onboard real time clock's date and time. 

![The RTC date picker.](/swanshell/img/rtc_date_picker.png)

- **Advanced**
  - **Force fast SRAM** - On Color models, this option disables default SRAM and I/O wait states before launching the game. This can reduce slowdowns in certain programs, but may also hurt compatibility or invalidate speedruns.
  - **MCU communication speed** - Set the frequency used for communicating with the cartridge MCU. This is primarily used for USB file transfers. [Low: 384 KHz, Medium: 6 MHz (384 KHz on non-Color consoles), High: 24 MHz]
  - **BIOS variant for .fx loader** - The BIOS variant used by .fx programs. For serial communication, Native uses the USB port, Compatible uses the console EXT port. This is explained in detail in the [WW support](../../witch/image) section.
  - **Force monochrome UI** - Forces displaying the monochrome UI on color consoles. Useful for testing themes and UI code changes. [Yes, No]
  - **Factory reset** - Reset all configuration options to stock values, then restart the system.

## System information

This section contains tools for displaying information about the cartridge itself, as well as the running version of swanshell.

## Language

Select the interface language from one of the supported languages. The user is asked for their preferred language automatically when swanshell is first launched, as well as after a factory reset.
