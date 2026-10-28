import urllib.request
import json
import subprocess
import os
import uuid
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

# 1. Register a dedicated user
user_email = f"citizen_{uuid.uuid4().hex[:6]}@example.com"
code, reg = req_json('/api/register', 'POST', {'name': 'Dev Sharma', 'email': user_email, 'password': 'Password123!'})
token = reg.get('token') or reg.get('session_token')
user = reg.get('user')

# Upvote some issues so "Upvoted by me" has items
req_json('/api/issues/1/upvote', 'POST', token=token)
req_json('/api/issues/3/upvote', 'POST', token=token)
req_json('/api/issues/7/upvote', 'POST', token=token)

# Admin logs in and changes status on issue 1 so citizen gets notification
_, admin_login = req_json('/api/login', 'POST', {'email': 'admin@civicfix.local', 'password': 'Admin@123'})
admin_token = admin_login.get('token') or admin_login.get('session_token')

req_json('/api/admin/issues/1/status', 'PATCH', {'status': 'in_progress', 'note': 'Municipal crew has been dispatched to begin work.'}, token=admin_token)

# Small sleep to let notification queue process
time.sleep(0.5)

# Create a temporary bridge page that populates localStorage and navigates
bridge_html = f"""<!DOCTYPE html>
<html>
<body>
<script>
localStorage.setItem('civicfix_token', '{token}');
localStorage.setItem('civicfix_user', JSON.stringify({json.dumps(user)}));
window.location.href = window.location.hash.substring(1) || '/my-reports.html';
</script>
</body>
</html>"""

with open("public/auth_bridge.html", "w") as f:
    f.write(bridge_html)

targets = [
    ("my_reports_logged_in_1440.png", 1440, 1050, "http://localhost:8080/auth_bridge.html#/my-reports.html"),
    ("my_reports_logged_in_360.png", 360, 800, "http://localhost:8080/auth_bridge.html#/my-reports.html"),
    ("notifications_logged_in_1440.png", 1440, 950, "http://localhost:8080/auth_bridge.html#/notifications.html"),
    ("notifications_logged_in_360.png", 360, 800, "http://localhost:8080/auth_bridge.html#/notifications.html"),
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

if os.path.exists("public/auth_bridge.html"):
    os.remove("public/auth_bridge.html")

print("Logged in screenshots captured!")
