# PORXO

![PORXO: the porch, a busted guitar with the band, the tape recording, the chorus](docs/img/porxo.png)

**Country and trashed Americana for the M-VAVE FM-1.** *Porxo* is Catalan for porch.

Fifteen instruments with something wrong with them, a band that follows your chords, and a tape that gets more worn
out with every layer. It is made so that anybody can come up with a little country song in a couple of minutes.

- **One finger plays like a person.** A key is a sloppy strum, a pedal steel bend, a banjo roll or a whole choir that
  can't quite come in together. SEL turns the gestures off when you'd rather do it yourself.
- **A band.** Twelve chord wheels, each with a verse and a chorus, played by one of three line-ups: dirty guitar and
  pedal steel, picked banjo and a choir that answers your last note, or acoustic and bass. They play an ending, too.
- **Twelve grooves:** lo-fi, train brushes, waltz, boom-chicka, two-step, shuffle, bluegrass, 6/8 and more.
- **Easy keys:** every key lands in the song's key.
- **Four layers of tape** for the verse and four for the chorus. It records what you play, not audio.
- **Ten starting points** that set everything up at once.

The screen starts in Catalan. **Hold EDIT for a second to switch to English**, then press SAVE to keep it.

## Your first song

1. Hold **FX** and turn **PRESETS**: pick a starting point.
2. **PLAY**, and play over it.
3. **SEQ** goes to the chorus, and back.
4. **REC** records a layer. It waits for the wheel to come round and closes by itself.
5. **PLAY** once more: the band plays the ending.

Everything else is in [the manual](docs/MANUAL.md).

## Install

Download the `.fwsc` from [the latest release](https://github.com/eduvila87/porxo/releases) and install it with
[M-Flasher](https://github.com/jvitkauskas/m-flasher) or The Firmware Hub. **Make a full backup first.** PORXO fills
nearly the whole flash: it replaces the firmware you have and what it had saved.

This is a beta, played on one FM-1 so far. Hold **HOME** while a song plays to see how hard the chip is working. If you
find something wrong, open an issue with that number.

## Build

    git clone --recurse-submodules https://github.com/eduvila87/porxo
    cd porxo
    base/tools/setup_toolchain.sh --only jieli,ac79-sdk
    ./build.sh                 # app/build/porxo.fwsc
    tests/run_tests.sh         # the engine, the tape and the whole app in the simulator

## Thanks

To Charles Vestal for [fm1-base](https://github.com/charlesvestal/fm1-base), and to everyone who recorded an instrument
and gave it away: they are all in [CREDITS.md](CREDITS.md). The sound was made after a lot of listening to MJ Lenderman
and Lambchop, who have nothing to do with it.

PORXO is by Edu Vila, under the [MPL-2.0](LICENSE).
