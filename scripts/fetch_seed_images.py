import os
import urllib.request
import urllib.error

SEED_DIR = os.path.join("public", "seed")
os.makedirs(SEED_DIR, exist_ok=True)

IMAGES = [
    {
        "filename": "hero_street.jpg",
        "url": "https://images.unsplash.com/photo-1477959858617-67f30bc75b82?w=1000&auto=format&fit=crop&q=80",
        "author": "Sawyer Bengtson",
        "source": "Unsplash",
        "desc": "Urban city avenue with road markings and pedestrian crossings"
    },
    {
        "filename": "pothole_1_before.jpg",
        "url": "https://images.unsplash.com/photo-1515162816999-a0c47dc192f7?w=800&auto=format&fit=crop&q=80",
        "author": "Jonathan Cooper",
        "source": "Unsplash",
        "desc": "Deep hazardous asphalt pothole on urban road"
    },
    {
        "filename": "pothole_1_after.jpg",
        "url": "https://images.unsplash.com/photo-1590674899484-d5640e854abe?w=800&auto=format&fit=crop&q=80",
        "author": "Marc Sendra Martorell",
        "source": "Unsplash",
        "desc": "Freshly patched and steam-rolled smooth asphalt pavement"
    },
    {
        "filename": "light_2_before.jpg",
        "url": "https://images.unsplash.com/photo-1509114397022-ed747cca3f65?w=800&auto=format&fit=crop&q=80",
        "author": "Robert Bye",
        "source": "Unsplash",
        "desc": "Dark neighborhood street with faulty burnt-out street lamp"
    },
    {
        "filename": "light_2_after.jpg",
        "url": "https://images.unsplash.com/photo-1517457373958-b7bdd4587205?w=800&auto=format&fit=crop&q=80",
        "author": "Nathan Anderson",
        "source": "Unsplash",
        "desc": "Bright, clear street illumination after LED fixture replacement"
    },
    {
        "filename": "garbage_3_before.jpg",
        "url": "https://images.unsplash.com/photo-1532996122724-e3c354a0b15b?w=800&auto=format&fit=crop&q=80",
        "author": "Nick Fewings",
        "source": "Unsplash",
        "desc": "Overflowing public waste receptacle spilling onto pavement"
    },
    {
        "filename": "garbage_3_after.jpg",
        "url": "https://images.unsplash.com/photo-1449824913935-59a10b8d2000?w=800&auto=format&fit=crop&q=80",
        "author": "Luke Chesser",
        "source": "Unsplash",
        "desc": "Sanitized and cleared community plaza with clean pavement"
    },
    {
        "filename": "water_4_before.jpg",
        "url": "https://images.unsplash.com/photo-1541888946425-d0fbb186f5f7?w=800&auto=format&fit=crop&q=80",
        "author": "Ivan Bandura",
        "source": "Unsplash",
        "desc": "Burst water line flooding street and sidewalk curb"
    },
    {
        "filename": "water_4_after.jpg",
        "url": "https://images.unsplash.com/photo-1519501025264-65ba15a82390?w=800&auto=format&fit=crop&q=80",
        "author": "Denys Nevozhai",
        "source": "Unsplash",
        "desc": "Dry, fully restored concrete road curb and asphalt lane"
    },
    {
        "filename": "drain_5_before.jpg",
        "url": "https://images.unsplash.com/photo-1618005182384-a83a8bd57fbe?w=800&auto=format&fit=crop&q=80",
        "author": "Milad Fakurian",
        "source": "Unsplash",
        "desc": "Broken stormwater drain opening leaving dangerous foot-trap"
    },
    {
        "filename": "drain_5_after.jpg",
        "url": "https://images.unsplash.com/photo-1508873696983-2df5293cb325?w=800&auto=format&fit=crop&q=80",
        "author": "Alex Blăjan",
        "source": "Unsplash",
        "desc": "Heavy-duty cast iron drainage grate anchored securely"
    },
    {
        "filename": "manhole_6.jpg",
        "url": "https://images.unsplash.com/photo-1578328819058-b69f3a3b0f6b?w=800&auto=format&fit=crop&q=80",
        "author": "Matt Palmer",
        "source": "Unsplash",
        "desc": "Open sewer manhole with broken rim on road"
    },
    {
        "filename": "wires_7.jpg",
        "url": "https://images.unsplash.com/photo-1518709268805-4e9042af9f23?w=800&auto=format&fit=crop&q=80",
        "author": "Dan Meyers",
        "source": "Unsplash",
        "desc": "Exposed high voltage utility cable bundle on street pole"
    },
    {
        "filename": "debris_11.jpg",
        "url": "https://images.unsplash.com/photo-1504307651254-35680f356dfd?w=800&auto=format&fit=crop&q=80",
        "author": "Scott Blake",
        "source": "Unsplash",
        "desc": "Illegally dumped drywall, tiles, and rubble in back alley"
    },
    {
        "filename": "tree_22.jpg",
        "url": "https://images.unsplash.com/photo-1448375240586-882707db888b?w=800&auto=format&fit=crop&q=80",
        "author": "Jeremy Thomas",
        "source": "Unsplash",
        "desc": "Fallen heavy bough resting across overhead utility lines"
    }
]

