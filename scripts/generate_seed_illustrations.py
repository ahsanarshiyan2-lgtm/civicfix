import os

SEED_DIR = os.path.join("public", "seed")
os.makedirs(SEED_DIR, exist_ok=True)

ILLUSTRATIONS = [
    {
        "filename": "hero_street.svg",
        "title": "Rajiv Chowk Urban Avenue",
        "desc": "Wide municipal roadway with zebra crossing, trees and streetlights",
        "badge": "CIVICFIX COMMUNITY MAP",
        "badge_color": "#1A56DB",
        "art": '''
            <!-- Roadway -->
            <path d="M 100 500 L 300 240 L 500 240 L 700 500 Z" fill="#E2DDD5"/>
            <path d="M 390 240 L 370 500" stroke="#FFC93C" stroke-width="8" stroke-dasharray="25,20"/>
            <path d="M 410 240 L 430 500" stroke="#FFC93C" stroke-width="8" stroke-dasharray="25,20"/>
            <!-- Curbs & Sidewalks -->
            <path d="M 0 500 L 100 500 L 300 240 L 220 240 L 0 380 Z" fill="#D5CEC3"/>
            <path d="M 700 500 L 800 500 L 800 380 L 580 240 L 500 240 Z" fill="#D5CEC3"/>
            <!-- Street Lamps -->
            <line x1="240" y1="360" x2="240" y2="180" stroke="#1D2327" stroke-width="6"/>
            <path d="M 240 180 Q 240 140 280 140 L 300 140" fill="none" stroke="#1D2327" stroke-width="6"/>
            <circle cx="300" cy="145" r="14" fill="#FFC93C"/>
            <!-- Trees -->
            <circle cx="150" cy="270" r="45" fill="#3A7D5C" opacity="0.9"/>
            <rect x="145" y="270" width="10" height="60" fill="#784C32"/>
            <circle cx="650" cy="270" r="45" fill="#3A7D5C" opacity="0.9"/>
            <rect x="645" y="270" width="10" height="60" fill="#784C32"/>
            <!-- Sun / Horizon -->
            <circle cx="400" cy="180" r="50" fill="#FFEAA7" opacity="0.8"/>
        '''
    },
    {
        "filename": "pothole_1_before.svg",
        "title": "Severe Pothole on Metro Exit Road",
        "desc": "Deep cracked crater in asphalt trapping two-wheeler tires",
        "badge": "REPORTED",
        "badge_color": "#C8553D",
        "art": '''
            <!-- Asphalt ground -->
            <rect x="40" y="120" width="720" height="340" fill="#DCD5C9" rx="6"/>
            <line x1="60" y1="280" x2="740" y2="280" stroke="#FFFFFF" stroke-width="8" stroke-dasharray="30,30"/>
            <!-- Pothole crater -->
            <ellipse cx="400" cy="290" rx="140" ry="60" fill="#1D2327"/>
            <ellipse cx="395" cy="285" rx="125" ry="50" fill="#2D3339"/>
            <!-- Cracks radiating -->
            <path d="M 270 280 L 220 260 L 190 280" stroke="#1D2327" stroke-width="4" fill="none"/>
            <path d="M 525 285 L 580 270 L 620 300" stroke="#1D2327" stroke-width="4" fill="none"/>
            <path d="M 380 345 L 360 400 L 320 420" stroke="#1D2327" stroke-width="4" fill="none"/>
            <!-- Warning Cone -->
            <polygon points="560,340 590,340 575,260" fill="#FF5722"/>
            <rect x="555" y="340" width="40" height="8" fill="#FFFFFF"/>
            <rect x="567" y="295" width="16" height="8" fill="#FFFFFF"/>
        '''
    },
    {
        "filename": "pothole_1_after.svg",
        "title": "Freshly Paved Asphalt Patch",
        "desc": "Filled with dense asphalt and leveled flush with road surface",
        "badge": "FIXED",
        "badge_color": "#3A7D5C",
        "art": '''
            <!-- Road surface -->
            <rect x="40" y="120" width="720" height="340" fill="#DCD5C9" rx="6"/>
            <!-- New Asphalt Patch -->
            <rect x="240" y="200" width="320" height="180" fill="#2E343A" rx="10"/>
            <!-- Steam roller tracks texture -->
            <line x1="260" y1="230" x2="540" y2="230" stroke="#3D444A" stroke-width="4"/>
            <line x1="260" y1="270" x2="540" y2="270" stroke="#3D444A" stroke-width="4"/>
            <line x1="260" y1="310" x2="540" y2="310" stroke="#3D444A" stroke-width="4"/>
            <line x1="260" y1="350" x2="540" y2="350" stroke="#3D444A" stroke-width="4"/>
            <!-- Crisp White Repainted Lane Marker -->
            <line x1="60" y1="290" x2="740" y2="290" stroke="#FFFFFF" stroke-width="12" stroke-dasharray="40,30"/>
            <!-- Quality seal badge -->
            <circle cx="500" cy="250" r="28" fill="#3A7D5C"/>
            <path d="M 488 250 L 496 258 L 512 242" stroke="#FFFFFF" stroke-width="4" fill="none" stroke-linecap="round"/>
        '''
    },
    {
        "filename": "light_2_before.svg",
        "title": "Flickering Faulty Streetlight",
        "desc": "Burnt ballast leaves inner lane dark and unsafe at night",
        "badge": "REPORTED",
        "badge_color": "#C8553D",
        "art": '''
            <!-- Night backdrop -->
            <rect x="40" y="120" width="720" height="340" fill="#1E252D" rx="6"/>
            <!-- Streetlamp post -->
            <rect x="390" y="180" width="14" height="260" fill="#5B6469"/>
            <path d="M 390 180 Q 390 130 320 130 L 290 130" fill="none" stroke="#5B6469" stroke-width="14"/>
            <path d="M 270 140 L 310 140 L 300 160 L 280 160 Z" fill="#39424B"/>
            <!-- Dark dead bulb with spark -->
            <circle cx="290" cy="165" r="10" fill="#475569"/>
            <!-- Red alert exclamation -->
            <circle cx="290" cy="220" r="24" fill="#C8553D"/>
            <text x="290" y="230" fill="#FFFFFF" font-family="sans-serif" font-size="28" font-weight="bold" text-anchor="middle">!</text>
        '''
    },
    {
        "filename": "light_2_after.svg",
        "title": "New High-Lumen LED Luminaire Installed",
        "desc": "Bright, reliable warm light coverage across entire Block B",
        "badge": "FIXED",
        "badge_color": "#3A7D5C",
        "art": '''
            <!-- Deep evening backdrop -->
            <rect x="40" y="120" width="720" height="340" fill="#202A34" rx="6"/>
            <!-- Light beam glow -->
            <polygon points="290,165 80,440 680,440" fill="#FFC93C" opacity="0.25"/>
            <polygon points="290,165 180,440 500,440" fill="#FFC93C" opacity="0.35"/>
            <!-- Streetlamp post -->
            <rect x="390" y="180" width="14" height="260" fill="#DDE4EA"/>
            <path d="M 390 180 Q 390 130 320 130 L 290 130" fill="none" stroke="#DDE4EA" stroke-width="14"/>
            <path d="M 270 140 L 310 140 L 300 160 L 280 160 Z" fill="#64748B"/>
            <circle cx="290" cy="165" r="16" fill="#FFC93C"/>
            <!-- Checkmark badge -->
            <circle cx="480" cy="220" r="24" fill="#3A7D5C"/>
            <path d="M 470 220 L 477 227 L 491 213" stroke="#FFFFFF" stroke-width="4" fill="none" stroke-linecap="round"/>
        '''
    },
    {
        "filename": "garbage_3_before.svg",
        "title": "Overflowing Public Waste Vat",
        "desc": "Uncollected trash bags and cardboard boxes spilling onto road",
        "badge": "REPORTED",
        "badge_color": "#C8553D",
        "art": '''
            <rect x="40" y="120" width="720" height="340" fill="#E8E2D8" rx="6"/>
            <!-- Dumpster Body -->
            <rect x="260" y="240" width="280" height="180" fill="#3F4E4F" rx="6"/>
            <rect x="240" y="225" width="320" height="20" fill="#2C3639" rx="3"/>
            <!-- Overflowing waste bags & boxes -->
            <circle cx="320" cy="205" r="30" fill="#1D2327"/>
            <circle cx="370" cy="190" r="35" fill="#5B6469"/>
            <rect x="410" y="175" width="60" height="50" fill="#C59B27" transform="rotate(15 410 175)"/>
            <circle cx="480" cy="210" r="28" fill="#1D2327"/>
            <!-- Spilled trash on pavement -->
            <ellipse cx="220" cy="410" rx="35" ry="15" fill="#1D2327"/>
            <rect x="540" y="400" width="40" height="20" fill="#C59B27"/>
            <ellipse cx="400" cy="425" rx="50" ry="12" fill="#5B6469"/>
        '''
    },
    {
        "filename": "garbage_3_after.svg",
        "title": "Dumpster Emptied & Perimeter Swept",
        "desc": "Clean waste container sealed and pavement disinfected with lime",
        "badge": "FIXED",
        "badge_color": "#3A7D5C",
        "art": '''
            <rect x="40" y="120" width="720" height="340" fill="#E8E2D8" rx="6"/>
            <!-- Clean Dumpster with Closed Lid -->
            <rect x="260" y="240" width="280" height="180" fill="#2E7D32" rx="6"/>
            <rect x="240" y="225" width="320" height="20" fill="#1B5E20" rx="3"/>
            <!-- Handle -->
            <rect x="360" y="210" width="80" height="15" fill="#DDE4EA" rx="4"/>
            <!-- Clean Pavement Lines -->
            <line x1="80" y1="420" x2="720" y2="420" stroke="#C7BEB0" stroke-width="4"/>
            <!-- Eco Leaf / Clean Stamp -->
            <circle cx="400" cy="330" r="36" fill="#FFFFFF"/>
            <path d="M 400 305 Q 425 330 400 355 Q 375 330 400 305 Z" fill="#2E7D32"/>
        '''
    },
    {
        "filename": "water_4_before.svg",
        "title": "High-Pressure Main Leak",
        "desc": "Treated potable water spurting from underground joint crack",
        "badge": "REPORTED",
        "badge_color": "#C8553D",
        "art": '''
            <rect x="40" y="120" width="720" height="340" fill="#DDD6CA" rx="6"/>
            <!-- Curb line -->
            <rect x="40" y="360" width="720" height="40" fill="#B0A89C"/>
            <!-- Water Geyser -->
            <path d="M 380 370 Q 360 210 320 180" stroke="#2E6FA7" stroke-width="12" fill="none" stroke-linecap="round"/>
            <path d="M 400 370 Q 400 180 400 160" stroke="#4DA8DA" stroke-width="14" fill="none" stroke-linecap="round"/>
            <path d="M 420 370 Q 440 210 480 190" stroke="#2E6FA7" stroke-width="12" fill="none" stroke-linecap="round"/>
            <!-- Ponding Water Puddle -->
            <ellipse cx="400" cy="390" rx="220" ry="30" fill="#2E6FA7" opacity="0.6"/>
            <ellipse cx="400" cy="390" rx="160" ry="20" fill="#4DA8DA" opacity="0.8"/>
        '''
    },
    {
        "filename": "water_4_after.svg",
        "title": "Cast Iron Joint Replaced & Dry",
        "desc": "Pipe gasket replaced, pressure tested and roadway sealed",
        "badge": "FIXED",
        "badge_color": "#3A7D5C",
        "art": '''
            <rect x="40" y="120" width="720" height="340" fill="#DDD6CA" rx="6"/>
            <!-- Dry clean curb -->
            <rect x="40" y="360" width="720" height="40" fill="#B0A89C"/>
            <!-- Heavy-Duty Utility Valve Access Plate -->
            <circle cx="400" cy="380" r="55" fill="#3A4750"/>
            <circle cx="400" cy="380" r="45" fill="#212121"/>
            <text x="400" y="386" fill="#FFC93C" font-family="monospace" font-size="14" font-weight="bold" text-anchor="middle">WATER VALVE</text>
            <!-- Checkmark of success -->
            <circle cx="400" cy="220" r="30" fill="#3A7D5C"/>
            <path d="M 388 220 L 396 228 L 412 212" stroke="#FFFFFF" stroke-width="5" fill="none" stroke-linecap="round"/>
        '''
    },
    {
        "filename": "drain_5_before.svg",
        "title": "Missing Storm Drain Cover on Bike Lane",
        "desc": "Dangerous open rectangular iron frame ready to catch bike wheels",
        "badge": "REPORTED",
        "badge_color": "#C8553D",
        "art": '''
            <rect x="40" y="120" width="720" height="340" fill="#C8BFB3" rx="6"/>
            <!-- Bike Lane Green Strip -->
            <rect x="180" y="120" width="440" height="340" fill="#6B9080" opacity="0.4"/>
            <!-- Open Pit Void -->
            <rect x="300" y="220" width="200" height="160" fill="#151515" rx="4"/>
            <!-- Broken jagged rim -->
            <rect x="290" y="210" width="220" height="180" fill="none" stroke="#685648" stroke-width="8"/>
            <path d="M 330 210 L 350 230 L 370 210" fill="#C8BFB3"/>
            <!-- Danger marker -->
            <polygon points="400,260 440,330 360,330" fill="#FFC93C"/>
            <text x="400" y="322" font-family="sans-serif" font-size="28" font-weight="bold" fill="#1D2327" text-anchor="middle">!</text>
        '''
    },
    {
        "filename": "drain_5_after.svg",
        "title": "Bolted Heavy Cast Iron Grating",
        "desc": "Reinforced drain grate installed flush with asphalt",
        "badge": "FIXED",
        "badge_color": "#3A7D5C",
        "art": '''
            <rect x="40" y="120" width="720" height="340" fill="#C8BFB3" rx="6"/>
            <!-- Bike Lane Green Strip -->
            <rect x="180" y="120" width="440" height="340" fill="#6B9080" opacity="0.4"/>
            <!-- New Sturdy Cast Iron Grate -->
            <rect x="290" y="210" width="220" height="180" fill="#3D454B" rx="4"/>
            <line x1="320" y1="230" x2="320" y2="370" stroke="#1D2327" stroke-width="8"/>
            <line x1="350" y1="230" x2="350" y2="370" stroke="#1D2327" stroke-width="8"/>
            <line x1="380" y1="230" x2="380" y2="370" stroke="#1D2327" stroke-width="8"/>
            <line x1="410" y1="230" x2="410" y2="370" stroke="#1D2327" stroke-width="8"/>
            <line x1="440" y1="230" x2="440" y2="370" stroke="#1D2327" stroke-width="8"/>
            <line x1="470" y1="230" x2="470" y2="370" stroke="#1D2327" stroke-width="8"/>
            <!-- Anchor bolts -->
            <circle cx="305" cy="225" r="5" fill="#E2DDD5"/>
            <circle cx="495" cy="225" r="5" fill="#E2DDD5"/>
            <circle cx="305" cy="375" r="5" fill="#E2DDD5"/>
            <circle cx="495" cy="375" r="5" fill="#E2DDD5"/>
        '''
    },
    {
        "filename": "manhole_6.svg",
        "title": "Open Manhole Near Bus Shelter",
        "desc": "Collapsed lid creates dangerous gap at busy transit stop",
        "badge": "OVERDUE",
        "badge_color": "#A12A2A",
        "art": '''
            <rect x="40" y="120" width="720" height="340" fill="#D0C7BC" rx="6"/>
            <!-- Manhole dark abyss -->
            <circle cx="400" cy="290" r="90" fill="#111111"/>
            <circle cx="400" cy="290" r="100" fill="none" stroke="#5D5046" stroke-width="12"/>
            <!-- Makeshift tree branch stuck in hole by locals as warning -->
            <line x1="400" y1="290" x2="370" y2="150" stroke="#7A4B29" stroke-width="10" stroke-linecap="round"/>
            <line x1="385" y1="220" x2="350" y2="180" stroke="#7A4B29" stroke-width="6" stroke-linecap="round"/>
            <polygon points="360,160 380,165 375,145" fill="#E53935"/>
        '''
    },
    {
        "filename": "wires_7.svg",
        "title": "Exposed Live Wiring Joint Box",
        "desc": "Dangling open utility junction box at chest height on pole",
        "badge": "IN PROGRESS",
        "badge_color": "#2E6FA7",
        "art": '''
            <rect x="40" y="120" width="720" height="340" fill="#E3DDD3" rx="6"/>
            <!-- Utility Concrete Pole -->
            <rect x="360" y="120" width="80" height="340" fill="#9E9E9E"/>
            <!-- Open Junction Enclosure -->
            <rect x="340" y="220" width="120" height="120" fill="#424242" rx="4"/>
            <!-- Exposed colorful dangling wires -->
            <path d="M 370 300 Q 340 370 380 410" stroke="#E53935" stroke-width="6" fill="none"/>
            <path d="M 390 300 Q 420 380 390 420" stroke="#1E88E5" stroke-width="6" fill="none"/>
            <path d="M 410 300 Q 450 360 430 400" stroke="#FDD835" stroke-width="6" fill="none"/>
            <polygon points="400,240 415,265 385,265" fill="#FFC93C"/>
            <text x="400" y="285" font-family="monospace" font-size="14" font-weight="bold" fill="#FFC93C" text-anchor="middle">240V</text>
        '''
    },
    {
        "filename": "debris_11.svg",
        "title": "Illegal Drywall & Masonry Dumping",
        "desc": "Bags of cement, shattered drywall and nails in back alley",
        "badge": "REPORTED",
        "badge_color": "#C8553D",
        "art": '''
            <rect x="40" y="120" width="720" height="340" fill="#CDC4B8" rx="6"/>
            <!-- Brick wall backdrop -->
            <rect x="40" y="120" width="720" height="140" fill="#A05C44"/>
            <line x1="40" y1="160" x2="760" y2="160" stroke="#874732" stroke-width="2"/>
            <line x1="40" y1="200" x2="760" y2="200" stroke="#874732" stroke-width="2"/>
            <!-- Piles of construction rubble -->
            <polygon points="240,420 380,270 520,420" fill="#E0E0E0"/>
            <polygon points="340,420 460,290 580,420" fill="#BDBDBD"/>
            <polygon points="180,420 280,330 400,420" fill="#9E9E9E"/>
            <rect x="440" y="360" width="70" height="30" fill="#FFB300" rx="3" transform="rotate(-15 440 360)"/>
        '''
    },
    {
        "filename": "tree_22.svg",
        "title": "Fallen Banyan Bough on Distribution Wires",
        "desc": "Heavy dead branch snapped in gale and weighing down 11kV lines",
        "badge": "IN PROGRESS",
        "badge_color": "#2E6FA7",
        "art": '''
            <rect x="40" y="120" width="720" height="340" fill="#E1DBD0" rx="6"/>
            <!-- High Tension Overhead Cables -->
            <line x1="40" y1="260" x2="760" y2="280" stroke="#212121" stroke-width="4"/>
            <line x1="40" y1="290" x2="760" y2="310" stroke="#212121" stroke-width="4"/>
            <!-- Heavy Brown Bough resting across them -->
            <path d="M 220 120 Q 360 220 540 330" stroke="#5D4037" stroke-width="28" stroke-linecap="round" fill="none"/>
            <path d="M 380 230 Q 480 180 560 190" stroke="#5D4037" stroke-width="14" stroke-linecap="round" fill="none"/>
            <circle cx="500" cy="190" r="30" fill="#3A7D5C" opacity="0.8"/>
            <circle cx="430" cy="270" r="35" fill="#3A7D5C" opacity="0.8"/>
        '''
    }
]

