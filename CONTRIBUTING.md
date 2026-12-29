# Contributing

Bug reports, device reports, translations and code are welcome.

- **Device reports**: device, firmware and version, resolution, frame rate in both styles (Settings > Performance counter), and `log.txt`.
- **Translations**: see [docs/TRANSLATING.md](docs/TRANSLATING.md).
- **Code**: run `make format`, `make lint` and `make test` before opening a pull request.

Some rules that keep the game working everywhere:

- In `core.h`, never change the order of random calls: it would change every world and break saved games.
- No new library without a strong reason. SDL2 comes from the firmware.
- Stay within OpenGL ES 2.
- Every text shown to the player goes in `lang/lang-en.txt` and `lang/lang-fr.txt`.
- Keep the game original: no names, characters, art or sounds from other works.
