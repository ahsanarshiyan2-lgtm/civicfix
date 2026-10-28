# CivicFix — Comprehensive REST API Specification

This document details all JSON endpoints provided by the **CivicFix** C++17 backend server.

All endpoints adhere to the standard error response format:
```json
{
  "error": "Short human-readable error summary",
  "field": "optional_field_name",
  "code": "ERROR_CODE_ENUM"
}
```

---

## 1. Authentication & User Management

### `POST /api/register`
Creates a new citizen or administrator account.
- **Auth:** Public
- **Request Body (JSON):**
  ```json
  {
    "name": "Aarav Mehta",
    "email": "aarav@example.com",
    "password": "Password123!"
  }
  ```
- **Response (201 Created):**
  ```json
  {
    "message": "User registered successfully",
    "token": "a1b2c3d4e5f6...",
    "session_token": "a1b2c3d4e5f6...",
    "user": {
      "id": 4,
      "name": "Aarav Mehta",
      "email": "aarav@example.com",
      "role": "user"
    }
  }
  ```
- **Error Codes:** `MISSING_FIELDS` (400), `INVALID_EMAIL` (400), `SHORT_PASSWORD` (400, < 8 chars), `EMAIL_EXISTS` (409).

---

### `POST /api/login`
Authenticates a user via salted SHA-256 hash lookup and issues an expiring session token.
- **Auth:** Public
- **Request Body (JSON):**
  ```json
  {
    "email": "aarav@example.com",
    "password": "Password123!"
  }
  ```
- **Response (200 OK):**
  ```json
  {
    "message": "Login successful",
    "token": "session_hex_token...",
    "session_token": "session_hex_token...",
    "user": {
      "id": 4,
      "name": "Aarav Mehta",
      "email": "aarav@example.com",
      "role": "user"
    }
  }
  ```
- **Error Codes:** `INVALID_CREDENTIALS` (401).

---

### `POST /api/logout`
Terminates the active session and purges it from the in-memory Hash Table and SQLite database.
- **Auth:** `Bearer <token>`
- **Response (200 OK):** `{"message": "Logged out successfully"}`

---

### `GET /api/me`
Retrieves current authenticated profile information.
- **Auth:** `Bearer <token>`
- **Response (200 OK):**
  ```json
  {
    "user": {
      "id": 4,
      "name": "Aarav Mehta",
      "email": "aarav@example.com",
      "role": "user",
      "created_at": 1729864200
    }
  }
  ```
- **Error Codes:** `UNAUTHORIZED` (401), `SESSION_EXPIRED` (401).

---

## 2. Issue Reporting & Discovery

### `POST /api/issues`
Files a new civic problem with GPS coordinates and mandatory compressed photo.
- **Auth:** `Bearer <token>`
- **Request Type:** `multipart/form-data`
  - `title`: string (required)
  - `description`: string (required)
  - `category_id`: integer (required)
  - `latitude`: float [-90.0 to 90.0] (required)
  - `longitude`: float [-180.0 to 180.0] (required)
  - `address_text`: string (optional)
  - `area_name`: string (optional)
  - `photo`: binary JPG/PNG image file (max 5 MB)
- **Response (201 Created):**
  ```json
  {
    "message": "Issue reported successfully",
    "id": 28,
    "ticket_number": "CF-0028",
    "title": "Deep pothole near bus stand",
    "status": "reported",
    "created_at": 1729865100
  }
  ```
- **Error Codes:** `UNAUTHORIZED` (401), `MISSING_FIELDS` (400), `INVALID_COORDINATES` (400), `MISSING_PHOTO` (400), `FILE_TOO_LARGE` (400).

---

### `GET /api/issues`
Retrieves paginated issues with multi-criteria filtering and stable Merge Sort.
- **Auth:** Public (optional token to populate user vote flags)
- **Query Parameters:**
  - `status`: `all` | `reported` | `in_progress` | `fixed`
  - `category`: integer category ID
  - `search`: search substring (matches title, area, description, CF ticket)
  - `overdue`: `1` | `true` (filters only non-fixed reports older than 7 days)
  - `sort`: `newest` (default) | `oldest` | `most_upvoted` (Merge Sort)
  - `page`: integer (default 1)
  - `limit`: integer (default 10)