for item in ILLUSTRATIONS:
    svg_code = f'''<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 800 500" width="800" height="500">
  <!-- Subtle Paper Background Texture -->
  <rect width="100%" height="100%" fill="#FBF8F3"/>
  <rect x="15" y="15" width="770" height="470" fill="#FFFFFF" stroke="#1D2327" stroke-width="1.5" rx="4"/>
  
  <!-- Header Bar -->
  <rect x="15" y="15" width="770" height="70" fill="#F4EFE6" stroke="#1D2327" stroke-width="1.5"/>
  <text x="35" y="55" font-family="'Bricolage Grotesque', sans-serif" font-size="22" font-weight="700" fill="#1D2327">{item["title"]}</text>
  
  <!-- Rubber Stamp Badge -->
  <g transform="translate(620, 28) rotate(-2)">
    <rect x="0" y="0" width="135" height="34" fill="none" stroke="{item["badge_color"]}" stroke-width="2.5" rx="2"/>
    <text x="67" y="24" font-family="'JetBrains Mono', monospace" font-size="14" font-weight="800" fill="{item["badge_color"]}" text-anchor="middle" letter-spacing="1">{item["badge"]}</text>
  </g>
  
  <!-- Artwork Container -->
  {item["art"]}
  
  <!-- Footer Caption -->
  <rect x="15" y="445" width="770" height="40" fill="#FBF8F3" stroke="#E4DED3" stroke-width="1"/>
  <text x="35" y="470" font-family="'Public Sans', sans-serif" font-size="13" fill="#5B6469">{item["desc"]}</text>
  <text x="765" y="470" font-family="'JetBrains Mono', monospace" font-size="12" fill="#88929A" text-anchor="end">CivicFix Photo Record</text>
</svg>'''
    
    filepath = os.path.join(SEED_DIR, item["filename"])
    with open(filepath, "w", encoding="utf-8") as f:
        f.write(svg_code)

    # Also save as .jpg for any image tag expecting .jpg extension
    jpg_name = os.path.splitext(item["filename"])[0] + ".jpg"
    with open(os.path.join(SEED_DIR, jpg_name), "w", encoding="utf-8") as f:
        f.write(svg_code)

    print(f"Generated clean seed illustration: {item['filename']}")

