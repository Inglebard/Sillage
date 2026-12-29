# Translating Sillage

1. Copy `lang/lang-en.txt` as `lang/lang-xx.txt`, where `xx` is the language code: `lang-es.txt`, `lang-de.txt`...
2. Set `LANGUAGE` to the name of the language, in that language.
3. Translate what follows each `=` sign.
4. Restart the game: the language shows up in Settings > Language.

You do not need to build anything. On a handheld, the files are in the `sillage` folder of your ports.

## Rules

- Leave the keys on the left of `=` as they are.
- Keep `{0}`, `{1}` and `{2}`. You may move them within the sentence.
- `\n` starts a new line in dialogues.
- Save the file as UTF-8.
- Upper or lower case does not matter: the game only shows capitals.

A missing line is shown in English. `log.txt` tells how many are left.

## Length

Texts that are too long shrink to fit, so short ones stay easier to read. `BAR.` texts should have at most 5 letters. `HUD.COMPASS` needs exactly 4: north, east, south, west.

## Alphabets

The font covers Latin letters with the accents of Western and Central European languages, Romanian and Turkish. An unknown letter is shown as `?`. New letters can be composed in `src/lang.h`.

To share a translation, open a pull request with your file in `lang/`.
