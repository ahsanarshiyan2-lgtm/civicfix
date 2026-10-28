import subprocess
import os
import time

EDGE = r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"
OUT_DIR = r"D:\project 0.1\docs\screenshots"
os.makedirs(OUT_DIR, exist_ok=True)

targets = [
    ("explore_1440.png", 1440, 950, "http://localhost:8080/explore.html"),
    ("explore_768.png", 768, 1024, "http://localhost:8080/explore.html"),
    ("explore_360.png", 360, 800, "http://localhost:8080/explore.html"),
]

for filename, w, h, url in targets:
    out_file = os.path.join(OUT_DIR, filename)
    print(f"Capturing {filename} ({w}x{h})...")
    cmd = [
        EDGE,
        "--headless=new",
        "--disable-gpu",
        "--virtual-time-budget=2000",
        f"--window-size={w},{h}",
        f"--screenshot={out_file}",
        url
    ]
    res = subprocess.run(cmd, capture_output=True, text=True)
    size = os.path.getsize(out_file) if os.path.exists(out_file) else 0
    print(f"Saved {filename}: {size} bytes")

print("Explore screenshots captured successfully!")
