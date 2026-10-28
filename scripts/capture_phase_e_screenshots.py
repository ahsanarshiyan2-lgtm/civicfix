import subprocess
import os

EDGE = r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"
OUT_DIR = r"D:\project 0.1\docs\screenshots"
os.makedirs(OUT_DIR, exist_ok=True)

targets = [
    # Issue 1 is Fixed with before/after photos and timeline!
    ("issue_fixed_1440.png", 1440, 1200, "http://localhost:8080/issue.html?id=1"),
    ("issue_fixed_360.png", 360, 1500, "http://localhost:8080/issue.html?id=1"),
    # Issue 7 is Reported with photo hero
    ("issue_reported_1440.png", 1440, 1200, "http://localhost:8080/issue.html?id=7"),
    # My Reports page
    ("my_reports_1440.png", 1440, 950, "http://localhost:8080/my-reports.html"),
    ("my_reports_360.png", 360, 950, "http://localhost:8080/my-reports.html"),
    # Notifications page
    ("notifications_1440.png", 1440, 950, "http://localhost:8080/notifications.html"),
    ("notifications_360.png", 360, 950, "http://localhost:8080/notifications.html"),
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
    subprocess.run(cmd, capture_output=True, text=True)
    size = os.path.getsize(out_file) if os.path.exists(out_file) else 0
    print(f"Saved {filename}: {size} bytes")

print("Phase E screenshots captured successfully!")
