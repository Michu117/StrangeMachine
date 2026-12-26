# Development lab

`tools/lab/lab.sh` runs a program without touching the desktop session: it uses a
headless gamescope display and a private PipeWire server with a null output.
`/dev/snd` and the user's runtime folder are hidden from the sandbox, so the
program cannot reach the real speakers. Sound is recorded to a file instead.

The lab isolates display and sound only. It is not a security sandbox: the
program can still read and write the user's files.

```
tools/lab/lab.sh -t 40 -s 10,20,35 -k actions.txt -- ./program --args
```

Each run writes `program.log`, `audio.wav`, `shot-*.png`, `lab.log` and
`exit-code` to `out/lab/<timestamp>`. An actions file holds one input per line,
the second at which to send it and then `xdotool` arguments: `12 key Return`.
Hold keys with
`keydown` and `keyup` lines about a second apart, since the game can miss short
presses. The game needs `--hid.mnk_mode=true` to read the keyboard as a gamepad:

```
34 keydown Return
35 keyup Return
```

Needs: bubblewrap, gamescope, PipeWire, WirePlumber, xdotool.
