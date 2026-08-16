# AstroImageViewer

A lightweight desktop viewer for astronomical images in **FITS** (`.fits`,
`.fit`, `.fts`) and **XISF** (`.xisf`) format, written in C++17 with Qt6.

## Features

- Open FITS files (any bit depth: 8/16/32-bit integer, 32/64-bit float,
  mono or RGB cube) via [cfitsio](https://heasarc.gsfc.nasa.gov/fitsio/).
- Open XISF files (UInt8/16/32, Float32/64, mono or RGB) via a built-in
  parser — no external XISF library required.
- Pan & zoom image view (mouse wheel to zoom, drag to pan, fit-to-window /
  actual-size shortcuts).
- Non-destructive display adjustments:
  - Auto Stretch (midtones transfer function, tuned for typical
    astrophotography backgrounds), plus Linear, Logarithmic, Square Root
    and Asinh stretch modes.
  - Black point / white point, gamma, brightness, contrast, invert.
  - Live histogram with black/white point markers.
- Header / metadata viewer: FITS header cards (keyword, value, comment)
  or XISF `FITSKeyword` / `Property` metadata, with a search filter.
- Status bar shows image dimensions, bit depth, live cursor pixel
  coordinates and value(s), and current zoom level.

## Installing (Ubuntu/Debian, prebuilt .deb)

Grab the `.deb` from the [Releases](https://github.com/mtodman/AstroImageViewer/releases)
page (or build one yourself — see below) and install it:

```
sudo apt install ./astroimageviewer_1.0.0_amd64.deb
```

This pulls in the required Qt6 and cfitsio runtime libraries automatically
and adds AstroImageViewer to your applications menu. To remove it later:

```
sudo apt remove astroimageviewer
```

## Building from source

### Dependencies (Ubuntu/Debian)

```
sudo apt install build-essential cmake qt6-base-dev libcfitsio-dev
```

Optional, for compressed XISF support (`zlib` / `zlib+sh` codecs):

```
sudo apt install zlib1g-dev
```

If zlib isn't installed, the app still builds and runs fine — it will
simply show a clear error message if you open a zlib-compressed XISF file
without rebuilding after installing `zlib1g-dev`.

### Build

```
cd AstroImageViewer
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . -j$(nproc)
```

The binary is produced at `build/AstroImageViewer`.

### Run

```
./build/AstroImageViewer                 # then use File > Open
./build/AstroImageViewer path/to/image.fits
```

### Building a .deb package

From the `build` directory (after configuring with CMake as above):

```
cpack -G DEB
```

This produces `astroimageviewer_<version>_amd64.deb` in the `build`
directory, with runtime dependencies (Qt6, cfitsio) detected automatically
via `dpkg-shlibdeps`.

## Format notes / known limitations

- **FITS**: multi-HDU files are supported — the first HDU containing image
  data is displayed. Header cards from that HDU are shown in the metadata
  panel.
- **XISF**: supports `attachment` and `inline` (base64) pixel data
  locations. Compression is supported for the `zlib` and `zlib+sh` codecs
  only (when built with zlib) — `lz4`, `lz4hc` and `zstd` codecs are not
  implemented and will show a clear "unsupported codec" error rather than
  failing silently. Checksums are parsed but not verified. Embedded
  thumbnails are ignored (only the main image is loaded).
- Images are displayed with row 0 at the bottom, matching the FITS/XISF
  pixel storage convention (standard for astronomical image viewers).

## Project layout

```
src/
  main.cpp            Application entry point
  MainWindow.*         Main window: menus, toolbar, docks, status bar
  ImageData.*           Format-agnostic in-memory image + header representation
  FitsReader.*          FITS loader (cfitsio)
  XisfReader.*           XISF loader (custom XML + binary parser)
  ImageProcessor.*       Stretch/statistics/rendering pipeline
  ImageView.*            Pan/zoom image display widget (QGraphicsView)
  AdjustPanel.*           Stretch/brightness/contrast controls dock
  HeaderPanel.*           Header/metadata table dock
  HistogramWidget.*       Histogram display widget
resources/
  astroimageviewer.desktop  Desktop entry (app menu integration)
  icons/                    App icon at multiple resolutions
  app.qrc                   Qt resource file embedding the window icon
```

## License

[MIT](LICENSE)
