import urllib.request
import urllib.parse
import json
import uuid
import os
import time

BASE_URL = "http://localhost:8080"

def req_json(path, method='GET', data=None, token=None):
    url = BASE_URL + path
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

def post_multipart(path, token, fields, files):
    boundary = uuid.uuid4().hex
    body = bytearray()
    
    for k, v in fields.items():
        body.extend(f"--{boundary}\r\n".encode('utf-8'))
        body.extend(f'Content-Disposition: form-data; name="{k}"\r\n\r\n'.encode('utf-8'))
        body.extend(f"{v}\r\n".encode('utf-8'))
        
    for k, (fname, content, ctype) in files.items():
        body.extend(f"--{boundary}\r\n".encode('utf-8'))
        body.extend(f'Content-Disposition: form-data; name="{k}"; filename="{fname}"\r\n'.encode('utf-8'))
        body.extend(f"Content-Type: {ctype}\r\n\r\n".encode('utf-8'))
        body.extend(content)
        body.extend(b"\r\n")
        
    body.extend(f"--{boundary}--\r\n".encode('utf-8'))
    
    req = urllib.request.Request(BASE_URL + path, data=body, method='POST')
    req.add_header('Content-Type', f'multipart/form-data; boundary={boundary}')
    if token:
        req.add_header('Authorization', f'Bearer {token}')
        
    try:
        with urllib.request.urlopen(req) as resp:
            return resp.getcode(), json.loads(resp.read().decode('utf-8'))
    except urllib.error.HTTPError as e:
        return e.code, json.loads(e.read().decode('utf-8'))

def register_user(name, email, password):
    code, res = req_json('/api/register', 'POST', {'name': name, 'email': email, 'password': password})
    return res.get('token') or res.get('session_token')

def login_user(email, password):
    code, res = req_json('/api/login', 'POST', {'email': email, 'password': password})
    return res.get('token') or res.get('session_token')

