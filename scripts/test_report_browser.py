import subprocess
import time
import json
import base64
import os
import urllib.request
import asyncio
import websockets

EDGE_PATH = r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"
OUTPUT_DIR = r"D:\project 0.1\docs\screenshots"
os.makedirs(OUTPUT_DIR, exist_ok=True)

msg_counter = 0

async def cdp_command(ws, method, params=None):
    global msg_counter
    msg_counter += 1
    mid = msg_counter
    payload = {"id": mid, "method": method, "params": params or {}}
    await ws.send(json.dumps(payload))
    while True:
        resp = await ws.recv()
        data = json.loads(resp)
        if data.get("id") == mid:
            return data

async def capture_screenshot(ws, output_filename):
    res = await cdp_command(ws, "Page.captureScreenshot", {"format": "png"})
    img_data = base64.b64decode(res["result"]["data"])
    out_path = os.path.join(OUTPUT_DIR, output_filename)
    with open(out_path, "wb") as f:
        f.write(img_data)
    print(f"Captured {output_filename} ({len(img_data)} bytes)")

async def set_viewport(ws, w, h):
    await cdp_command(ws, "Emulation.setDeviceMetricsOverride", {
        "width": w,
        "height": h,
        "deviceScaleFactor": 1,
        "mobile": (w < 768)
    })

