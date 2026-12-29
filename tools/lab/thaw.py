#!/usr/bin/env python3
"""Cut the parts where the picture stands still out of a recording made with live.sh, from picture and sound.

    thaw.py IN.mkv OUT.mp4 [--sheet SHEET.png]

A part counts as stopped after 8 equal frames. The game has film grain, so its moving picture is never equal.
Frame numbers in the sheet are seconds of the result.
"""
import subprocess, sys

src, dst = sys.argv[1:3]
W, H, FPS = 96, 54, 60
raw = subprocess.run(["ffmpeg", "-v", "error", "-i", src, "-vf", f"scale={W}:{H}:flags=area,format=gray", "-f", "rawvideo", "-"],
                     stdout=subprocess.PIPE).stdout
size = W * H
frames = [raw[i:i + size] for i in range(0, len(raw) - size + 1, size)]


def same(a, b):
    return a == b or sum(abs(x - y) for x, y in zip(a, b)) < size * 0.02


keep, start, run = [], 0, 0
for i in range(1, len(frames) + 1):
    if i < len(frames) and same(frames[i - 1], frames[i]):
        run += 1
        continue
    if run >= 8:  # frames i-run .. i-1 repeat frame i-run-1
        if i - run > start:
            keep.append((start, i - run))
        start = i
    run = 0
if start < len(frames):
    keep.append((start, len(frames)))
keep = [(a, b) for a, b in keep if b - a > 2]
parts = "".join(f"[0:v]trim={a / FPS}:{b / FPS},setpts=PTS-STARTPTS[v{n}];"
                f"[0:a]atrim={a / FPS}:{b / FPS},asetpts=PTS-STARTPTS[a{n}];" for n, (a, b) in enumerate(keep))
graph = parts + "".join(f"[v{n}][a{n}]" for n in range(len(keep))) + f"concat=n={len(keep)}:v=1:a=1[v][a]"
script = dst + ".graph"
open(script, "w").write(graph)
subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", src, "-filter_complex_script", script, "-map", "[v]", "-map", "[a]", "-r", "60",
                "-c:v", "h264_nvenc", "-preset", "p5", "-rc", "constqp", "-qp", "17", "-c:a", "aac", "-b:a", "256k", dst], check=True)
subprocess.run(["rm", script])
print(f"{len(keep)} parts, {sum(b - a for a, b in keep) / FPS:.1f} s of {len(frames) / FPS:.1f} s")
if "--sheet" in sys.argv:
    sheet = sys.argv[sys.argv.index("--sheet") + 1]
    subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", dst, "-vf",
                    "fps=2,scale=384:-1,eq=gamma=1.5,drawtext=text='%{pts\\:flt}':x=250:y=8:fontsize=24:fontcolor=yellow,tile=6x12",
                    "-frames:v", "1", sheet], check=True)
