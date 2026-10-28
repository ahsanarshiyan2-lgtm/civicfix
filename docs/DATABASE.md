# CivicFix — Database Architecture & Schema Specification

This document details the relational database schema, indexes, integrity rules, and persistence layer in **CivicFix**. The platform uses **SQLite3** embedded directly into the C++ binary via official amalgamation files, stored locally at `data/civicfix.db`.

---

## 1. Design Principles
- **Strict Prepared Statements:** 100% of SQL operations utilize parameterized queries (`sqlite3_prepare_v2`, `sqlite3_bind_*`). String concatenation in SQL statements is strictly prohibited.
- **Relational Integrity:** Foreign keys are activated on connection (`PRAGMA foreign_keys = ON;`) with cascading deletions ensuring clean data pruning.
- **Transactional Consistency:** Critical state transitions (status updates, atomic upvote counts, issue deletions) are wrapped in `BEGIN TRANSACTION` / `COMMIT` blocks to prevent race conditions.
- **Receipt Identifiers:** Public ticket receipts are generated deterministically from primary keys: e.g. Issue ID `1` maps to `CF-0001`, `142` maps to `CF-0142`.

---

## 2. Table Specifications

### 1. `users`
Stores registered citizen and municipal authority accounts.
```sql
CREATE TABLE IF NOT EXISTS users (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name TEXT NOT NULL,
    email TEXT UNIQUE NOT NULL,
    password_hash TEXT NOT NULL,
    salt TEXT NOT NULL,
    role TEXT NOT NULL DEFAULT 'user', -- 'user' or 'admin'
    created_at INTEGER NOT NULL
);
CREATE INDEX IF NOT EXISTS idx_users_email ON users(email);
```

### 2. `sessions`
Manages authenticated tokens with explicit 7-day expiration.
```sql
CREATE TABLE IF NOT EXISTS sessions (
    token TEXT PRIMARY KEY,
    user_id INTEGER NOT NULL,
    created_at INTEGER NOT NULL,
    expires_at INTEGER NOT NULL,
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE
);
CREATE INDEX IF NOT EXISTS idx_sessions_user ON sessions(user_id);
```

### 3. `categories`
Fixed taxonomy of municipal problem types with SVG icon mapping.
```sql
CREATE TABLE IF NOT EXISTS categories (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name TEXT NOT NULL,
    icon_key TEXT NOT NULL
);
```
*Seeded categories: Roads & Footpaths (`road`), Street Lighting (`light`), Garbage & Waste (`trash`), Water Leakage (`water`), Open Drains (`drain`), Parks & Trees (`park`), Stray Animals (`paw`), Other Services (`other`).*

### 4. `issues`
Core civic hazard records containing geographic coordinates and life cycle metrics.
```sql
CREATE TABLE IF NOT EXISTS issues (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    user_id INTEGER NOT NULL,
    title TEXT NOT NULL,
    description TEXT NOT NULL,
    category_id INTEGER NOT NULL,
    latitude REAL NOT NULL,
    longitude REAL NOT NULL,
    address_text TEXT,
    area_name TEXT,
    status TEXT NOT NULL DEFAULT 'reported', -- 'reported', 'in_progress', 'fixed'
    upvote_count INTEGER NOT NULL DEFAULT 0,
    flag_count INTEGER NOT NULL DEFAULT 0,
    created_at INTEGER NOT NULL,
    updated_at INTEGER NOT NULL,
    fixed_at INTEGER DEFAULT 0,
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE,
    FOREIGN KEY (category_id) REFERENCES categories(id) ON DELETE CASCADE
);
CREATE INDEX IF NOT EXISTS idx_issues_status ON issues(status);
CREATE INDEX IF NOT EXISTS idx_issues_category ON issues(category_id);
CREATE INDEX IF NOT EXISTS idx_issues_created ON issues(created_at);
```

### 5. `issue_images`
Stores media paths for initial reports and verified completion photos.
```sql
CREATE TABLE IF NOT EXISTS issue_images (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    issue_id INTEGER NOT NULL,
    file_path TEXT NOT NULL,
    thumb_path TEXT NOT NULL,
    kind TEXT NOT NULL DEFAULT 'report', -- 'report' or 'fixed'
    created_at INTEGER NOT NULL,
    FOREIGN KEY (issue_id) REFERENCES issues(id) ON DELETE CASCADE
);
CREATE INDEX IF NOT EXISTS idx_images_issue ON issue_images(issue_id);
```

