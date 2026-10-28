import subprocess
import time
import json
import base64
import os
import urllib.request
import asyncio
import websockets

EDGE_PATH = r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"
OUTPUT_DIR = r"d:\project 0.1\docs\screenshots"

os.makedirs(OUTPUT_DIR, exist_ok=True)

async def cdp_command(ws, method, params=None, msg_id=1):
    payload = {"id": msg_id, "method": method, "params": params or {}}
    await ws.send(json.dumps(payload))
    while True:
        resp = await ws.recv()
        data = json.loads(resp)
        if data.get("id") == msg_id:
            return data

async def capture_page(ws, url, width, height, output_filename, scroll_y=0):
    print(f"Capturing {url} at {width}x{height} (scroll={scroll_y}) -> {output_filename}...")
    await cdp_command(ws, "Emulation.setDeviceMetricsOverride", {
        "width": width,
        "height": height,
        "deviceScaleFactor": 1,
        "mobile": False
    }, 10)
    
    await cdp_command(ws, "Page.navigate", {"url": url}, 11)
    await asyncio.sleep(2.0)
    
    if scroll_y > 0:
        await cdp_command(ws, "Runtime.evaluate", {
            "expression": f"window.scrollTo(0, {scroll_y});"
        }, 13)
        await asyncio.sleep(0.5)
        
    result = await cdp_command(ws, "Page.captureScreenshot", {
        "format": "png",
        "captureBeyondViewport": False
    }, 12)
    
    img_data = base64.b64decode(result["result"]["data"])
    out_path = os.path.join(OUTPUT_DIR, output_filename)
    with open(out_path, "wb") as f:
        f.write(img_data)
    print(f"Saved {out_path} ({len(img_data)} bytes)")

async def main():
    profile_dir = r"d:\project 0.1\build\edge_profile_audit"
    os.makedirs(profile_dir, exist_ok=True)
    cmd = [
        EDGE_PATH,
        "--headless=new",
        "--remote-debugging-port=9223",
        "--disable-gpu",
        "--no-first-run",
        "--no-default-browser-check",
        f"--user-data-dir={profile_dir}",
        "about:blank"
    ]
    proc = subprocess.Popen(cmd)
    try:
        time.sleep(2.0)
        resp = urllib.request.urlopen("http://127.0.0.1:9223/json")
        targets = json.loads(resp.read().decode())
        ws_url = targets[0]["webSocketDebuggerUrl"]
        
        async with websockets.connect(ws_url, max_size=20*1024*1024) as ws:
            await cdp_command(ws, "Page.enable", {}, 1)
            
            # 1. Fullscreen index hero at 1920x1080
            await capture_page(ws, "http://localhost:8080/", 1920, 1080, "fullscreen_hero_1920.png", scroll_y=0)
            
            # 2. Contact page with gap verification
            await capture_page(ws, "http://localhost:8080/contact.html", 1440, 900, "contact_gap_verified.png", scroll_y=250)
            
            # 3. About page with gap verification
            await capture_page(ws, "http://localhost:8080/about.html", 1440, 900, "about_gap_verified.png", scroll_y=200)
            
            # 4. FAQ page screenshot to verify no banner and clean navbar
            await capture_page(ws, "http://localhost:8080/faq.html", 1440, 900, "faq_verified_1440.png", scroll_y=0)
            
    finally:
        proc.kill()

if __name__ == '__main__':
    asyncio.run(main())