def main():
    print("==================================================")
    print("  CIVICFIX PHASE F INTEGRATION TEST SUITE         ")
    print("==================================================")

    # 1. Setup tokens
    citizen_email = f"citizen_{uuid.uuid4().hex[:6]}@example.com"
    citizen_token = register_user("Meera Kapoor", citizen_email, "Password123!")
    assert citizen_token, "Citizen registration failed"

    admin_token = login_user("admin@civicfix.local", "Admin@123")
    assert admin_token, "Admin login failed"

    # --- TEST GROUP 1: Public Extended Stats ---
    print("\n--- Test Group 1: Extended Public Stats ---")
    code, stats = req_json("/api/stats/public", 'GET')
    print(f"[TEST 1] GET /api/stats/public -> {code}")
    assert code == 200
    assert "total_reported" in stats
    assert "total_fixed" in stats
    assert "fix_rate_percent" in stats
    assert "avg_days_to_fix" in stats
    assert "issues_per_week" in stats and isinstance(stats["issues_per_week"], list)
    assert "issues_per_category" in stats and isinstance(stats["issues_per_category"], list)
    assert "area_scoreboard" in stats and isinstance(stats["area_scoreboard"], list)
    assert "total_overdue" in stats
    assert "overdue_days" in stats
    print(f"         Reported: {stats['total_reported']}, Fixed: {stats['total_fixed']}, "
          f"Fix Rate: {stats['fix_rate_percent']}%, Overdue: {stats['total_overdue']}")

    # --- TEST GROUP 2: Contact Form ---
    print("\n--- Test Group 2: Contact Messages ---")
    # Missing name
    code, c_err1 = req_json("/api/contact", 'POST', {'name': '', 'email': 'test@example.com', 'message': 'Hello'})
    print(f"[TEST 2] POST /api/contact (missing name) -> {code}, code={c_err1.get('code')}")
    assert code == 400 and c_err1.get('code') == 'MISSING_NAME'

    # Bad email
    code, c_err2 = req_json("/api/contact", 'POST', {'name': 'Arjun', 'email': 'not-an-email', 'message': 'Hello'})
    print(f"[TEST 3] POST /api/contact (bad email) -> {code}, code={c_err2.get('code')}")
    assert code == 400 and c_err2.get('code') == 'INVALID_EMAIL'

    # Valid message
    unique_msg = f"CivicFix enquiry from Meera - {uuid.uuid4().hex[:8]}"
    code, c_ok = req_json("/api/contact", 'POST', {'name': 'Meera Kapoor', 'email': citizen_email, 'message': unique_msg})
    print(f"[TEST 4] POST /api/contact (valid) -> {code}, success={c_ok.get('success')}, id={c_ok.get('id')}")
    assert code == 201 and c_ok.get('success') is True

    # --- TEST GROUP 3: Admin Role Protection on All Admin Routes ---
    print("\n--- Test Group 3: Admin Auth & Role Enforcement ---")
    # GET /api/admin/stats
    code, _ = req_json("/api/admin/stats", 'GET')
    print(f"[TEST 5a] GET /api/admin/stats (no token) -> {code}")
    assert code == 401

    code, _ = req_json("/api/admin/stats", 'GET', token=citizen_token)
    print(f"[TEST 5b] GET /api/admin/stats (citizen token) -> {code}")
    assert code == 403

    code, adm_stats = req_json("/api/admin/stats", 'GET', token=admin_token)
    print(f"[TEST 5c] GET /api/admin/stats (admin token) -> {code}, total_issues={adm_stats.get('total_issues')}")
    assert code == 200
    assert "total_flagged" in adm_stats
    assert "total_overdue" in adm_stats
    assert "total_messages" in adm_stats

    # GET /api/admin/flagged
    code, _ = req_json("/api/admin/flagged", 'GET')
    print(f"[TEST 6a] GET /api/admin/flagged (no token) -> {code}")
    assert code == 401

    code, _ = req_json("/api/admin/flagged", 'GET', token=citizen_token)
    print(f"[TEST 6b] GET /api/admin/flagged (citizen token) -> {code}")
    assert code == 403

    code, flagged_res = req_json("/api/admin/flagged", 'GET', token=admin_token)
    print(f"[TEST 6c] GET /api/admin/flagged (admin token) -> {code}, flagged_count={flagged_res.get('total')}")
    assert code == 200

    # GET /api/admin/messages
    code, _ = req_json("/api/admin/messages", 'GET')
    print(f"[TEST 7a] GET /api/admin/messages (no token) -> {code}")
    assert code == 401

    code, _ = req_json("/api/admin/messages", 'GET', token=citizen_token)
    print(f"[TEST 7b] GET /api/admin/messages (citizen token) -> {code}")
    assert code == 403

    code, msgs_res = req_json("/api/admin/messages", 'GET', token=admin_token)
    print(f"[TEST 7c] GET /api/admin/messages (admin token) -> {code}, total_msgs={msgs_res.get('total')}")
    assert code == 200
    assert any(m['message'] == unique_msg for m in msgs_res['messages']), "Contact message not found in admin inbox"

    # --- TEST GROUP 4: Issue Deletion Lifecycle (Database, Quadtree, Trie, Files) ---
    print("\n--- Test Group 4: Issue Deletion Lifecycle & DS Synchronization ---")
    
    # 1. Create a temporary issue with an image
    dummy_png = b'\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR\x00\x00\x00\x01\x00\x00\x00\x01\x08\x06\x00\x00\x00\x1f\x15c4\x00\x00\x00\nIDATx\x9cc\x00\x01\x00\x00\x05\x00\x01\r\n-\xb4\x00\x00\x00\x00IEND\xaeB`\x82'
    unique_keyword = f"ZylonSpamPothole{uuid.uuid4().hex[:4]}"
    create_fields = {
        'title': f"{unique_keyword} dangerous crater",
        'description': "Spam test issue that should be flagged and permanently deleted by admin.",
        'category_id': '1',
        'latitude': '28.6145',
        'longitude': '77.2100',
        'address_text': 'Ashoka Road, New Delhi',
        'area_name': 'Connaught Place'
    }
    code, create_res = post_multipart('/api/issues', citizen_token, create_fields, {'photo': ('spam_crater.png', dummy_png, 'image/png')})
    print(f"[TEST 8] Create temporary issue -> {code}, ticket={create_res.get('ticket_number')}")
    assert code == 201
    temp_issue_id = create_res.get('id') or create_res.get('issue_id')
    ticket_num = create_res.get('ticket_number')

    # Verify image was saved on disk
    code, issue_detail = req_json(f"/api/issues/{temp_issue_id}", 'GET', token=citizen_token)
    assert code == 200 and len(issue_detail['images']) > 0
    img_path_rel = issue_detail['images'][0]['file_path'].lstrip('/')
    public_img_path = os.path.join("public", img_path_rel)
    print(f"         Saved image file: {public_img_path} (exists = {os.path.exists(public_img_path)})")
    assert os.path.exists(public_img_path), "Uploaded image missing from disk"

    # Flag as spam
    code, flag_res = req_json(f"/api/issues/{temp_issue_id}/flag", 'POST', token=citizen_token)
    assert code == 200 and flag_res['flagged'] is True

    # Verify presence in Trie (autocomplete)
    code, suggs_res = req_json(f"/api/search/suggest?q={unique_keyword[:6].lower()}", 'GET')
    suggs = suggs_res.get('suggestions', [])
    print(f"[TEST 9] Trie autocomplete before delete: found {len(suggs)} suggestions for '{unique_keyword[:6].lower()}'")
    assert any(s['id'] == temp_issue_id for s in suggs), "Trie does not contain temp issue"

    # Verify presence in Quadtree (map query)
    code, map_res = req_json("/api/issues/map?minLat=28.60&maxLat=28.63&minLng=77.20&maxLng=77.23", 'GET')
    map_pins = map_res.get('issues', [])
    print(f"[TEST 10] Quadtree map range query before delete: found {len(map_pins)} pins")
    assert any(p['id'] == temp_issue_id for p in map_pins), "Quadtree does not contain temp issue"

    # Check DELETE permissions
    code, _ = req_json(f"/api/admin/issues/{temp_issue_id}", 'DELETE')
    print(f"[TEST 11a] DELETE /api/admin/issues/{temp_issue_id} (no token) -> {code}")
    assert code == 401

    code, _ = req_json(f"/api/admin/issues/{temp_issue_id}", 'DELETE', token=citizen_token)
    print(f"[TEST 11b] DELETE /api/admin/issues/{temp_issue_id} (citizen token) -> {code}")
    assert code == 403

    # Execute DELETE as admin
    code, del_res = req_json(f"/api/admin/issues/{temp_issue_id}", 'DELETE', token=admin_token)
    print(f"[TEST 11c] DELETE /api/admin/issues/{temp_issue_id} (admin token) -> {code}, success={del_res.get('success')}")
    assert code == 200 and del_res.get('success') is True

    # 1. Verify gone from database
    code, _ = req_json(f"/api/issues/{temp_issue_id}", 'GET', token=citizen_token)
    print(f"[TEST 12] GET /api/issues/{temp_issue_id} after delete -> {code} (Expect 404)")
    assert code == 404

    # 2. Verify gone from Quadtree map query
    code, map_pins_after_res = req_json("/api/issues/map?minLat=28.60&maxLat=28.63&minLng=77.20&maxLng=77.23", 'GET')
    map_pins_after = map_pins_after_res.get('issues', [])
    print(f"[TEST 13] Quadtree map range query after delete: contains temp issue = {any(p['id'] == temp_issue_id for p in map_pins_after)}")
    assert not any(p['id'] == temp_issue_id for p in map_pins_after), "Quadtree still returned deleted issue!"

    # 3. Verify gone from Trie autocomplete
    code, suggs_after_res = req_json(f"/api/search/suggest?q={unique_keyword[:6].lower()}", 'GET')
    suggs_after = suggs_after_res.get('suggestions', [])
    print(f"[TEST 14] Trie autocomplete after delete: contains temp issue = {any(s['id'] == temp_issue_id for s in suggs_after)}")
    assert not any(s['id'] == temp_issue_id for s in suggs_after), "Trie still returned deleted issue!"

    # 4. Verify physical files were deleted from disk
    time.sleep(0.1)
    file_still_exists = os.path.exists(public_img_path)
    print(f"[TEST 15] File deletion check: {public_img_path} exists = {file_still_exists}")
    assert not file_still_exists, "Physical file was not deleted from disk!"

    print("\n==================================================")
    print("  ALL 15 PHASE F BACKEND TESTS PASSED CLEANLY!    ")
    print("==================================================")

if __name__ == '__main__':
    main()
