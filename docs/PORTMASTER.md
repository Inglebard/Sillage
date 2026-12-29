# Submitting to PortMaster

`make package`, or the `sillage-portmaster` artifact of GitHub Actions, creates `ports/sillage/`: the folder to copy into a fork of [PortMaster-New](https://github.com/PortsMaster/PortMaster-New).

Before opening a pull request there:

1. Read their [CONTRIBUTING.md](https://github.com/PortsMaster/PortMaster-New/blob/main/CONTRIBUTING.md).
2. Set your name in `porter`, in `port.json`. GitHub Actions fills in the repository owner.
3. Replace `screenshot.png` with a capture from a real device, 640x480 and at most 100 KB. The current one comes from a PC.
4. Test the zip in a thread of their Discord: AmberELEC, dArkOS, muOS, Knulli and ROCKNIX, at 640x480 at least.
5. In the pull request, say that the code was written with an AI assistant, and check that you can explain every line of `Sillage.sh`.

The binaries contain LLVM's libc++ so that they start on every firmware, whatever its C++ library. SDL2, the C library and the graphics driver always come from the firmware.
