# LAME 3.100

The MP3 encoder library from [LAME](https://lame.sourceforge.io/), taken unchanged from the 3.100
release:

- Download: <https://downloads.sourceforge.net/project/lame/lame/3.100/lame-3.100.tar.gz>
- SHA256: `ddfe36cab873794038ae2c1210557ad34857a4b6bdc515785d1da9e175b1da1e`

Only the parts bltrim builds are kept, in the release's layout:

| Here | From the release |
|---|---|
| `libmp3lame/*.c`, `libmp3lame/*.h` | `libmp3lame/` |
| `libmp3lame/vector/lame_intrin.h` | `libmp3lame/vector/` |
| `include/lame.h` | `include/` |
| `config.h` | `configMS.h`, LAME's config header for MSVC, renamed |
| `COPYING`, `LICENSE` | the release's root |

LAME is licensed under the GNU LGPL, version 2 or later; `COPYING` is the licence text and `LICENSE`
is LAME's note on using it.