async def run_browser_wizard():
    print("Starting Edge in headless remote debugging mode...")
    cmd = [
        EDGE_PATH,
        "--headless=new",
        "--remote-debugging-port=9222",
        "--disable-gpu",
        "--no-first-run",
        "--no-default-browser-check",
        "--user-data-dir=d:/project 0.1/build/temp_edge_wizard_profile",
        "about:blank"
    ]
    proc = subprocess.Popen(cmd)

    try:
        # Wait for debugging port
        ws_url = None
        for _ in range(25):
            time.sleep(0.4)
            try:
                req = urllib.request.urlopen("http://127.0.0.1:9222/json")
                targets = json.loads(req.read().decode())
                if targets:
                    ws_url = targets[0].get("webSocketDebuggerUrl")
                    if ws_url:
                        break
            except Exception:
                pass

        if not ws_url:
            print("Failed to connect to Edge CDP.")
            return

        print("Connected to Edge at:", ws_url)
        async with websockets.connect(ws_url, max_size=20000000) as ws:
            # Enable DOM, Page, Runtime
            await cdp_command(ws, "Page.enable")
            await cdp_command(ws, "Runtime.enable")

            # 1. Login first via API to get active session token
            login_req = urllib.request.Request(
                "http://127.0.0.1:8080/api/login",
                data=json.dumps({"email": "rohit.sharma@example.com", "password": "Password123!"}).encode(),
                headers={"Content-Type": "application/json"}
            )
            with urllib.request.urlopen(login_req) as resp:
                auth_data = json.loads(resp.read().decode())
                token = auth_data["session_token"]
                user_json = json.dumps(auth_data["user"])

            # 2. Navigate to report page
            await cdp_command(ws, "Page.navigate", {"url": "http://localhost:8080/report.html"})
            await asyncio.sleep(1.5)

            # Set localStorage token and user
            inject_auth_js = f"""
            localStorage.setItem('civicfix_token', '{token}');
            localStorage.setItem('civicfix_user', '{user_json}');
            """
            await cdp_command(ws, "Runtime.evaluate", {"expression": inject_auth_js})

            # Reload to sync layout header
            await cdp_command(ws, "Page.navigate", {"url": "http://localhost:8080/report.html"})
            await asyncio.sleep(1.5)

            # --- SCREENSHOT: STEP 1 (1440px Desktop & 360px Mobile) ---
            print("Capturing Step 1...")
            await set_viewport(ws, 1440, 1000)
            await asyncio.sleep(0.5)
            await capture_screenshot(ws, "report_step1_1440.png")

            await set_viewport(ws, 360, 900)
            await asyncio.sleep(0.5)
            await capture_screenshot(ws, "report_step1_360.png")

            # --- SELECT CATEGORY 5 (Open Drains & Sewage) AND GO TO STEP 2 ---
            print("Selecting category and moving to Step 2...")
            await set_viewport(ws, 1440, 1100)
            await cdp_command(ws, "Runtime.evaluate", {
                "expression": """
                document.querySelector('.cat-picker-btn[data-category="5"]').click();
                document.getElementById('btn-to-step-2').click();
                """
            })
            await asyncio.sleep(2.0)

            # Trigger duplicate check by placing pin near Connaught Place issue (28.6251, 77.2101)
            await cdp_command(ws, "Runtime.evaluate", {
                "expression": """
                if (window.reportMarker) {
                    window.reportMarker.setLatLng([28.6251, 77.2101]);
                }
                """
            })
            await asyncio.sleep(1.5)

            # --- SCREENSHOT: STEP 2 (1440px & 360px) ---
            print("Capturing Step 2 (Location + Duplicate Warning)...")
            await set_viewport(ws, 1440, 1200)
            await asyncio.sleep(0.5)
            await capture_screenshot(ws, "report_step2_1440.png")

            await set_viewport(ws, 360, 1200)
            await asyncio.sleep(0.5)
            await capture_screenshot(ws, "report_step2_360.png")

            # --- PROCEED TO STEP 3: DETAILS & PHOTO ---
            print("Proceeding to Step 3...")
            await set_viewport(ws, 1440, 1300)
            await cdp_command(ws, "Runtime.evaluate", {
                "expression": """
                document.getElementById('btn-to-step-3').click();
                document.getElementById('title').value = "Cracked stone drain cover near bus stop";
                document.getElementById('title').dispatchEvent(new Event('input'));
                document.getElementById('description').value = "Heavy delivery truck backed over the storm drain and cracked the slab in half. Deep hole now open right on pedestrian walkway.";
                document.getElementById('description').dispatchEvent(new Event('input'));
                """
            })
            await asyncio.sleep(0.5)

            # Create a 1x1 base64 canvas image to simulate photo upload
            simulate_photo_js = """
            (function() {
                const canvas = document.createElement('canvas');
                canvas.width = 800;
                canvas.height = 600;
                const ctx = canvas.getContext('2d');
                ctx.fillStyle = '#E2DDD5';
                ctx.fillRect(0, 0, 800, 600);
                ctx.fillStyle = '#B5361E';
                ctx.font = 'bold 36px sans-serif';
                ctx.fillText('CivicFix Issue Verification Photo', 80, 300);

                canvas.toBlob(blob => {
                    const file = new File([blob], 'cracked_drain.jpg', { type: 'image/jpeg' });
                    const dt = new DataTransfer();
                    dt.items.add(file);
                    const input = document.getElementById('photo-input');
                    input.files = dt.files;
                    input.dispatchEvent(new Event('change', { bubbles: true }));
                }, 'image/jpeg', 0.9);
            })();
            """
            await cdp_command(ws, "Runtime.evaluate", {"expression": simulate_photo_js})
            await asyncio.sleep(1.5)

            # --- SCREENSHOT: STEP 3 (1440px & 360px) ---
            print("Capturing Step 3 (Details + Compression Preview)...")
            await set_viewport(ws, 1440, 1400)
            await asyncio.sleep(0.5)
            await capture_screenshot(ws, "report_step3_1440.png")

            await set_viewport(ws, 360, 1400)
            await asyncio.sleep(0.5)
            await capture_screenshot(ws, "report_step3_360.png")

            # --- SUBMIT REPORT ---
            print("Submitting report...")
            await cdp_command(ws, "Runtime.evaluate", {
                "expression": """
                document.getElementById('btn-submit-report').click();
                """
            })
            await asyncio.sleep(2.5)

            # --- SCREENSHOT: SUCCESS SCREEN (1440px & 360px) ---
            print("Capturing Success Screen...")
            await set_viewport(ws, 1440, 1000)
            await asyncio.sleep(0.5)
            await capture_screenshot(ws, "report_success_1440.png")

            await set_viewport(ws, 360, 900)
            await asyncio.sleep(0.5)
            await capture_screenshot(ws, "report_success_360.png")

            # Check for console errors
            eval_res = await cdp_command(ws, "Runtime.evaluate", {
                "expression": """
                JSON.stringify({
                    ticket: document.getElementById('success-ticket-number') ? document.getElementById('success-ticket-number').textContent.trim() : null,
                    draftLeft: localStorage.getItem('civicfix_report_draft')
                })
                """
            })
            print("Wizard Final State:", eval_res.get("result", {}).get("value"))

    finally:
        proc.terminate()
        try:
            proc.wait(timeout=3)
        except Exception:
            proc.kill()

if __name__ == "__main__":
    asyncio.run(run_browser_wizard())
