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

async def capture_page(ws, url, width, height, output_filename):
    print(f"Capturing {url} at {width}x{height} -> {output_filename}...")
    # Set viewport
    await cdp_command(ws, "Emulation.setDeviceMetricsOverride", {
        "width": width,
        "height": height,
        "deviceScaleFactor": 1,
        "mobile": (width < 768)
    }, 10)
    
    # Navigate
    await cdp_command(ws, "Page.navigate", {"url": url}, 11)
    # Wait a bit for Leaflet and data fetching
    await asyncio.sleep(2.5)
    
    # Capture full screenshot or viewport
    result = await cdp_command(ws, "Page.captureScreenshot", {
        "format": "png",
        "captureBeyondViewport": False
    }, 12)
    
    img_data = base64.b64decode(result["result"]["data"])
    out_path = os.path.join(OUTPUT_DIR, output_filename)
    with open(out_path, "wb") as f:
        f.write(img_data)
    print(f"Saved {out_path} ({len(img_data)} bytes)")

async def check_console_and_capture():
    # 1. Start Edge process with remote debugging
    cmd = [
        EDGE_PATH,
        "--headless=new",
        "--remote-debugging-port=9222",
        "--disable-gpu",
        "--no-first-run",
        "--no-default-browser-check",
        "--user-data-dir=d:/project 0.1/build/temp_edge_profile",
        "about:blank"
    ]
    proc = subprocess.Popen(cmd)
    try:
        # Wait for port 9222 to open
        ws_url = None
        for _ in range(20):
            time.sleep(0.5)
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
            print("Failed to get WebSocket debugger URL from Edge")
            return
        
        print("Connected to Edge CDP at:", ws_url)
        async with websockets.connect(ws_url) as ws:
            # Capture home page at 360, 768, 1440
            await capture_page(ws, "http://localhost:8080/", 1440, 900, "home_1440.png")
            await capture_page(ws, "http://localhost:8080/", 768, 1024, "home_768.png")
            await capture_page(ws, "http://localhost:8080/", 360, 780, "home_360.png")

            # Capture login page at 1440 and 360
            await capture_page(ws, "http://localhost:8080/login.html", 1440, 900, "login_1440.png")
            await capture_page(ws, "http://localhost:8080/login.html", 360, 780, "login_360.png")

            # Capture register page at 1440 and 360
            await capture_page(ws, "http://localhost:8080/register.html", 1440, 900, "register_1440.png")
            await capture_page(ws, "http://localhost:8080/register.html", 360, 780, "register_360.png")

            # Check for console logs/errors
            print("Checking console messages...")
            await cdp_command(ws, "Console.enable", {}, 20)
            await cdp_command(ws, "Page.navigate", {"url": "http://localhost:8080/"}, 21)
            await asyncio.sleep(2)
            
            # Evaluate document state
            eval_res = await cdp_command(ws, "Runtime.evaluate", {
                "expression": "JSON.stringify({ title: document.title, cards: document.querySelectorAll('.card').length, pins: document.querySelectorAll('.custom-pin').length })"
            }, 22)
            print("Page Evaluation:", eval_res.get("result", {}).get("value"))

    finally:
        proc.terminate()
        try:
            proc.wait(timeout=3)
        except Exception:
            proc.kill()

if __name__ == "__main__":
    asyncio.run(check_console_and_capture())
