# How the sounds were made

`app/samples.h` is generated. The scripts here cut, loop, tune and pack the recordings into 4-bit ADPCM. They are kept
for reference: they expect the libraries listed in `CREDITS.md` checked out in a folder called `smp`.

- `samples/bank*.py`, `samples/prep.py`: choose the notes, measure their pitch, find the loops
- `samples/pack.py`: writes `app/samples.h`
- `samples/art.py`, `samples/art_enc.py`: the porch on the splash screen, into `app/art.h`
- `calib.c`: levels every instrument, into `app/calib.h`
