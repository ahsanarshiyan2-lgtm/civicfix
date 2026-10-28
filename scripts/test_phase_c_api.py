import urllib.request
import urllib.error
import json
import os

BASE_URL = "http://127.0.0.1:8080"

def get_auth_token():
    payload = json.dumps({"email": "rohit.sharma@example.com", "password": "Password123!"}).encode()
    req = urllib.request.Request(f"{BASE_URL}/api/login", data=payload, headers={"Content-Type": "application/json"})
    with urllib.request.urlopen(req) as resp:
        data = json.loads(resp.read().decode())
        return data["session_token"]

def make_multipart_body(fields, files):
    boundary = "----CivicFixBoundaryXYZ123"
    body = bytearray()
    for k, v in fields.items():
        body.extend(f"--{boundary}\r\n".encode())
        body.extend(f'Content-Disposition: form-data; name="{k}"\r\n\r\n'.encode())
        body.extend(f"{v}\r\n".encode())
    for k, (filename, content, mime) in files.items():
        body.extend(f"--{boundary}\r\n".encode())
        body.extend(f'Content-Disposition: form-data; name="{k}"; filename="{filename}"\r\n'.encode())
        body.extend(f'Content-Type: {mime}\r\n\r\n'.encode())
        body.extend(content)
        body.extend(b"\r\n")
    body.extend(f"--{boundary}--\r\n".encode())
    return bytes(body), f"multipart/form-data; boundary={boundary}"

def test_endpoint(name, req, expected_status):
    try:
        with urllib.request.urlopen(req) as resp:
            data = resp.read().decode()
            print(f"[PASS] {name} => HTTP {resp.status}")
            return resp.status, json.loads(data) if data else {}
    except urllib.error.HTTPError as e:
        data = e.read().decode()
        if e.code == expected_status:
            print(f"[PASS] {name} => HTTP {e.code} (Expected)")
            return e.code, json.loads(data) if data else {}
        else:
            print(f"[FAIL] {name} => HTTP {e.code} (Expected {expected_status}): {data}")
            return e.code, json.loads(data) if data else {}
    except Exception as e:
        print(f"[ERROR] {name} => {e}")
        return 0, {}

