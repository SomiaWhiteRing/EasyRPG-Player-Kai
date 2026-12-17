# Reusing the project font for glyph queries

```text
Player.exe --measure-widths 65001 --project-path GAME --font-language zh_CN --glyph-masks stream
```

The process resolves the default font slot once. Keep the pipes open for successive queries. Start a new process when the project, font files, encoding or language changes.

* Read one startup line, `KAI-GLYPH-STREAM-1 <encoding> <slot>`. The slot is 0 (Gothic) or 1 (Mincho).
* Write a line containing the pixel size (8, 10 or 12) and space-separated decimal Unicode scalar values. For example, `12 65 20013` requests A and 中. Flush the line.
* Read the same table as the one-shot `--glyph-masks default` command. The first line is `KAI-GLYPHS-1 <encoding> <slot>` at 12 pixels or `KAI-GLYPHS-2 <encoding> <slot> <size>` at 8 and 10 pixels. Each following row contains the scalar, advance, x and y offsets, width, height and row-major mask bits. An empty mask leaves the last field empty.
* A blank line completes a response. An invalid request ends the process with a nonzero exit code. Discard any incomplete table.
* Close stdin to finish. Read or redirect stderr separately from the protocol on stdout.

Use the existing one-shot command for explicit font slots or older players. The separate `--message-font-slots` command still examines event commands across the full project.
