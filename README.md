# Sillage

An original space exploration game for Linux handhelds. Fly, trade, fight, jump between generated star systems, land on planets, scan their wildlife on foot and follow five echoes left by a lost cartographer.

The whole game fits in about 1 MB: worlds, ships, creatures, plants and sounds are all generated, so there are no image or audio files. It has two graphics styles, switchable at any time.

**Neon wireframe**

![Neon style: title screen, flight over a planet, combat and star map](docs/images/neon.png)

**Voxel**

![Voxel style: title screen, forest planet, pilot on foot and space station](docs/images/voxel.png)

## Install

Download `sillage.zip` from the Releases page.

| System | What to do |
|--|--|
| Any firmware with PortMaster | Copy `sillage.zip` to PortMaster's `autoinstall` folder without unzipping it, then open PortMaster. On muOS the folder is `MUOS/PortMaster/autoinstall`. |
| muOS, by hand | Unzip `sillage-muos-sdcard.zip` at the root of the SD card and accept merging folders. |
| Linux PC | Build it, see below. |

PortMaster must be installed. The package holds binaries for `aarch64`, `armhf` and `x86_64`, and needs glibc 2.17 or later plus a GPU with OpenGL ES 2.

### Tested so far

The automated tests run a full playthrough on a PC and start each packaged binary in a container of its architecture. **Reports from real devices are welcome**: please open an issue with your device, firmware and resolution, and attach `log.txt` from the `sillage` folder if something is wrong.

The picture is 3:2 (720x480) and is scaled with black bars on other screens. At 480x320 small text is hard to read.

## Controls

On first start the game asks for each button by its printed label, so the layout is right on every device. You can redo it in the settings.

| Button | In flight | On foot |
|--|--|--|
| Left stick / D-pad | Aim | Walk |
| Right stick | Throttle and roll | Look |
| L1 / R1 | Throttle down / up | |
| L2 (hold) | Align with target | |
| R2 | Cruise | Run |
| A | Fire | Harvest beam |
| B | Boost | Jetpack |
| X | Dock, land | Scan (hold), board, search |
| Y | Next target | |
| Select | Star map | Star map |
| Start | Menu | Menu |

On foot with a single stick, the D-pad looks around. Without sticks, the D-pad walks and turns, L1 / R1 sidestep, and L2 + up / down looks up and down.

## Languages

French and English are included. To add one, copy `lang-en.txt` as `lang-xx.txt`, translate it and restart the game. See [docs/TRANSLATING.md](docs/TRANSLATING.md).

## Build

On Debian or Ubuntu:

```sh
sudo apt install g++ make libsdl2-dev libgles-dev libegl-dev
make run
```

On a PC keyboard: arrows aim, WASD (ZQSD on AZERTY) for throttle and roll, Space fires, Shift boosts, E acts, T changes target, G aligns, F cruises, M opens the map, Escape the menu.

| Command | Result |
|--|--|
| `make test` | Scripted playthrough in both languages, with memory checks |
| `make package` | The three handheld binaries and the PortMaster package, in `dist/` (needs `pip install ziglang==0.13.0`) |
| `make lint` | Script and workflow checks |

GitHub Actions runs all of this on every push. Pushing a tag that matches `VERSION`, such as `v0.5.0`, publishes a release.

## Source layout

| File | Role |
|--|--|
| `src/core.h` | Maths and procedural generation, no input or output |
| `src/render.h` | Neon renderer, font, glow and CRT passes |
| `src/vox.h` | Voxel renderer |
| `src/game.h` | Rules, state and saved games |
| `src/draw.h` | Scenes, dashboards and menus |
| `src/lang.h` | Translations |
| `src/main.cpp` | SDL2: window, gamepad, sound, main loop |
| `port/sillage/` | PortMaster files |
| `tests/playthrough.h` | Scripted playthrough |

The game is a single translation unit: `main.cpp` includes the headers in the order above.

## License

MIT, see [LICENSE](LICENSE). Release binaries also contain LLVM's libc++, under the Apache 2.0 license with LLVM exceptions.

Sillage was written with the help of an AI assistant (Claude).