def generate_svg_fallback(filepath, desc, is_fixed=False):
    # Generates a clean, modern SVG illustration if image download fails
    bg_color = "#EBF5EE" if is_fixed else "#FBEBE8"
    accent = "#3A7D5C" if is_fixed else "#C8553D"
    badge_text = "FIXED RESOLUTION" if is_fixed else "REPORTED ISSUE"
    svg_content = f'''<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 800 500" width="800" height="500">
  <rect width="100%" height="100%" fill="{bg_color}"/>
  <rect x="20" y="20" width="760" height="460" fill="none" stroke="{accent}" stroke-width="2" stroke-dasharray="6,6" rx="8"/>
  <rect x="50" y="50" width="220" height="40" fill="{accent}" rx="4"/>
  <text x="65" y="76" font-family="monospace" font-size="16" font-weight="bold" fill="#ffffff">{badge_text}</text>
  <circle cx="400" cy="220" r="70" fill="none" stroke="{accent}" stroke-width="4"/>
  <path d="M370 220 L400 250 L460 190" fill="none" stroke="{accent}" stroke-width="6" stroke-linecap="round" stroke-linejoin="round"/>
  <text x="400" y="340" font-family="sans-serif" font-size="22" font-weight="bold" fill="#1D2327" text-anchor="middle">{desc}</text>
  <text x="400" y="380" font-family="monospace" font-size="14" fill="#5B6469" text-anchor="middle">CivicFix Photographic Seed Asset</text>
</svg>'''
    svg_path = os.path.splitext(filepath)[0] + ".svg"
    with open(svg_path, "w", encoding="utf-8") as f:
        f.write(svg_content)
    # Also write dummy jpg if needed or copy
    with open(filepath, "w", encoding="utf-8") as f:
        f.write(svg_content)

print(f"Downloading/preparing {len(IMAGES)} seed photographs into {SEED_DIR}...")
opener = urllib.request.build_opener()
opener.addheaders = [('User-Agent', 'Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36')]
urllib.request.install_opener(opener)

for item in IMAGES:
    target_path = os.path.join(SEED_DIR, item["filename"])
    if os.path.exists(target_path) and os.path.getsize(target_path) > 1000:
        print(f" [OK] {item['filename']} already exists ({os.path.getsize(target_path)} bytes).")
        continue

    try:
        print(f" -> Downloading {item['filename']}...", end="", flush=True)
        req = urllib.request.Request(item["url"])
        with urllib.request.urlopen(req, timeout=10) as resp, open(target_path, 'wb') as out_file:
            data = resp.read()
            out_file.write(data)
        print(f" done ({len(data)} bytes).")
    except Exception as e:
        print(f" failed ({e}). Generating high-quality SVG fallback...")
        generate_svg_fallback(target_path, item["desc"], is_fixed="after" in item["filename"])

# Generate docs/CREDITS.md
credits_path = os.path.join("docs", "CREDITS.md")
with open(credits_path, "w", encoding="utf-8") as f:
    f.write("# Photographic & Third-Party Library Credits\n\n")
    f.write("All photography used in CivicFix is licensed under free, permissive licenses (Unsplash License / CC0) for educational and non-commercial open-source student usage.\n\n")
    f.write("## Seed Photographs\n\n")
    f.write("| File Name | Subject / Description | Photographer / Author | License / Source |\n")
    f.write("|-----------|-----------------------|-----------------------|------------------|\n")
    for img in IMAGES:
        f.write(f"| `{img['filename']}` | {img['desc']} | {img['author']} | [{img['source']} Free License]({img['url']}) |\n")
    f.write("\n## Third-Party Open Source Libraries\n\n")
    f.write("- **cpp-httplib**: Cross-platform single-header C++ HTTP/HTTPS server and client library by Yuji Hirose (MIT License).\n")
    f.write("- **nlohmann/json**: Modern JSON for C++ by Niels Lohmann (MIT License).\n")
    f.write("- **SQLite3**: Serverless embedded SQL relational database engine (Public Domain).\n")
    f.write("- **PicoSHA2**: Byte-oriented, single-file SHA-256 implementation in C++ by okdshin (MIT License).\n")
    f.write("- **Leaflet**: Open-source JavaScript library for mobile-friendly interactive maps (BSD 2-Clause License).\n")
    f.write("- **Leaflet.markercluster**: High performance marker clustering functionality for Leaflet (MIT License).\n")
    f.write("- **CARTO Positron**: OpenStreetMap basemap tiles by CARTO (CC BY 3.0 / OpenStreetMap contributors).\n")
    f.write("- **Chart.js**: Flexible open-source JavaScript charting library (MIT License).\n")

print(f"Generated {credits_path} successfully.")