- **Response (200 OK):**
  ```json
  {
    "issues": [
      {
        "id": 1,
        "ticket_number": "CF-0001",
        "title": "Deep pothole near metro gate 2",
        "description": "Two scooters slipped after rainfall.",
        "category_id": 1,
        "category_name": "Roads & Footpaths",
        "icon_key": "road",
        "latitude": 28.6328,
        "longitude": 77.2197,
        "area_name": "Connaught Place",
        "status": "fixed",
        "is_overdue": false,
        "overdue_days_limit": 7,
        "upvote_count": 21,
        "flag_count": 0,
        "created_at": 1729500000,
        "fixed_at": 1729759200,
        "images": [...]
      }
    ],
    "total": 27,
    "page": 1,
    "limit": 10,
    "total_pages": 3
  }
  ```

---

### `GET /api/issues/:id`
Returns complete issue detail, timeline history, attached images, and comments.
- **Auth:** Public (or `Bearer <token>` to check `user_has_upvoted` / `user_has_flagged`)
- **Response (200 OK):**
  ```json
  {
    "id": 1,
    "ticket_number": "CF-0001",
    "title": "Deep pothole near metro gate 2",
    "status": "fixed",
    "is_overdue": false,
    "user_has_upvoted": true,
    "user_has_flagged": false,
    "images": [
      { "kind": "report", "file_path": "/uploads/issue_1.png" },
      { "kind": "fixed", "file_path": "/uploads/after_1.png" }
    ],
    "status_history": [
      {
        "old_status": "in_progress",
        "new_status": "fixed",
        "note": "Resurfacing finished and steam-rolled.",
        "admin_name": "Municipal Admin",
        "created_at": 1729759200
      }
    ],
    "comments": [
      {
        "id": 1,
        "user_name": "Rohit Sharma",
        "text": "Road is clear now, great job!",
        "created_at": 1729760000
      }
    ]
  }
  ```

---

### `GET /api/issues/map`
Queries spatial bounding box from hand-written 2D Quadtree for interactive map viewports.
- **Auth:** Public
- **Query Parameters:** `minLat`, `maxLat`, `minLng`, `maxLng`, `category`, `status`
- **Response (200 OK):**
  ```json
  {
    "count": 12,
    "issues": [
      {
        "id": 1,
        "ticket_number": "CF-0001",
        "title": "Deep pothole near metro gate 2",
        "status": "fixed",
        "latitude": 28.6328,
        "longitude": 77.2197,
        "thumb_path": "/uploads/issue_1.png",
        "upvote_count": 21
      }
    ]
  }
  ```

---

### `GET /api/issues/nearby`
Quadtree spatial radius check detecting duplicate reports within 100 meters using Haversine formula.
- **Auth:** Public
- **Query Parameters:** `lat`, `lng`, `category` (optional, default same category)
- **Response (200 OK):**
  ```json
  {
    "count": 1,
    "nearby": [
      {
        "id": 2,
        "ticket_number": "CF-0002",
        "title": "Crater in right lane",
        "distance_meters": 42.5,
        "upvote_count": 9
      }
    ]
  }
  ```

---

### `GET /api/issues/top`
Retrieves top prioritized issues ranked dynamically by our hand-written **Max-Heap**.
- **Auth:** Public
- **Priority Formula:** `Score = (Upvotes × 2) + Days Open` (Fixed issues excluded)
- **Query Parameters:** `limit` (default 10)
- **Response (200 OK):** Array of prioritized `IssueDetail` JSON objects.

---

### `GET /api/search/suggest`
Retrieves up to 8 live autocomplete suggestions from our hand-written **Prefix Trie** using BFS queue traversal.
- **Auth:** Public
- **Query Parameter:** `q` (e.g. `pot` or `CF-00`)
- **Response (200 OK):**
  ```json
  {
    "query": "pot",
    "suggestions": [
      {
        "id": 1,
        "ticket_number": "CF-0001",
        "title": "Deep pothole near metro gate 2",
        "category": "Roads & Footpaths"
      }
    ]
  }
  ```

---

## 3. Social Interaction & Notifications

### `POST /api/issues/:id/upvote`
Atomic vote toggle. Increments or decrements `upvote_count` using SQLite transactions.
- **Auth:** `Bearer <token>`
- **Response (200 OK):**
  ```json
  {
    "id": 1,
    "upvoted": true,
    "upvote_count": 22
  }
  ```

