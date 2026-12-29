#!/usr/bin/env bash
# Follow the phone while the app for players makes the game: watch-making.sh SECONDS [STEP]
# Prints the time, compiled files, compilers at work, their memory, free memory and temperatures. Needs a DEBUG=1 package.
set -eu
app=io.github.michu117.strangemachine
end=$((SECONDS + $1))
while [ $SECONDS -lt "$end" ]; do
  adb shell "echo \$(date +%T) files \$(run-as $app ls files/program/build 2>/dev/null | grep -c '\.o\$') \
    \$(ps -A -o NAME,RSS | awk '/libllvm/{n++;s+=\$2}END{printf \"compilers %d using %d MB\",n,s/1024}') \
    \$(awk '/MemAvailable/{printf \"free %d MB\",\$2/1024}' /proc/meminfo) \
    \$(dumpsys battery | awk '/^  temperature/{printf \"battery %.1f C\",\$2/10}/^  level/{printf \" level %d \",\$2}') \
    \$(dumpsys thermalservice 2>/dev/null | grep -m1 'Thermal Status') \$(run-as $app ls files/program | tr '\n' ' ')" 2>/dev/null
  sleep "${2:-15}"
done
