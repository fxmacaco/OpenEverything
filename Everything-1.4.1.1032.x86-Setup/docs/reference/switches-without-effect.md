# Switches Without Effect

These names belong to the original command line. The parser knows them, so they do not open the help window, but nothing happens. The switches that do work are in [Command Line](../command-line.md). Source: `SWN` and `parse()` in `src/main.c`, and `src/sw15.h`.

9 of 124 names.

| | | | | |
|---|---|---|---|---|
| `admin` | `create-usn-journal` | `delete-usn-journal` | `install-config` | `install-service-port` |
| `path-instance` | `service-port` | `svc-port` | `version-instance` |  |

These 7 do nothing in the original either, as measured with the same command line in both programs: `f`, `is-run-as`, `l`, `link-type`, `load-delay`, `local`, `n`.
