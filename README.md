# kra
This filter opens the drawings of Krita (.kra) and OpenRaster (.ora) and outputs the picture of all their layers together, which is a PNG file, for its decoder. Of Sketch and Procreate files, it gives the preview.

## What it does

These files are ZIP archives of layers. Krita and the programs that write OpenRaster
also save the picture that the layers make: the filter hands it over, unchanged, and
decodes nothing itself.

```html
<img is="universal-img_1" src="drawing.kra" using="mm_solver_minimal_1.0.10" with="kra_1;libpng_1">
```

| Files | Picture | Its size |
|---|---|---|
| `.kra`, `.ora` | `mergedimage.png` | that of the drawing |
| `.kra` without it, `.ora` without it | `preview.png`, `Thumbnails/thumbnail.png` | reduced |
| `.sketch` | `previews/preview.png` | reduced |
| `.procreate` | `QuickLook/Thumbnail.png` | reduced |

It does not put the layers together, and does not read files protected by a password.

## Verification

- the picture extracted is the one that was put in the archive, pixel for pixel;
- six drawings of the Krita project were read, one with an animation, one in high
  dynamic range; two of them only have a preview;
- 360,000 damaged files under the address and undefined behaviour sanitizers: no fault.

No `.sketch` or `.procreate` file was tried: where their preview is comes from the
descriptions of these formats.

## Requirements

[CMake](https://cmake.org/) is used as a build system. To install it, follow
[Debian build instructions](developing_in_debian.md).

[Emscripten SDK](https://emscripten.org/) is required for building
WebAssembly artifacts. To install it, follow the
[Download and Install](https://emscripten.org/docs/getting_started/downloads.html)
guide:

```bash
cd $OPT

# Get the emsdk repo.
git clone https://github.com/emscripten-core/emsdk.git

# Enter that directory.
cd emsdk

# Download and install the latest SDK tools.
./emsdk install latest

# Make the "latest" SDK "active" for the current user. (writes ~/.emscripten file)
./emsdk activate latest
```

## Building the accessor

```bash
# Setup EMSDK and other environment variables. In practice EMSDK is set to be
# $OPT/emsdk.
source $OPT/emsdk/emsdk_env.sh

# Assuming you are in the root level of the cloned repo :
emcmake cmake .
emmake make
```

Once built, you can use and distribute kra_1.wasm with your universal tags.

## Documentation

For more details, please visit our documentation at https://bevara.com/documentation/develop/.
