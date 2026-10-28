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

def post_multipart(path, token, fields, files, method='POST'):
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
    
    req = urllib.request.Request(BASE_URL + path, data=body, method=method)
    req.add_header('Content-Type', f'multipart/form-data; boundary={boundary}')
    if token:
        req.add_header('Authorization', f'Bearer {token}')
        
    try:
        with urllib.request.urlopen(req) as resp:
            return resp.getcode(), json.loads(resp.read().decode('utf-8'))
    except urllib.error.HTTPError as e:
        return e.code, json.loads(e.read().decode('utf-8'))

def main():
    print("==================================================")
    print("  CIVICFIX FULL END-TO-END FLOW VERIFICATION      ")
    print("==================================================")

    # Step 0: Record initial scoreboard state
    code, init_stats = req_json('/api/stats/public', 'GET')
    assert code == 200
    init_total_fixed = init_stats['total_fixed']
    print(f"[STEP 0] Initial Scoreboard: Fixed = {init_total_fixed}, Fix Rate = {init_stats['fix_rate_percent']}%")

    # Step 1: Register citizen
    citizen_email = f"citizen_{uuid.uuid4().hex[:6]}@example.com"
    code, reg = req_json('/api/register', 'POST', {'name': 'Ravi Shankar', 'email': citizen_email, 'password': 'Password123!'})
    assert code == 201
    citizen_token = reg.get('token') or reg.get('session_token')
    print(f"[STEP 1] Citizen Registered: {citizen_email} (Token: {citizen_token[:8]}...)")

    # Step 2: Report issue with photo
    dummy_png = b'\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR\x00\x00\x00\x01\x00\x00\x00\x01\x08\x06\x00\x00\x00\x1f\x15c4\x00\x00\x00\nIDATx\x9cc\x00\x01\x00\x00\x05\x00\x01\r\n-\xb4\x00\x00\x00\x00IEND\xaeB`\x82'
    fields = {
        'title': 'Dangerous exposed water pipe',
        'description': 'Main supply pipe broken, flooding pedestrian pavement.',
        'category_id': '4',
        'latitude': '28.6250',
        'longitude': '77.2150',
        'address_text': 'Barakhamba Road, New Delhi',
        'area_name': 'Connaught Place'
    }
    code, rep_res = post_multipart('/api/issues', citizen_token, fields, {'photo': ('broken_pipe.png', dummy_png, 'image/png')})
    assert code == 201
    issue_id = rep_res['id']
    ticket = rep_res['ticket_number']
    print(f"[STEP 2] Issue Reported: {ticket} (ID: {issue_id}, Status: {rep_res['status']})")

    # Step 3: Upvote issue
    code, upvote_res = req_json(f'/api/issues/{issue_id}/upvote', 'POST', token=citizen_token)
    assert code == 200 and upvote_res['upvoted'] is True
    print(f"[STEP 3] Issue Upvoted: {ticket} (New Vote Count: {upvote_res['upvote_count']})")

    # Step 4: Admin Login
    code, admin_login = req_json('/api/login', 'POST', {'email': 'admin@civicfix.local', 'password': 'Admin@123'})
    assert code == 200
    admin_token = admin_login.get('token') or admin_login.get('session_token')
    print(f"[STEP 4] Admin Logged In: admin@civicfix.local")

    # Step 5: Admin marks In Progress with note
    code, prog_res = req_json(f'/api/admin/issues/{issue_id}/status', 'PATCH', {
        'status': 'in_progress',
        'note': 'Delhi Jal Board maintenance crew unit 3 dispatched to site.'
    }, token=admin_token)
    assert code == 200 and prog_res['status'] == 'in_progress'
    print(f"[STEP 5] Admin Marked In Progress: Note = '{prog_res['note']}'")

    # Step 6: Admin marks Fixed with after photo
    after_png = b'\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR\x00\x00\x00\x01\x00\x00\x00\x01\x08\x06\x00\x00\x00\x1f\x15c4\x00\x00\x00\nIDATx\x9cc\x00\x01\x00\x00\x05\x00\x01\r\n-\xb4\x00\x00\x00\x00IEND\xaeB`\x82'
    code, fix_res = post_multipart(
        f'/api/admin/issues/{issue_id}/status',
        admin_token,
        {'status': 'fixed', 'note': 'New cast iron junction installed and pressure tested.'},
        {'after_photo': ('fixed_pipe.png', after_png, 'image/png')},
        method='PATCH'
    )
    assert code == 200 and fix_res['status'] == 'fixed'
    print(f"[STEP 6] Admin Marked Fixed with After Photo: Note = '{fix_res['note']}'")

    # Step 7: Notification delivered to citizen subscriber
    time.sleep(0.5)
    code, notifs = req_json('/api/notifications', 'GET', token=citizen_token)
    assert code == 200
    assert len(notifs['notifications']) > 0
    latest_msg = notifs['notifications'][0]['message']
    print(f"[STEP 7] Notification Verified: '{latest_msg}' (Unread Count: {notifs['unread_count']})")
    assert "Fixed" in latest_msg and ticket in latest_msg

    # Step 8: Scoreboard updates
    code, updated_stats = req_json('/api/stats/public', 'GET')
    assert code == 200
    new_total_fixed = updated_stats['total_fixed']
    print(f"[STEP 8] Scoreboard Updated: Fixed was {init_total_fixed} -> now {new_total_fixed} (Fix Rate: {updated_stats['fix_rate_percent']}%)")
    assert new_total_fixed == init_total_fixed + 1

    # Step 9: Verify issue detail contains both images and before/after slider readiness
    code, detail = req_json(f'/api/issues/{issue_id}', 'GET', token=citizen_token)
    assert code == 200
    assert detail['status'] == 'fixed'
    assert len(detail['images']) >= 2
    has_report_img = any(img['kind'] == 'report' for img in detail['images'])
    has_fixed_img = any(img['kind'] == 'fixed' for img in detail['images'])
    assert has_report_img and has_fixed_img
    print(f"[STEP 9] Issue Detail Verified: Has Report Image = {has_report_img}, Has After Image = {has_fixed_img}")

    print("\n==================================================")
    print("  FULL END-TO-END WORKFLOW PASSED 100% CLEANLY!   ")
    print("==================================================")

if __name__ == '__main__':
    main()
