import subprocess
import os

EDGE = r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"
OUT_DIR = r"D:\project 0.1\docs\screenshots"
os.makedirs(OUT_DIR, exist_ok=True)

targets = [
    ("report_step1_1440.png", 1440, 1100, "http://localhost:8080/report.html"),
    ("report_step1_360.png",   360, 1000, "http://localhost:8080/report.html"),
    ("report_step2_1440.png", 1440, 1300, "http://localhost:8080/report.html?step=2"),
    ("report_step2_360.png",   360, 1200, "http://localhost:8080/report.html?step=2"),
    ("report_step3_1440.png", 1440, 1400, "http://localhost:8080/report.html?step=3"),
    ("report_step3_360.png",   360, 1400, "http://localhost:8080/report.html?step=3"),
    ("report_success_1440.png", 1440, 1000, "http://localhost:8080/report.html?step=success&ticket=CF-0026"),
    ("report_success_360.png",   360, 950, "http://localhost:8080/report.html?step=success&ticket=CF-0026"),
]

for filename, w, h, url in targets:
    out_file = os.path.join(OUT_DIR, filename)
    print(f"Capturing {filename} ({w}x{h})...")
    cmd = [
        EDGE,
        "--headless=new",
        "--disable-gpu",
        "--virtual-time-budget=3000",
        f"--window-size={w},{h}",
        f"--screenshot={out_file}",
        url
    ]
    res = subprocess.run(cmd, capture_output=True, text=True)
    size = os.path.getsize(out_file) if os.path.exists(out_file) else 0
    print(f"Saved {filename}: {size} bytes")

print("All Phase C screenshots captured successfully!")
