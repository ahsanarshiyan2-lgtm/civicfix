import subprocess
import os

EDGE = r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"
OUT_DIR = r"D:\project 0.1\docs\screenshots"
os.makedirs(OUT_DIR, exist_ok=True)

targets = [
    ("home_1440.png", 1440, 3600, "http://localhost:8080/"),
    ("home_768.png", 768, 4800, "http://localhost:8080/"),
    ("home_360.png", 360, 5800, "http://localhost:8080/"),
    ("login_1440.png", 1440, 1100, "http://localhost:8080/login.html"),
    ("login_360.png", 360, 1100, "http://localhost:8080/login.html"),
    ("register_1440.png", 1440, 1200, "http://localhost:8080/register.html"),
    ("register_360.png", 360, 1200, "http://localhost:8080/register.html"),
]

for filename, w, h, url in targets:
    out_file = os.path.join(OUT_DIR, filename)
    print(f"Capturing {filename} ({w}x{h})...")
    cmd = [
        EDGE,
        "--headless=new",
        "--disable-gpu",
        f"--window-size={w},{h}",
        f"--screenshot={out_file}",
        url
    ]
    res = subprocess.run(cmd, capture_output=True, text=True)
    size = os.path.getsize(out_file) if os.path.exists(out_file) else 0
    print(f"Saved {filename}: {size} bytes")

print("All screenshots done!")
