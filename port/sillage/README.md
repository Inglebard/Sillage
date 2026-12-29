## Notes

Sillage is an original open-source game. On first start it asks for each button by its printed label, then for a language. Both can be changed in the settings, along with the graphics style (neon or voxel). If the voxel style is slow on your device, use neon.

To add a language, copy `lang-en.txt` as `lang-xx.txt` in the `sillage` folder and translate it.

## Controls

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

## Compile

```shell
sudo apt install libsdl2-dev libgles-dev libegl-dev python3-pip binutils
pip install ziglang==0.13.0
make package
```
