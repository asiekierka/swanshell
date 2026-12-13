---
title: 'Theming'
weight: 15
---

swanshell supports tuning the visual look and feel using a theming system. This configuration is stored in `/NILESWAN/THEME.DAT` and can be copied from one cartridge or storage card to another.

You can use the **Reset colors** option to quickly reset the background and foreground color.

## Monochrome

This section configures the UI in *monochrome* mode, as displayed on the non-Color WS and PCv2 models. For testing, this mode can also be forced by using the relevant option in System -> Advanced.

- **Dark mode** [Dark, Light] - Use a dark background for the main area of the user interface.

![The file list with dark mode enabled.](/swanshell/img/dark_mode.png)

## Color

This section configures the UI in *monochrome* mode, as displayed on the color console models.

- **Background color** - Primary background color.
- **Dialog color** - Background color for dialogs, pop-ups, etc.
- **Foreground color** - Foreground color, used for text.

There's many colors which can be configured, so here's a hint sheet to help figure it out:

![Hint sheet.](/swanshell/img/theming_colors.png)

### Wallpapers

In addition, color console models support wallpapers. To set a wallpaper, create a .BMP file with the following specifications:

- 224x144 resolution (including for vertical mode - rotation is not yet supported),
- at most 16 colors (15 colors is recommended).

On Linux, one way to create a compatible image is to use [pngquant](https://pngquant.org/) and [magick](https://imagemagick.org) in the terminal:

```
$ pngquant --posterize 4 15 input_image.png
$ magick input_image-fs8.bmp output_image.bmp
```

You can also use any image editor which supports paletted images.

Once you have created this image, select the file in the file browser, press START, then select File -> Set as wallpaper:

![The "Set as wallpaper" pop-up menu option, highlighted.](/swanshell/img/set_as_wallpaper.png)

Separate wallpapers for horizontal and vertical display orientations are supported.

Furthermore, certain theme options are specific to wallpapers:

- **Selection transparency** - How transparent the selection solid color is in front of the wallpaper. [0% - Wallpaper fully visible, 100% - Selection color fully visible]

![Selection transparency enabled on a wallpaper.](/swanshell/img/selection_transparency.png)

### Title and status bars

The swanshell UI features two bars: the *title bar* (top) and the *status bar* (bottom). The color palette of each bar can be independently adjusted.

- **Style** - The fill style used by the background. [Solid color, Transparent, Gradient (Horizontal), Gradient (Vertical)]
- **Background color** - Primary background color.
- **Background color 2** - Secondary background color, used in gradients.
- **Foreground color** - Foreground color, used for text.
