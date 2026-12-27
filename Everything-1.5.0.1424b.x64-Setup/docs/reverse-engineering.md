# Reverse Engineering Notes

How the behaviour of the original was recovered, for anyone who wants to continue the work. The five packages were studied together, so some notes compare the versions.

## 1. Sources of Information

| Source | What it gave |
|---|---|
| Decompiled code (Ghidra 12.2) | 10,957 functions of the executable. Used to understand rules, not to copy code |
| Resources and tables in the executables | Texts, icons, settings, commands, shortcut keys, character tables |
| The running program | Control positions, menus, tooltips, results, colours, order of the sorts |
| The help texts inside the program | Search syntax and command line |

The decompiled code and the scripts used in the analysis are not in this repository.

## 2. What Was Extracted and What Was Written

- **Extracted from the original:** texts, translations, icons, dialog layouts, names and defaults of settings, command and property tables, folding and sort tables. A comment at the top of each file says so.
- **Written for this project:** all the code that acts on those tables: index, NTFS reader, service, parser, regex engine, windows, servers, installers and build script.

Comments such as "gerado por analise/scripts/gera_c.py" name the script that produced a table. The scripts are not published, so these files are now edited by hand.

## 3. Findings

### Letters are compared by private tables

Neither version uses the Windows functions to ignore case and accents. Each has its own tables, and they are not equal to each other. With the Windows functions, `ø` did not match `o` and the sort order was wrong in many places. The tables are in `src/dobra15.h` and `src/pesos15.h`.

### UTF-8 is decoded without validation

The original does not check continuation bytes. An impossible sequence becomes a null character. `src/rt.c` repeats this, because the result is visible in searches by content.

### `Everything.lng`

The file has an index packed in bzip2, followed by one bzip2 block per language. The reader is in `src/lang.c`.

### Sorts are kept until something changes

The original keeps an ordered list for each sort in use and changes it when a file changes. Sorting again at each search made `size:` slower than the original here, until the same was done.

### Sizes mean different things in each version

In 1.4 `size:2kb` is a range of 1,024 bytes. In 1.5 it is the exact value. The same search returned 43 files in one and none in the other, with the same data.

### The servers left the executable

HTTP and ETP servers are plug-ins in 1.5. The executable still has their texts, but not their code.

### Plug-ins ask for functions by name

A plug-in DLL exports one function, `everything_plugin_proc`. The program gives it another function that returns, for each name, a pointer. The original knows 234 names, and the table of `src/plug15.c` has them in the same order.

### Two texts that are equal in English

The program has many repeated English texts, such as three texts "Name", with different numbers. They were told apart with a language file made for the test, in which each text is its own number.

### The pipe

`es.exe` 1.1 does not use window messages with 1.5. It opens a named pipe, and falls back to the messages if the pipe is not there. The protocol was read in the published source of ES and in the executable.

## 4. Where to Continue

| Area | State |
|---|---|
| Reading the original `Everything.db` | Not started |
| Asynchronous reading while searching (`Querying...`) | Searches that open files hold the window until they end |
| Settings that nothing reads | About 2,600 |
| Right-to-left layout and preview pane | Partial |
| ReFS on a real volume | Never run |
