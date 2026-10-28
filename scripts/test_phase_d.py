import urllib.request
import urllib.parse
import json
import mimetypes
import uuid

BASE_URL = "http://localhost:8080"

def get(path):
    url = BASE_URL + path
    req = urllib.request.Request(url)
    with urllib.request.urlopen(req) as resp:
        return resp.getcode(), json.loads(resp.read().decode('utf-8'))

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

def main():
    print("Testing Phase D Endpoints...")

    # 1. Test /api/issues/top (MaxHeap)
    code, top_res = get("/api/issues/top?limit=6")
    print(f"[TEST 1] GET /api/issues/top -> {code}, returned {len(top_res)} items")
    assert code == 200 and len(top_res) > 0
    print(f"         Top #1 issue: {top_res[0]['ticket_number']} - {top_res[0]['title']} (upvotes: {top_res[0]['upvote_count']})")

    # 2. Test /api/issues with Merge Sort
    code, issues_newest = get("/api/issues?sort=newest&limit=5")
    print(f"[TEST 2] GET /api/issues?sort=newest -> {code}, total={issues_newest['total']}")
    assert code == 200
    
    code, issues_upvoted = get("/api/issues?sort=most_upvoted&limit=5")
    print(f"[TEST 3] GET /api/issues?sort=most_upvoted -> {code}")
    assert code == 200
    assert issues_upvoted['issues'][0]['upvote_count'] >= issues_upvoted['issues'][-1]['upvote_count']
    print(f"         Top upvoted: {issues_upvoted['issues'][0]['ticket_number']} with {issues_upvoted['issues'][0]['upvote_count']} votes")

    # 3. Test /api/issues/map (Quadtree range query)
    code, map_res = get("/api/issues/map?minLat=28.0&maxLat=29.0&minLng=77.0&maxLng=78.0")
    print(f"[TEST 4] GET /api/issues/map (Quadtree) -> {code}, found {map_res['count']} pins in NCR")
    assert code == 200 and map_res['count'] > 0

    # 4. Test /api/search/suggest (Trie autocomplete)
    code, trie_res = get("/api/search/suggest?q=poth")
    print(f"[TEST 5] GET /api/search/suggest?q=poth (Trie) -> {code}, count={trie_res['count']}")
    assert code == 200
    for s in trie_res['suggestions']:
        print(f"         Suggestion: [{s['ticket_number']}] {s['title']} ({s['category']})")

    # 5. Dynamic sync test:
    # Register a dedicated tester account to get a valid token
    reg_body = json.dumps({
        "name": "Phase D Verifier",
        "email": f"phased_verifier_{uuid.uuid4().hex[:6]}@example.com",
        "password": "StrongPassword123!"
    }).encode('utf-8')
    req = urllib.request.Request(BASE_URL + "/api/register", data=reg_body, method='POST')
    req.add_header('Content-Type', 'application/json')
    with urllib.request.urlopen(req) as r:
        reg_res = json.loads(r.read().decode('utf-8'))
        token = reg_res.get('token') or reg_res.get('session_token')

    # Submit unique report
    unique_keyword = "SuperUniqueTrieWordXYZ"
    fields = {
        "title": f"Dangerous {unique_keyword} cave-in",
        "description": "Massive road cave-in needing immediate barrier setup.",
        "category_id": "1",
        "latitude": "28.6250",
        "longitude": "77.2150",
        "address_text": "Connaught Place Radial 3",
        "area_name": "Connaught Place"
    }
    # Minimal 1x1 PNG bytes
    dummy_png = b'\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR\x00\x00\x00\x01\x00\x00\x00\x01\x08\x06\x00\x00\x00\x1f\x15c4\x00\x00\x00\nIDATx\x9cc\x00\x01\x00\x00\x05\x00\x01\r\n-\xb4\x00\x00\x00\x00IEND\xaeB`\x82'
    files = {
        "photo": ("report.png", dummy_png, "image/png")
    }
    code, create_res = post_multipart("/api/issues", token, fields, files)
    print(f"[TEST 6] POST /api/issues -> {code}, created ticket {create_res.get('ticket_number')}")
    assert code == 201

    # Verify instant presence in Trie WITHOUT server restart
    code, dyn_trie = get(f"/api/search/suggest?q=SuperUnique")
    print(f"[TEST 7] GET /api/search/suggest?q=SuperUnique -> {code}, count={dyn_trie['count']}")
    assert code == 200 and dyn_trie['count'] > 0
    assert unique_keyword.lower() in dyn_trie['suggestions'][0]['title'].lower()
    print("         -> PASSED: Instant dynamic synchronization in Trie!")

    # Verify instant presence in Map Quadtree query
    code, dyn_map = get("/api/issues/map?minLat=28.62&maxLat=28.63&minLng=77.21&maxLng=77.22")
    found_in_map = any(p['id'] == create_res['id'] for p in dyn_map['issues'])
    print(f"[TEST 8] GET /api/issues/map with target bounding box -> found newly created issue = {found_in_map}")
    assert found_in_map
    print("         -> PASSED: Instant dynamic synchronization in Quadtree!")

    print("\nALL PHASE D BACKEND TESTS PASSED SUCCESSFULLY!")

if __name__ == '__main__':
    main()