def run_all_tests():
    print("=== Testing Phase C Endpoints ===")
    token = get_auth_token()
    print("Obtained session token for Rohit Sharma:", token[:16] + "...")

    # 1. Nearby match (lat=28.6251, lng=77.2101, cat=5) near issue 6
    req = urllib.request.Request(f"{BASE_URL}/api/issues/nearby?lat=28.6251&lng=77.2101&category=5")
    status, res = test_endpoint("1. Nearby duplicate match (<=100m, same category)", req, 200)
    assert res.get("has_nearby") is True, "Expected has_nearby == True"
    print(f"   Matched {res['count']} issue(s). Closest: {res['issues'][0]['ticket_number']} at {res['issues'][0]['distance_meters']}m")

    # 2. Nearby without match (different category)
    req = urllib.request.Request(f"{BASE_URL}/api/issues/nearby?lat=28.6251&lng=77.2101&category=1")
    status, res = test_endpoint("2. Nearby without match (different category)", req, 200)
    assert res.get("has_nearby") is False, "Expected has_nearby == False"

    # 3. Nearby without match (far distance)
    req = urllib.request.Request(f"{BASE_URL}/api/issues/nearby?lat=28.7500&lng=77.4000&category=5")
    status, res = test_endpoint("3. Nearby without match (far location >100m)", req, 200)
    assert res.get("has_nearby") is False, "Expected has_nearby == False"

    # 4. POST /api/issues without token
    sample_jpg = b"\xFF\xD8\xFF\xE0\x00\x10JFIF\x00\x01\x01\x01\x00H\x00H\x00\x00\xFF\xDB\x00C\x00\xFF\xD9"
    fields = {
        "title": "Broken street pavement tile",
        "description": "Loose paver blocks tripping pedestrians near bus stop.",
        "category_id": "1",
        "latitude": "28.6300",
        "longitude": "77.2200",
        "address_text": "Connaught Place Radial 3",
        "area_name": "Connaught Place"
    }
    body, ctype = make_multipart_body(fields, {"photo": ("tile.jpg", sample_jpg, "image/jpeg")})
    req = urllib.request.Request(f"{BASE_URL}/api/issues", data=body, headers={"Content-Type": ctype})
    status, res = test_endpoint("4. POST /api/issues without auth token", req, 401)
    assert res.get("code") == "UNAUTHORIZED"

    # 5. POST /api/issues with invalid file type (.txt)
    body, ctype = make_multipart_body(fields, {"photo": ("report.txt", b"plain text content", "text/plain")})
    req = urllib.request.Request(f"{BASE_URL}/api/issues", data=body, headers={"Content-Type": ctype, "Authorization": f"Bearer {token}"})
    status, res = test_endpoint("5. POST /api/issues with invalid file type (.txt)", req, 400)
    assert res.get("code") == "INVALID_FILE_TYPE"

    # 6. POST /api/issues with file over 5 MB
    big_photo = b"X" * (5242880 + 1024)
    body, ctype = make_multipart_body(fields, {"photo": ("huge.jpg", big_photo, "image/jpeg")})
    req = urllib.request.Request(f"{BASE_URL}/api/issues", data=body, headers={"Content-Type": ctype, "Authorization": f"Bearer {token}"})
    status, res = test_endpoint("6. POST /api/issues with file > 5 MB", req, 400)
    assert res.get("code") == "FILE_TOO_LARGE"

    # 7. POST /api/issues with missing fields (empty title)
    bad_fields = dict(fields)
    bad_fields["title"] = ""
    body, ctype = make_multipart_body(bad_fields, {"photo": ("tile.jpg", sample_jpg, "image/jpeg")})
    req = urllib.request.Request(f"{BASE_URL}/api/issues", data=body, headers={"Content-Type": ctype, "Authorization": f"Bearer {token}"})
    status, res = test_endpoint("7. POST /api/issues with missing title", req, 400)
    assert res.get("code") == "MISSING_TITLE"

    # 8. POST /api/issues with invalid coordinates
    bad_coords = dict(fields)
    bad_coords["latitude"] = "142.5000"
    body, ctype = make_multipart_body(bad_coords, {"photo": ("tile.jpg", sample_jpg, "image/jpeg")})
    req = urllib.request.Request(f"{BASE_URL}/api/issues", data=body, headers={"Content-Type": ctype, "Authorization": f"Bearer {token}"})
    status, res = test_endpoint("8. POST /api/issues with invalid latitude (142.5)", req, 400)
    assert res.get("code") == "INVALID_COORDINATES"

    # 9. POST /api/issues valid submission
    sample_thumb = b"\xFF\xD8\xFF\xE0\x00\x10JFIF\x00\x01\x01\x01\x00H\x00H\x00\x00\xFF\xD9"
    body, ctype = make_multipart_body(fields, {
        "photo": ("paver_broken.jpg", sample_jpg, "image/jpeg"),
        "thumb": ("paver_broken_thumb.jpg", sample_thumb, "image/jpeg")
    })
    req = urllib.request.Request(f"{BASE_URL}/api/issues", data=body, headers={"Content-Type": ctype, "Authorization": f"Bearer {token}"})
    status, res = test_endpoint("9. POST /api/issues valid upload", req, 201)
    assert "ticket_number" in res, "Expected ticket_number in response"
    print(f"   Created Ticket: {res['ticket_number']} (ID: {res['id']}) - Status: {res['status']}")

    # 10. Verify created issue via GET /api/issues/:id
    issue_id = res['id']
    req = urllib.request.Request(f"{BASE_URL}/api/issues/{issue_id}")
    status, res = test_endpoint(f"10. GET /api/issues/{issue_id}", req, 200)
    print(f"   Verified Issue: {res.get('title')} | Images: {len(res.get('images', []))}")

    print("\nALL BACKEND PHASE C TESTS PASSED!")

if __name__ == "__main__":
    run_all_tests()
