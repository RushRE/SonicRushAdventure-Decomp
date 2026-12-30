# Equivalence check

Checks that the C does what the original does, without the original compiler. Each function's original code and its C,
compiled with devkitARM's GCC with `NON_MATCHING` defined, run on the same memory and the same arguments, and their
calls, the memory they write, the hardware they touch and what they return are compared. It says nothing of matching:
code that passes still has to be matched.

What it needs: Python 3.10 or later, devkitARM, a C++17 compiler and the EU rev 1 ROM. Nothing here holds data of the ROM.

From the repository's root:

1. Put the ROM in `build/equiv/rom.nds`.
2. Compile the engine: `g++ -O2 -std=c++17 -o build/equiv/engine.exe tools/equiv/engine.cpp` (it was only built on
   Windows, with MSVC: `cl /O2 /std:c++17 /EHsc`).
3. `py tools/equiv/prepare.py` writes the header of constants. The index headers of the archives (`resources/...`) come
   from `tools/romextract` and `tools/archivepackex`, and go to `build/equiv/include`.
4. `py tools/equiv/compile.py` compiles the C (set `EQUIV_TOOLCHAIN` if devkitARM isn't in `C:/devkitPro`).
5. `py tools/equiv/symbols.py build/equiv/rom.nds` and `py tools/equiv/learn.py` find where everything is in the ROM.
6. `py tools/equiv/check.py [FILE|NAME ...]` runs the check; `py tools/equiv/data.py [FILE|NAME ...]` compares the
   tables and the variables with the ROM's.

`check.py --control` and `data.py --control` put a fault in each function or variable, which the check has to find: that
is how to know what it can see. A function called with random values can differ only for values the game never uses,
such as an index past a table; `limits.tsv` lists the parameters where that was looked at.

`places.tsv` has the addresses that can't be worked out from the assembly's comments.
