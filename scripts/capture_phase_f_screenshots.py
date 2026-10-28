import urllib.request
import json
import subprocess
import os
import time

EDGE = r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"
OUT_DIR = r"D:\project 0.1\docs\screenshots"

def req_json(path, method='GET', data=None, token=None):
    url = "http://localhost:8080" + path
    headers = {}
    body = None
    if data is not None:
        headers['Content-Type'] = 'application/json'
        body = json.dumps(data).encode('utf-8')
    if token:
        headers['Authorization'] = f'Bearer {token}'
        
    req = urllib.request.Request(url, data=body, headers=headers, method=method)
    try:
        with urllib.request.urlopen(req) as resp:
            return resp.getcode(), json.loads(resp.read().decode('utf-8'))
    except urllib.error.HTTPError as e:
        return e.code, json.loads(e.read().decode('utf-8'))

# 1. Login as Admin
code, admin_login = req_json('/api/login', 'POST', {'email': 'admin@civicfix.local', 'password': 'Admin@123'})
admin_token = admin_login.get('token') or admin_login.get('session_token')
admin_user = admin_login.get('user')

# Create temporary auth bridge page for Admin
bridge_admin_html = f"""<!DOCTYPE html>
<html>
<body>
<script>
localStorage.setItem('civicfix_token', '{admin_token}');
localStorage.setItem('civicfix_user', JSON.stringify({json.dumps(admin_user)}));
window.location.href = window.location.hash.substring(1) || '/admin.html';
</script>
</body>
</html>"""

with open("public/auth_admin_bridge.html", "w") as f:
    f.write(bridge_admin_html)

# Create clear storage bridge page for Non-Admin
bridge_clean_html = """<!DOCTYPE html>
<html>
<body>
<script>
localStorage.removeItem('civicfix_token');
localStorage.removeItem('civicfix_user');
window.location.href = window.location.hash.substring(1) || '/admin.html';
</script>
</body>
</html>"""

with open("public/clean_bridge.html", "w") as f:
    f.write(bridge_clean_html)

targets = [
    ("admin_1440.png", 1440, 1050, "http://localhost:8080/auth_admin_bridge.html#/admin.html"),
    ("admin_360.png", 360, 800, "http://localhost:8080/auth_admin_bridge.html#/admin.html"),
    ("admin_gate_1440.png", 1440, 750, "http://localhost:8080/clean_bridge.html#/admin.html"),
    ("stats_1440.png", 1440, 1150, "http://localhost:8080/stats.html"),
    ("stats_360.png", 360, 950, "http://localhost:8080/stats.html"),
]

for filename, w, h, url in targets:
    out_file = os.path.join(OUT_DIR, filename)
    print(f"Capturing {filename} ({w}x{h}) from {url}...")
    cmd = [
        EDGE,
        "--headless=new",
        "--disable-gpu",
        "--virtual-time-budget=3000",
        f"--window-size={w},{h}",
        f"--screenshot={out_file}",
        url
    ]
    subprocess.run(cmd, capture_output=True, text=True)
    print(f"Saved {filename}")

for temp_bridge in ["public/auth_admin_bridge.html", "public/clean_bridge.html"]:
    if os.path.exists(temp_bridge):
        os.remove(temp_bridge)

print("\nAll Phase F Screenshots captured successfully!")