# Write docs/CREDITS.md
credits_path = os.path.join("docs", "CREDITS.md")
with open(credits_path, "w", encoding="utf-8") as f:
    f.write("""# Photographic & Third-Party Library Credits

All visual assets and software dependencies in CivicFix follow strict academic and open-source standards.

## Seed Visual Assets (`public/seed/`)
Custom hand-crafted vector photography and illustrations designed specifically for CivicFix in SVG format, styled with authentic municipal textures, ink borders, and rubber-stamp status seals:

| File Name | Subject / Incident Description | Classification / Stamp |
|-----------|--------------------------------|------------------------|
| `hero_street.svg` / `.jpg` | Rajiv Chowk Urban Avenue with streetlights and zebra crossing | Hero Banner |
| `pothole_1_before.svg` / `.jpg` | Deep asphalt crater near Metro Gate 2 | Reported Issue (Terracotta) |
| `pothole_1_after.svg` / `.jpg` | Steam-rolled asphalt patch with new lane paint | Fixed Resolution (Forest Green) |
| `light_2_before.svg` / `.jpg` | Burnt sodium street fixture in dark alley | Reported Issue (Terracotta) |
| `light_2_after.svg` / `.jpg` | High-lumen LED luminaire illuminating walkway | Fixed Resolution (Forest Green) |
| `garbage_3_before.svg` / `.jpg` | Overflowing colony waste container | Reported Issue (Terracotta) |
| `garbage_3_after.svg` / `.jpg` | Sanitized dumpster with disinfected pavement | Fixed Resolution (Forest Green) |
| `water_4_before.svg` / `.jpg` | High-pressure drinking water main leak | Reported Issue (Terracotta) |
| `water_4_after.svg` / `.jpg` | Replaced gasket joint with dry sealed curb | Fixed Resolution (Forest Green) |
| `drain_5_before.svg` / `.jpg` | Missing storm drain grate in designated bike lane | Reported Issue (Terracotta) |
| `drain_5_after.svg` / `.jpg` | Heavy-duty cast iron anchored grate | Fixed Resolution (Forest Green) |
| `manhole_6.svg` / `.jpg` | Open sewer manhole with warning stick | Overdue (>7 Days) |
| `wires_7.svg` / `.jpg` | Exposed dangling 240V utility wires | In Progress (Steel Blue) |
| `debris_11.svg` / `.jpg` | Illegally dumped construction plaster and rubble | Reported Issue (Terracotta) |
| `tree_22.svg` / `.jpg` | Broken banyan limb resting on power cables | In Progress (Steel Blue) |

## Third-Party Open Source Software Libraries
- **cpp-httplib** (v0.18.0): Single-header C++ HTTP server and client library by Yuji Hirose (MIT License).
- **nlohmann/json** (v3.11.3): Single-header JSON parsing library for modern C++ by Niels Lohmann (MIT License).
- **SQLite3** (v3.45.1): Embeddable SQL relational database engine amalgamation (Public Domain).
- **PicoSHA2**: Single-file C++ SHA-256 implementation by okdshin (MIT License).
- **Leaflet & Leaflet.markercluster**: Open-source interactive map engine and clustering (BSD 2-Clause / MIT).
- **CARTO Positron**: Clean, high-legibility cartographic map tile style (CC BY 3.0 / OpenStreetMap contributors).
- **Chart.js**: HTML5 canvas data visualization library (MIT License).
- **Google Fonts**: Bricolage Grotesque, Public Sans, and JetBrains Mono (OFL Open Font License).
""")

print(f"Generated {credits_path} successfully.")
