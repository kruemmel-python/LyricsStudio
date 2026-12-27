"""Inspect both mattes and stream lengths of the four cinema_smoke outputs."""
import json
import subprocess
import sys
from pathlib import Path
from statistics import mean

for i in range(4):
    path = Path(f"test-cinema-{i}-{sys.argv[1]}.mp4")
    streams = json.loads(subprocess.check_output(
        ["ffprobe","-v","error","-show_streams","-of","json",path]))["streams"]
    w,h = [(320,240),(240,320),(640,360),(640,360)][i]
    assert len(streams)==(1 if i==1 else 2)
    assert all(abs(float(s["duration"])-3)<.03 for s in streams)
    assert streams[0]["width"]==w and streams[0]["height"]==h
    rows = min(round((h-w/2.39)/4)*2, h//5*2)
    data = subprocess.check_output(["ffmpeg","-v","error","-i",path,"-an","-pix_fmt","yuv420p","-f","rawvideo","-"])
    size = w*h*3//2
    assert len(data)==size*90
    dark,bright=255,0
    for frame in range(90):
        offset = size*frame
        y = data[offset:offset+w*h]
        borders = y[:w*rows]+y[-w*rows:]
        dark=min(dark,min(borders))
        bright=max(bright,max(borders))
        # Limited-range AVC may ring within a few pixels of a bright edge.
        assert abs(mean(borders)-16)<.5
        assert max(y[:w*(rows-8)]+y[-w*(rows-8):])<=21
    print(path,rows,"rows per matte, Y range",dark,bright)
