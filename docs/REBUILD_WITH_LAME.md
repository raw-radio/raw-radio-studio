# Rebuilding / replacing the bundled LAME MP3 encoder

raw-radio-studio writes a 320 kbps CBR MP3 companion next to every mix export
(WAV stays the reference). The encoder is **LAME 3.100**, vendored under
`third_party/lame/` and shipped as a **separate shared library**:

* `libmp3lame.0.dylib` (macOS, inside `raw-radio-studio.app/Contents/Frameworks`)
* `libmp3lame.so.0` (Linux; `.deb`: `/usr/lib/raw-radio-studio/`, AppImage:
  `usr/lib/`)

License: `LAME-LGPL-2.0.txt` (LAME 3.100 is LGPL-2.0-or-later) and
`LGPL-2.1.txt` (`libmp3lame/gain_analysis.c/.h` are LGPL-2.1-or-later).
`LICENSES/LAME-LICENSE-NOTE.txt` is the upstream Q&A note. The full text set
travels in every artifact: the `.dmg` volume root (`LICENSES/`), the `.deb` and
AppImage under `/usr/share/doc/raw-radio-studio/LICENSES/`, next to this file.

The vendored source contains only the encoder: `libmp3lame/*.c`, `include/lame.h`
and a portable `config.h`. `mpglib/` (GPL decoder), `frontend/`, `i386/` and
`vector/*.c` are NOT vendored; `HAVE_MPGLIB` is not defined and
`mpglib_interface.c` compiles to an empty object. Verify:

```bash
nm -D --undefined-only libmp3lame.so.0 | grep mpg123_   # Linux: must print nothing
nm -gU libmp3lame.0.dylib | grep mpg123_                # macOS: must print nothing
```

## Rebuild from this repository's CMake

Requires `git submodule update --init` (JUCE/Tracktion/Signalsmith pins) as for
any normal build.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target raw_radio_lame --parallel
```

The target is `raw_radio_lame` (OUTPUT_NAME `mp3lame`, SONAME 0, PIC).
Encoding sample rate follows the WAV for 32 / 44.1 / 48 kHz; rates above
48 kHz are resampled by LAME to 48 kHz; rates below 32 kHz are rejected
(320 kbps requires MPEG-1).

* Linux: `build/libmp3lame.so.0` (symlink to `libmp3lame.so.0.0.0`).
* macOS: `build/libmp3lame.0.dylib` with install name
  `@rpath/libmp3lame.0.dylib` (SONAME file copied into the app bundle's
  `Contents/Frameworks` by the `raw_radio_studio` post-build step).

Then rebuild the app and test binaries (they link `raw_radio_lame` dynamically):

```bash
cmake --build build --parallel
```

## Replace the library in an installed build

### macOS (.app)

```bash
# 1. Build the new dylib (above) and copy the SONAME file into the bundle:
cp build/libmp3lame.0.dylib \
   /Applications/raw-radio-studio.app/Contents/Frameworks/libmp3lame.0.dylib

# 2. Verify the dynamic link (must show @rpath/libmp3lame.0.dylib, not a static embed):
otool -L /Applications/raw-radio-studio.app/Contents/MacOS/raw-radio-studio | grep libmp3lame
otool -L /Applications/raw-radio-studio.app/Contents/Frameworks/libmp3lame.0.dylib | head -3

# 3. Re-sign the bundle when a signature exists (unsigned builds skip this):
codesign --force --deep --sign - /Applications/raw-radio-studio.app
```

### Linux (.deb)

```bash
# 1. Build the new library, then replace the private copy:
sudo install -m 0755 build/libmp3lame.so.0 /usr/lib/raw-radio-studio/libmp3lame.so.0

# 2. Verify:
readelf -d /usr/bin/raw-radio-studio | grep NEEDED | grep libmp3lame
ldd /usr/bin/raw-radio-studio | grep libmp3lame
ldd /usr/bin/raw-radio-studio | grep -q "not found" && echo "missing dependency"
```

### Linux (AppImage)

```bash
# 1. Extract the AppImage:
./raw-radio-studio-<version>-x86_64.AppImage --appimage-extract

# 2. Replace the bundled library:
cp build/libmp3lame.so.0 squashfs-root/usr/lib/libmp3lame.so.0

# 3. Verify:
readelf -d squashfs-root/usr/bin/raw-radio-studio | grep NEEDED | grep libmp3lame
ldd squashfs-root/usr/bin/raw-radio-studio | grep libmp3lame

# 4. Repack (appimagetool or linuxdeploy --output appimage against squashfs-root).
```

## Packaged-artifact guard

`scripts/check-lame-bundle.sh` verifies the legal/packaging invariants on a
built artifact: the license texts exist, `NOTICE` names LAME/LGPL, the vendored
tree contains no mpglib/frontend/i386/vector `*.c`, `HAVE_MPGLIB` is not
defined, a `libmp3lame` library references no `mpg123_*` symbols, and a binary
links libmp3lame dynamically (`LC_LOAD_DYLIB @rpath/libmp3lame` on macOS or
`DT_NEEDED libmp3lame` on Linux). The `make-dmg.sh`, `make-deb.sh` and
`make-appimage.sh` scripts call it during packaging:

```bash
scripts/check-lame-bundle.sh --lib <libmp3lame path> --binary <raw-radio-studio>
```

## Modification and redistribution

If you modify the LAME sources under `third_party/lame/`, the LGPL requires you
to publish those modifications — ship them as a patch against upstream LAME
3.100 alongside the rebuilt library (record the patch in the release source
archive). The unmodified portable `config.h` in this repository is build
configuration, not an LAME source change.

Any code signing / notarisation performed on the application must be repeated
after replacing the dylib/so (a replaced Mach-O invalidates an existing
signature).
