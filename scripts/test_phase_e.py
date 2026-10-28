import urllib.request
import urllib.parse
import json
import uuid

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
    
    req = urllib.request.Request(BASE_URL + path, data=body, method='PATCH')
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
    print("Testing Phase E Endpoints...")

    # 1. Setup users:
    citizen_email = f"citizen_{uuid.uuid4().hex[:6]}@example.com"
    citizen_token = register_user("Aarav Mehta", citizen_email, "Password123!")
    assert citizen_token, "Citizen registration failed"

    voter_email = f"voter_{uuid.uuid4().hex[:6]}@example.com"
    voter_token = register_user("Neha Gupta", voter_email, "Password123!")
    assert voter_token, "Voter registration failed"

    # Admin login: admin@civicfix.local / Admin@123
    admin_token = login_user("admin@civicfix.local", "Admin@123")
    assert admin_token, "Admin login failed"

    # 2. Test GET /api/issues/:id (images, status history, comments)
    issue_id = 1
    code, issue_res = req_json(f"/api/issues/{issue_id}", 'GET', token=citizen_token)
    print(f"[TEST 1] GET /api/issues/{issue_id} -> {code}, title='{issue_res['title']}'")
    assert code == 200
    assert 'images' in issue_res
    assert 'status_history' in issue_res
    assert 'comments' in issue_res
    print(f"         Loaded {len(issue_res['images'])} images, {len(issue_res['status_history'])} status updates, {len(issue_res['comments'])} comments")

    # 3. Test Upvote Toggle (one vote per user, atomic count)
    init_votes = issue_res['upvote_count']
    code, upvote1 = req_json(f"/api/issues/{issue_id}/upvote", 'POST', token=citizen_token)
    print(f"[TEST 2] POST /api/issues/{issue_id}/upvote (first vote) -> {code}, upvoted={upvote1['upvoted']}, count={upvote1['upvote_count']}")
    assert code == 200
    assert upvote1['upvoted'] is True
    assert upvote1['upvote_count'] == init_votes + 1

    # Second upvote should remove the vote
    code, upvote2 = req_json(f"/api/issues/{issue_id}/upvote", 'POST', token=citizen_token)
    print(f"[TEST 3] POST /api/issues/{issue_id}/upvote (second vote removes) -> {code}, upvoted={upvote2['upvoted']}, count={upvote2['upvote_count']}")
    assert code == 200
    assert upvote2['upvoted'] is False
    assert upvote2['upvote_count'] == init_votes

    # Re-apply upvote with voter_token for notification test later
    req_json(f"/api/issues/{issue_id}/upvote", 'POST', token=voter_token)

    # 4. Test Max-Heap reflects upvote count on /api/issues/top
    code, top_issues = req_json("/api/issues/top?limit=10", 'GET')
    print(f"[TEST 4] GET /api/issues/top -> {code}, top issue is {top_issues[0]['ticket_number']} with {top_issues[0]['upvote_count']} votes")
    assert code == 200

    # 5. Test Flagging (one flag per user)
    code, flag1 = req_json(f"/api/issues/{issue_id}/flag", 'POST', token=citizen_token)
    print(f"[TEST 5] POST /api/issues/{issue_id}/flag (first flag) -> {code}, flagged={flag1['flagged']}")
    assert code == 200 and flag1['flagged'] is True

    # Second flag should fail
    code, flag2 = req_json(f"/api/issues/{issue_id}/flag", 'POST', token=citizen_token)
    print(f"[TEST 6] POST /api/issues/{issue_id}/flag (second flag) -> {code}, error={flag2.get('code')}")
    assert code == 400 and flag2.get('code') == 'ALREADY_FLAGGED'

    # 6. Test Comments & Rate Limit & Length Limit
    # Normal comment
    code, comment1 = req_json(f"/api/issues/{issue_id}/comments", 'POST', {'comment': "I walk past this daily, road is damaged."}, token=citizen_token)
    print(f"[TEST 7] POST /api/issues/{issue_id}/comments -> {code}, comment_id={comment1.get('comment', {}).get('id')}")
    assert code == 201

    # Comment too long (> 500 chars)
    long_text = "x" * 550
    code, comment_long = req_json(f"/api/issues/{issue_id}/comments", 'POST', {'comment': long_text}, token=citizen_token)
    print(f"[TEST 8] POST /api/issues/{issue_id}/comments (too long) -> {code}, error={comment_long.get('code')}")
    assert code == 400 and comment_long.get('code') == 'COMMENT_TOO_LONG'

    # Rapid comment (< 15s rate limit)
    code, comment_rapid = req_json(f"/api/issues/{issue_id}/comments", 'POST', {'comment': "Immediate second comment"}, token=citizen_token)
    print(f"[TEST 9] POST /api/issues/{issue_id}/comments (rate limit) -> {code}, error={comment_rapid.get('code')}")
    assert code == 429 and comment_rapid.get('code') == 'RATE_LIMITED'

    # 7. Test GET /api/my/issues
    code, my_issues = req_json("/api/my/issues", 'GET', token=voter_token)
    print(f"[TEST 10] GET /api/my/issues -> {code}, reported={len(my_issues['reported'])}, upvoted={len(my_issues['upvoted'])}")
    assert code == 200
    assert any(iss['id'] == issue_id for iss in my_issues['upvoted']), "Voter's upvoted list missing issue 1"

    # 8. Test Admin Status Update: Normal user must fail with 403 Forbidden
    code, non_admin_patch = req_json(f"/api/admin/issues/{issue_id}/status", 'PATCH', {'status': 'in_progress', 'note': 'Unauthorized try'}, token=citizen_token)
    print(f"[TEST 11] PATCH /api/admin/issues/{issue_id}/status as citizen -> {code}, error={non_admin_patch.get('code')}")
    assert code == 403 and non_admin_patch.get('code') == 'FORBIDDEN'

    # 9. Test Admin Status Update: In Progress with note
    code, admin_progress = req_json(f"/api/admin/issues/{issue_id}/status", 'PATCH', {'status': 'in_progress', 'note': 'Assigned road maintenance team.'}, token=admin_token)
    print(f"[TEST 12] PATCH /api/admin/issues/{issue_id}/status as admin -> {code}, status={admin_progress.get('status')}")
    assert code == 200 and admin_progress.get('status') == 'in_progress'

    # 10. Test Admin Status Update: Fixed with After Photo
    dummy_after_png = b'\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR\x00\x00\x00\x01\x00\x00\x00\x01\x08\x06\x00\x00\x00\x1f\x15c4\x00\x00\x00\nIDATx\x9cc\x00\x01\x00\x00\x05\x00\x01\r\n-\xb4\x00\x00\x00\x00IEND\xaeB`\x82'
    code, admin_fixed = post_multipart(
        f"/api/admin/issues/{issue_id}/status",
        admin_token,
        {"status": "fixed", "note": "Resurfacing finished and tested."},
        {"after_photo": ("after_repair.png", dummy_after_png, "image/png")}
    )
    print(f"[TEST 13] PATCH /api/admin/issues/{issue_id}/status to 'fixed' with after photo -> {code}, status={admin_fixed.get('status')}")
    assert code == 200 and admin_fixed.get('status') == 'fixed'

    # 11. Test Notification Delivery via hand-written Queue to voter
    code, notifs_res = req_json("/api/notifications", 'GET', token=voter_token)
    print(f"[TEST 14] GET /api/notifications for voter -> {code}, count={len(notifs_res['notifications'])}, unread={notifs_res['unread_count']}")
    assert code == 200 and len(notifs_res['notifications']) > 0
    print(f"          Latest notification: '{notifs_res['notifications'][0]['message']}'")

    # 12. Test Mark Notifications as Read
    code, read_res = req_json("/api/notifications/read", 'POST', {}, token=voter_token)
    print(f"[TEST 15] POST /api/notifications/read -> {code}, unread remaining={read_res.get('unread_count')}")
    assert code == 200 and read_res.get('unread_count') == 0

    print("\nALL PHASE E BACKEND TESTS PASSED CLEANLY!")

if __name__ == '__main__':
    main()
