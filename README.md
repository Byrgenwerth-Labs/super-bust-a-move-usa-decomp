<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/banner-dark.svg">
  <img src="docs/readme/banner-light.svg" alt="Super Bust-A-Move. USA. Its names are borrowed. With the share of its functions and code matched so far." width="100%">
</picture>

<div align="center">

*A byte-matching decompilation of Super Bust-A-Move (USA)*<br>
*(PlayStation 2): C that the original compiler turns back*<br>
*into the game's own instructions, function by function.*

</div>

<div align="center">

<sub>[status](docs/status.svg) &nbsp;·&nbsp; [what the code revealed](NOTES.md) &nbsp;·&nbsp; [which C gives which code](docs/idioms.md) &nbsp;·&nbsp; [the source rules](AGENTS.md)</sub>

</div>

<br>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-how-it-works-dark.svg">
  <img src="docs/readme/heading-how-it-works-light.svg" alt="How it works" width="100%">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/how-it-works-dark.svg">
  <img src="docs/readme/how-it-works-light.svg" alt="The source in src/ is compiled again with the original compiler and options, and compared with the original, function by function." width="100%">
</picture>

A byte-matching decompilation of **Super Bust-A-Move (USA)**, PlayStation 2, SLUS-20115. The game has no debug info. Its names, types and source files are those of the Korean release, [Super Puzzle Bobble](https://github.com/Byrgenwerth-Labs/super-puzzle-bobble-korea-decomp), which was built from the same source a little later and has all of it.

**Progress: all 945 functions** of the game's own code compile to the original's bytes, 831,652 of 831,652. `src/` has all 209 files: 52 with functions and 157 with data only.

NOTES.md says what differs from the Korean release, how the names were carried over, and what is not certain.

<a id="setup"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-setup-dark.svg">
  <img src="docs/readme/heading-setup-light.svg" alt="Setup" width="100%">
</picture>

1. Put two files in `orig/`: the disc's `SLUS_201.15`, SHA-1 `eafdef0236d521c1e763f764aa8deea1fe8699b3`, and `SLKA_150.43` of the Korean *Super Puzzle Bobble Collection*, Disc 1, SHA-1 `b3a499744ef18fef7f65086d1c8e29c9f0a35ac8`.
2. Get `ee-gcc2.9-991111-01` from [decompme/compilers](https://github.com/decompme/compilers), in a folder of its name under `~/ps2-compilers`. For another place, change "compilers" in
   `config/toolchain.json` or set `HH_COMPILERS`. It is a Linux program. The scripts are written for Windows and run it in WSL; plain Linux isn't tested.
3. `bash tools/setup.sh` from Git Bash (about 10 seconds). It builds the C tools, makes `orig/SLUS_201.15.debug`, and generates the headers and lists. All 2,839 layout checks must pass.

You need Python 3.9 or later. `pip install capstone` adds instruction text to the listings.

<a id="working-on-a-function"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-working-dark.svg">
  <img src="docs/readme/heading-working-light.svg" alt="Working on a function" width="100%">
</picture>

```
python tools/show.py initSlavePad                       # prototype, locals, original source lines and instructions with names
python tools/show.py pad.c                              # a file's variables and functions, in order
python tools/compare.py --todo 20                       # the smallest functions still to do
python tools/compare.py                                 # the gate: build what changed and compare everything
```

The C tools run in WSL. From PowerShell, put `wsl.exe -e` in front:

```
build/bin/draft initSlavePad                            # a first draft in C; also FILE.c, or all -o DIR
build/bin/match initSlavePad                            # compile, compare, and show what differs by statement (-a: every instruction)
build/bin/match pad.c                                   # one line for each function in the file
build/bin/near initSlavePad                             # near-twins in this game
build/bin/rules                                         # check src/ against the source rules (exit code 1: a [match] rule is broken)
```

- Below a MATCH, `structure:` means that the bytes are right but the original was written in another form. Settle those that show another structure, such as an `else` or a value in a declaration, before a function is finished. Missing braces and line breaks are layout. The lines are the Korean ones: in the functions that differ they prove nothing.
- `DECLARE` lines are about variables: size, contents, static or not. They are the only check of the 157 files without functions.
- `CONSTANTS` lines, only from `compare.py`, are about the constants of a file as a whole.
- In a draft, `??` marks something it doesn't express.
- To use another source folder: `match -s DIR`; `HH_SRC` for `near` and `rules`; `HH_SRC` and `HH_BUILD` for `compare.py`.

A function counts as matched when its length and every instruction are identical, every address points at the same function, variable or constant as in the original, and it declares
the same static variables. It must also pass the [match] rules (`rules`); until then it is MATCH-PENDING.

<table>
<tr>
<td>
<details>
<summary><b>The progress map</b></summary>

<img src="docs/status.svg" alt="Progress map" width="780">

<sub>Left: every function in address order; green is matched, yellow-green is open. Right: every source file, sized by its functions, filled from the bottom with its matched share. `python tools/status_chart.py` redraws it from `config/functions.csv` and `notes/open/`. `python tools/progress_report.py FILE` writes an objdiff report for [ByteMatch](https://bytematch.dev); it counts every function, the libraries included.</sub>

<!-- status:figures -->945 of 945 functions matched (100%), 831,652 of 831,652 bytes (100%).

<!-- whole:figures -->With the libraries that the program contains: 1,361 of 1,521 functions (89.48%), 906,372 of 933,988 bytes (97.04%). [ByteMatch](https://bytematch.dev/Byrgenwerth-Labs/super-bust-a-move-usa-decomp) shows these.

<!-- linked:figures -->Linked: 50 of 52 files, 794,632 of 831,652 bytes (95.55%), come out of the linker as they are in the original, with their constants and variables. [`config/linked.csv`](config/linked.csv) says why the others don't yet: a function is open, or variables stand in another order. `python tools/link.py --write` repeats it, after `tools/compare.py`. What this project doesn't have is known to the linker only by its address.

</details>
<details>
<summary><b>What is missing</b></summary>

The map and the first line of figures count the code of `src/`: 831,652 of the 951,952 bytes of code in the executable (87%). The rest isn't here:

| What | Functions | Bytes | |
|---|---|---|---|
| **The game's own:** `task.s`, the task system | 13 | 2,036 | **not decompiled** |
| Libraries that come with the tools: Sony's, the C library, GCC's | 132 | 23,328 | part of every PS2 game |
| Without a name: the space between functions, and small pieces of the libraries |  | 17,424 |  |

The program for the vector units, 7,440 bytes among the data, is here: 1 file in [`vu/`](vu), in the language of Sony's assembler. `python tools/vu.py check orig/SLUS_201.15.debug vu` compares it with the original, and it is identical. The figures don't count it.

More of the program's code is in [`named/`](named), compared by the functions' names alone, because it has no debug info or isn't the studio's: those parts of Sony's libraries, of the C library (newlib) and of GCC's own functions that are solved in one of these projects and have exactly the same instructions here (`named/shared/`). Of its 431 functions 416 match (74,720 bytes), with everything they refer to; 15 still differ. `python tools/named.py` compiles and compares them, and [`config/named.csv`](config/named.csv) lists each with its state. These are first versions; the names of types, members, parameters and of some files are ours. The map doesn't count them; the figures with the libraries do. newlib and GCC's library are other people's work under their own licences: `named/shared/newlib/COPYING.NEWLIB`, `named/shared/newlib/COPYING.GCC` and the heads of the files.

[`config/left_out.csv`](config/left_out.csv) names every function of it.

**Before any code is left out of this project, for whatever reason, the project's owner has to be asked.** That goes for people and for AI agents alike.

</details>
<details>
<summary><b>The borrowed debug info</b></summary>

`build/bin/borrow` writes `orig/SLUS_201.15.debug`: the American executable, unchanged, with the Korean symbol table and debug records behind it, in which every address is the one of this release. All other tools read
that file. NOTES.md says how the addresses are found and how far they can be trusted. So a name, a type or a line that a tool shows is Korean evidence; the instructions and contents are American.

- `config/borrow.csv`: addresses and sizes found by hand.
- `config/renumbered.csv`: names whose number is another one here.
- `config/retyped.csv`: structures that have a member less here.

</details>
<details>
<summary><b>Compiler</b></summary>

| | |
|---|---|
| Compiler, assembler | Sony `ee-gcc 2.9-991111-01`, C, without any workaround |
| Flags | `-O0 -g -G8 -fno-common`; assembler `-g -G8` |

The same as for the Korean release, whose NOTES.md has the test of the other releases.

</details>
<details>
<summary><b>Layout</b></summary>

| Path | |
|---|---|
| `src/` | the decompiled C, in one folder like the original's `k` |
| `include/types.h`, `constants.h`, `romfiles.h`, `functions.h`, `globals.h`, `const.h`, `title.h` | generated from the debug info; don't edit |
| `include/library.h` | the library functions that the game calls, and our macros. Written by hand |
| `config/` | the compiler settings, what differs from the borrowed debug info, and generated lists of functions, variables and symbols |
| `tools/` | extraction, build, comparison, drafts and the rule checker. `tools/game.h` and the top of `tools/stabs.py` have what is particular to this game |
| `docs/idioms.md` | which C gives which instructions |
| `notes/recorded-enums.txt` | the recorded names of the game's numbers, with the files that have them |
| `NOTES.md`, `AGENTS.md` | what is known and open; the source rules |

</details>
<details>
<summary><b>Is the comparison to be trusted?</b></summary>

`build/bin/mutate` plants a mistake in the matching functions and compares again. A round with 944 of the functions (2026-12-24) planted 727 mistakes that compile, and 2 of them still matched: `while (2)` for `while (1)`, twice, which
is the same code. How far the borrowed names can be trusted is another question: see NOTES.md.

The self-tests of the tools are in [Hard Hitter Tennis](https://github.com/Byrgenwerth-Labs/hard-hitter-tennis-decomp), where the tools come from.

</details>
<details>
<summary><b>Not done yet</b></summary>

- The game was never run for this project. What the comments say about it comes from reading the code.
- There is no link step: functions are compared one by one, and no complete executable is built.
- The names are Korean evidence. Where the American code differs, a name could mean something else.

</details>
<details>
<summary><b>Licence</b></summary>

The project's own work is dedicated to the public domain under [CC0 1.0](LICENSE). That isn't every file: [LICENSE](LICENSE) names what it doesn't cover, among it code and libraries by others, which keep their own licences (some the GNU General Public License), the pictures of this page, and the game itself.

</details>
<details>
<summary><b>Disclaimer</b></summary>

No executable, picture, sound or other file of the game is in this repository, and neither is a compiler. You need your own copies of both games. The levels and texts that stand in the code are here, because the
source doesn't match without them. They belong to their owners. This is an unofficial project, not connected with the game's developer or publishers.

Rights holders who have a concern about this repository can write to the e-mail address on
[the organization's GitHub profile](https://github.com/Byrgenwerth-Labs).

</details>
</td>
</tr>
</table>
