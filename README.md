# SpaghettiKart4PS3

**Track Probe 0.2** is a native PS3 waypoint viewer. It displays the Harbour path and can scan your own `mk64.o2r` for additional binary paths. Racing, kart physics, game menus, audio and multiplayer are not implemented.

![Harbour route in the host test](preview.png)

## Hardware test

1. Enable HEN and install the locally built PKG through Package Manager. Title ID is `SPKT00001`. Harbour should display without a USB drive.
2. To test more courses, generate `mk64.o2r` with the [desktop project](https://github.com/HarbourMasters/SpaghettiKart) and your supported US copy. Place it at the root of a FAT32 USB drive and press Cross. The viewer checks its own USRDIR first, then USB000 through USB007. It reads in place. Leave the drive connected while scanning.
3. Use Left and Right to select paths, Up to toggle tilt, Square to toggle the vertex cloud, Triangle to mirror, Start to pause the moving marker and Circle to exit. The marker illustrates waypoint order. It does not simulate a kart.
4. Report the last lines of `/dev_hdd0/game/SPKT00001/USRDIR/boot.log` if startup fails. Include your firmware, display mode and HEN version. Keep disc images, ROMs, O2R files and generated packages private.

The repository tracks source and a pointer to the upstream project. It does not distribute the retail game data. The build packs the upstream engine assets into a local ZIP-format spaghetti.o2r. Its compatibility with the full runtime is unverified.

## Build

On Linux use Git, GCC, Python 3.10+, Bash, and host libzip development files (libzip-dev). Fetch the immediate submodule only for this test. In a standalone source ZIP, set UPSTREAM to the extracted SpaghettiKart source directory instead.

```bash
git clone https://github.com/ChuckieBon3s/SpaghettiKart4PS3.git
cd SpaghettiKart4PS3
git submodule update --init upstream
bash build.sh test
export PS3DEV=/usr/local/ps3dev
export PSL1GHT="$PS3DEV"
bash build.sh
```

The PS3 build uses [ps3dev](https://github.com/ps3dev/ps3dev), [PSL1GHT](https://github.com/ps3dev/PSL1GHT), zlib and libzip in portlibs/ppu, and the pkg, sfo, sprxlinker and make_self_npdrm tools. It extracts the package again and verifies the payload. CI only runs the host checks.

## What runs

The build extracts two unmodified C functions from the pinned upstream code, process_path_data and is_path_point_in_range. It uses the first to handle the end sentinel and mirror coordinates, and the second to highlight a moving interval. A small reader handles the bundled Harbour XML and selected version-zero PATS binary records in ZIP-backed game archives. It infers byte order from the type field. The limits are 256 paths and 2,000 points per path. Some archives may have other layouts, names or compression methods. Version 0.2 decodes both 14-byte CVTX and 16-byte OVTX records and displays vertices as a point cloud, up to 200,000 points. SCTN counts are header matches only. The optional local KART_COURSES variable points to a private subset archive used only if the external archive is absent. Keep any such PKG private.

Local tests covered 458 Harbour points, synthetic big- and little-endian paths, a truncated record, selection and mirroring. A private US archive test loaded 42 racing paths and 16 section headers. The 5,373 course vertex groups matched an independent decode. The test did not validate gameplay, sound or display list rendering. RPCS3 and console tests remain outstanding.

## Platform references and next steps

| Component | Reference and intended use |
| --- | --- |
| [SpaghettiKart](https://github.com/HarbourMasters/SpaghettiKart/tree/ce0f9358f0505bbdeb76b1aff7a25556cda3fdef) | Pinned game source and Harbour engine assets. The full target selects F3DEX. |
| [libultraship](https://github.com/Kenix3/libultraship/tree/60c9bb713ed0850da66559fc17c556d03da649cd) | Pinned runtime for resource loading and Fast3D. |
| [Torch](https://github.com/HarbourMasters/Torch/tree/2d474ddb8da8b213fbdbb49d0273ce31fa955f35) | Desktop extraction and asset packaging reference. |
| [Ship of Gadeguion](https://github.com/Gadega/ship-of-gadeguion/tree/b7d9fbd950c05d389200d021ac8804f83586ebde) | Reference for RSX, audio and endian-aware resource loading. |
| [2Ship PS3](https://github.com/theheroGAC/2ship2harkinian/tree/d7af11c559c5f78569cb0d863535a7bfb6ecc3e7) | Reference for PowerPC flags and threading. Its libultraship revision begins 7f9b86a, different from SpaghettiKart. |
| [O2R4PS3](https://github.com/ChuckieBon3s/O2R4PS3) | Source of the adapted framebuffer, pad interface and text drawing. See O2R-NOTICE.txt and FONT.txt. |

For full port work, initialize the upstream submodules recursively. The original CMake build stops without libultraship/cmake/cvars.cmake. The next milestones are decoding track sections, validating F3DEX display lists against the RSX backend, then testing one race before tackling sound and split screen. This viewer uses CPU drawing and RSX scanout. It does not link the full game or either Zelda port.

## Private extraction on Linux

The PC extractor workflow compiles the upstream Torch tool only. No ROM is used in CI. For the pinned US source, run the standalone tool locally from the upstream checkout. Keep the paths outside the Git working tree when storing private outputs.

```bash
cd upstream
/path/to/torch o2r /path/to/your.z64 --additional-files meta/mods.toml
```

The local US test produced 32,447 entries. Torch reported 17 failed packed display-list exports. Each was the last entry of its YAML file and began at the packed end marker (0xFF). Archive integrity and waypoint tests passed, but full runtime compatibility is unverified.