---

### `POST /api/issues/:id/flag`
Flags a report as spam, abusive, or duplicate. Strictly enforced to 1 flag per citizen.
- **Auth:** `Bearer <token>`
- **Response (200 OK):**
  ```json
  {
    "id": 1,
    "flagged": true,
    "flag_count": 1,
    "message": "Report flagged for administrative review"
  }
  ```
- **Error Codes:** `ALREADY_FLAGGED` (400).

---

### `POST /api/issues/:id/comments`
Posts a citizen comment with rate limiting and length enforcement.
- **Auth:** `Bearer <token>`
- **Validation:** Max 500 characters, 15-second per-user cooldown.
- **Request Body (JSON):** `{"comment": "Field team arrived on site today."}`
- **Response (201 Created):** Created comment object with user metadata.
- **Error Codes:** `COMMENT_TOO_LONG` (400), `RATE_LIMITED` (429).

---

### `GET /api/my/issues`
Returns citizen activity dashboard containing reported and upvoted issues.
- **Auth:** `Bearer <token>`
- **Response (200 OK):** `{"reported": [...], "upvoted": [...]}`

---

### `GET /api/notifications`
Retrieves in-app notifications generated asynchronously by our hand-written **FIFO Queue**.
- **Auth:** `Bearer <token>`
- **Response (200 OK):**
  ```json
  {
    "notifications": [
      {
        "id": 1,
        "issue_id": 1,
        "ticket_number": "CF-0001",
        "message": "Status update on CF-0001: changed from In Progress to Fixed.",
        "is_read": false,
        "created_at": 1729759250
      }
    ],
    "unread_count": 1
  }
  ```

---

### `POST /api/notifications/read`
Marks all or a specific notification as read.
- **Auth:** `Bearer <token>`
- **Request Body (optional JSON):** `{"id": 1}`
- **Response (200 OK):** `{"message": "Notifications marked as read", "unread_count": 0}`

---

## 4. Public Analytics & Contact

### `GET /api/stats/public`
Public scoreboard metrics including fix rate, weekly trends, and neighborhood rankings.
- **Auth:** Public
- **Response (200 OK):**
  ```json
  {
    "total_reported": 27,
    "total_fixed": 8,
    "total_in_progress": 4,
    "total_open": 19,
    "total_overdue": 3,
    "overdue_days": 7,
    "fix_rate_percent": 29.6,
    "avg_days_to_fix": 3.4,
    "issues_per_week": [
      { "week_code": "2026-W42", "week_label": "Week 1 (Oct 12)", "reported": 7, "fixed": 3 }
    ],
    "issues_per_category": [...],
    "area_scoreboard": [
      { "area_name": "Connaught Place", "total": 6, "fixed": 4, "avg_days": 2.5 }
    ]
  }
  ```

---

### `POST /api/contact`
Submits feedback or inquiry directly into the administrative inbox.
- **Auth:** Public
- **Request Body (JSON):**
  ```json
  {
    "name": "Dev Sharma",
    "email": "dev@example.com",
    "message": "Suggestion for street lighting category."
  }
  ```
- **Response (201 Created):** `{"success": true, "id": 1, "message": "Thank you..."}`
- **Error Codes:** `MISSING_NAME` (400), `INVALID_EMAIL` (400), `MISSING_MESSAGE` (400), `MESSAGE_TOO_LONG` (400).

---

## 5. Administrative Endpoints (Admin Role Only)

*All admin endpoints require an Authorization Bearer token belonging to a user with `role: "admin"`. If missing, returns `401 UNAUTHORIZED`; if non-admin, returns `403 FORBIDDEN`.*

### `GET /api/admin/stats`
Returns complete administrative overview metrics (flagged count, overdue issues, user totals, message counts).

### `GET /api/admin/flagged`
Returns all community-flagged spam reports for moderation.

### `PATCH /api/admin/issues/:id/status`
Updates operational status with mandatory note. Accepts optional multipart `after_photo`.
- **Form Fields:** `status` (`in_progress` | `fixed` | `reported`), `note`, `after_photo` (optional file).

### `DELETE /api/admin/issues/:id`
Permanently deletes issue: removes database rows, deletes disk image files, and evicts from Quadtree and Trie indexes.

### `GET /api/admin/messages`
Retrieves all citizen inquiries submitted via `/api/contact`.