### 6. `status_updates`
Immutable audit log tracking official municipal status transitions and notes.
```sql
CREATE TABLE IF NOT EXISTS status_updates (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    issue_id INTEGER NOT NULL,
    admin_id INTEGER NOT NULL,
    old_status TEXT NOT NULL,
    new_status TEXT NOT NULL,
    note TEXT NOT NULL,
    created_at INTEGER NOT NULL,
    FOREIGN KEY (issue_id) REFERENCES issues(id) ON DELETE CASCADE,
    FOREIGN KEY (admin_id) REFERENCES users(id) ON DELETE CASCADE
);
CREATE INDEX IF NOT EXISTS idx_status_issue ON status_updates(issue_id);
```

### 7. `upvotes`
Unique citizen endorsements enforcing a single vote per resident.
```sql
CREATE TABLE IF NOT EXISTS upvotes (
    user_id INTEGER NOT NULL,
    issue_id INTEGER NOT NULL,
    PRIMARY KEY (user_id, issue_id),
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE,
    FOREIGN KEY (issue_id) REFERENCES issues(id) ON DELETE CASCADE
);
```

### 8. `flags`
Tracks community moderation flags for spam, abusive imagery, or duplicates.
```sql
CREATE TABLE IF NOT EXISTS flags (
    user_id INTEGER NOT NULL,
    issue_id INTEGER NOT NULL,
    PRIMARY KEY (user_id, issue_id),
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE,
    FOREIGN KEY (issue_id) REFERENCES issues(id) ON DELETE CASCADE
);
```

### 9. `comments`
Public citizen discussion thread associated with an issue.
```sql
CREATE TABLE IF NOT EXISTS comments (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    issue_id INTEGER NOT NULL,
    user_id INTEGER NOT NULL,
    text TEXT NOT NULL,
    created_at INTEGER NOT NULL,
    FOREIGN KEY (issue_id) REFERENCES issues(id) ON DELETE CASCADE,
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE
);
CREATE INDEX IF NOT EXISTS idx_comments_issue ON comments(issue_id);
```

### 10. `notifications`
In-app notification records dispatched by our hand-written FIFO Queue.
```sql
CREATE TABLE IF NOT EXISTS notifications (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    user_id INTEGER NOT NULL,
    issue_id INTEGER NOT NULL,
    message TEXT NOT NULL,
    is_read INTEGER NOT NULL DEFAULT 0,
    created_at INTEGER NOT NULL,
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE,
    FOREIGN KEY (issue_id) REFERENCES issues(id) ON DELETE CASCADE
);
CREATE INDEX IF NOT EXISTS idx_notifs_user ON notifications(user_id, is_read);
```

### 11. `contact_messages`
Stores direct citizen inquiries submitted through the contact portal.
```sql
CREATE TABLE IF NOT EXISTS contact_messages (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name TEXT NOT NULL,
    email TEXT NOT NULL,
    message TEXT NOT NULL,
    created_at INTEGER NOT NULL
);
```

---

## 3. Entity-Relationship Overview

```
 [users] 1 ────< [issues] 1 ────< [issue_images]
    │                │
    ├────< [sessions]├────< [status_updates]
    ├────< [upvotes] ├────< [upvotes]
    ├────< [flags]   ├────< [flags]
    ├────< [comments]├────< [comments]
    └────< [notifs]  └────< [notifs]
                         │
 [categories] 1 ─────────┘
```

---

## 4. Cache Synchronization Strategy
On backend startup, all active issues and categories are read from SQLite into in-memory hand-crafted C++ data structures:
1. **Quadtree:** Pre-warmed with `(lat, lng, id, category_id)` points.
2. **Trie:** Pre-warmed with issue titles, ticket strings, areas, and categories.
3. **HashTable:** Pre-warmed with user email mappings and active session tokens.

On every write operation (`POST /api/issues`, `DELETE /api/admin/issues/:id`), the SQLite relational database is updated first. Once committed, the in-memory data structures are synchronized in real-time, maintaining thread safety via internal `std::mutex` locks.
