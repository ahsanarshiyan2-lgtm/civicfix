import subprocess
import os

EDGE = r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"
OUT_DIR = r"D:\project 0.1\docs\screenshots"

targets = [
    ("how_it_works_1440.png", 1440, 1100, "http://localhost:8080/how-it-works.html"),
    ("how_it_works_360.png", 360, 900, "http://localhost:8080/how-it-works.html"),
    ("faq_1440.png", 1440, 1000, "http://localhost:8080/faq.html"),
    ("faq_360.png", 360, 850, "http://localhost:8080/faq.html"),
    ("about_1440.png", 1440, 1100, "http://localhost:8080/about.html"),
    ("about_360.png", 360, 900, "http://localhost:8080/about.html"),
    ("contact_1440.png", 1440, 950, "http://localhost:8080/contact.html"),
    ("contact_360.png", 360, 850, "http://localhost:8080/contact.html"),
    ("404_1440.png", 1440, 750, "http://localhost:8080/404.html"),
    ("404_360.png", 360, 750, "http://localhost:8080/404.html")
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
    print(f"Saved {filename}")

print("\nAll Phase G screenshots captured!")
