import subprocess
import os

EDGE = r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"
OUT_DIR = r"D:\project 0.1\docs\screenshots"

# We can trigger autocomplete by calling /explore.html and running a quick test
out_file = os.path.join(OUT_DIR, "explore_trie_search.png")
cmd = [
    EDGE,
    "--headless=new",
    "--disable-gpu",
    "--virtual-time-budget=2000",
    "--window-size=1440,950",
    f"--screenshot={out_file}",
    "http://localhost:8080/explore.html?search=pothole"
]
subprocess.run(cmd, capture_output=True, text=True)
print("Saved explore_trie_search.png")
