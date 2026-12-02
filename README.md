# CivicFix — Civic Issue Reporter Website
> **Advanced Data Structures (ADS) University Coursework Project**  
> Built from scratch in **C++17**, SQLite, and vanilla modern web technologies.

[![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://en.wikipedia.org/wiki/C%2B%2B17)
[![CMake](https://img.shields.io/badge/Build-CMake-orange.svg)](https://cmake.org/)
[![Database](https://img.shields.io/badge/Database-SQLite3-lightgrey.svg)](https://www.sqlite.org/)
[![ADS Tests](https://img.shields.io/badge/ADS%20Tests-22%2F22%20PASS-brightgreen.svg)]()
[![Quadtree Speedup](https://img.shields.io/badge/Spatial%20Speedup-37.4x%20Faster-blueviolet.svg)]()

---

## 1. Project Overview

**CivicFix** is a full-stack civic issue reporting platform built for an Advanced Data Structures (ADS) university curriculum. It allows any resident to document a local street hazard (pothole, broken streetlight, garbage dump, water leak, open drain) with a photo and GPS location in under 60 seconds.

Neighbors can upvote reports to raise their priority, follow real-time status transitions (`Reported` → `In Progress` → `Fixed`), and inspect photographic proof of completion using an interactive Before/After comparison slider.

> [!NOTE]
> **Academic Integrity Notice:** CivicFix is an independent academic project. All municipal workflows, repair dispatch logs, and status transitions are simulated for educational evaluation and algorithmic benchmarking. Reports are not submitted to real government offices.

---

## 2. Hand-Written Advanced Data Structures (`src/ds/`)

All six primary data structures are hand-written in modern C++17 with Big-O complexity documentation on every method. No `std::unordered_map`, `std::map`, `std::priority_queue`, or `std::sort` are used in these modules:

| Data Structure | Source File | Real Feature Application in CivicFix | Big-O Complexity |
|---|---|---|---|
| **2D Quadtree** | [`src/ds/Quadtree.hpp`](src/ds/Quadtree.hpp) | 100m proximity duplicate detection & viewport map queries | $O(K + \log N)$ Query, $O(\log N)$ Insert |
| **Max-Heap** | [`src/ds/MaxHeap.hpp`](src/ds/MaxHeap.hpp) | "Needs attention" ranking: $\text{Score} = (\text{Votes}\times 2) + \text{Days}$ | $O(N)$ Heapify, $O(K \log N)$ Top-K |
| **Prefix Trie** | [`src/ds/Trie.hpp`](src/ds/Trie.hpp) | Real-time search autocomplete with BFS suggestion queue | $O(L)$ Insert/Search, $O(L + V)$ Autocomplete |
| **Queue (FIFO)** | [`src/ds/Queue.hpp`](src/ds/Queue.hpp) | Asynchronous status update notification dispatch pipeline | $O(1)$ Enqueue, $O(1)$ Dequeue |
| **Merge Sort** | [`src/ds/MergeSort.hpp`](src/ds/MergeSort.hpp) | Guaranteed stable multi-criteria issue sorting | $O(N \log N)$ Stable Time, $O(N)$ Space |
| **Hash Table** | [`src/ds/HashTable.hpp`](src/ds/HashTable.hpp) | In-memory session token and email verification cache | $O(1)$ Avg Lookup, Insert, Delete |

### Viva Speed Benchmark (10,000 Points)
```
============================================================
  SPEED BENCHMARK: 10,000 RANDOM POINTS (VIVA DEMONSTRATION)
============================================================
Dataset:  10,000 spatial coordinates
Workload: 1,000 spatial viewport queries (10,000,000 checks in brute force)
------------------------------------------------------------
Plain Loop (O(N) brute force):    74.02 ms
Quadtree (O(K + log N) tree):       1.97 ms
SPEEDUP FACTOR:                   37.40x FASTER
------------------------------------------------------------
Verification: Quadtree and Linear loop matched exactly (22/22 Tests PASS).
============================================================
```

---

## 3. Team Division & Module Ownership

The system was engineered collaboratively by a 4-member student team, divided into distinct decoupled modules:

| Module | Team Member / Contact | Primary Responsibilities & Deliverables | Key Components Owned |
|---|---|---|---|
| **Module 1 & Lead** | **Ahsan Arshiyan**<br>`ahsanarshiyan2@gmail.com` | Core ADS Backend Architecture, Authentication, Spatial Indexing | `HashTable.hpp`, `Quadtree.hpp`, `Trie.hpp`, `register.html`, `login.html`, `notifications.html` |
| **Module 2 & Lead** | **Amanjot Kaur**<br>`amanjotkaur.87270@gmail.com` | Systems Architecture, Reporting Wizard, Duplicate Detection | `report.html`, client-side canvas compression, `issue.html`, before/after photo slider, Nominatim geocoder |
| **Module 3** | **Arshiyan Ahsan**<br>`ahsanarshiyan2@gmail.com` | Search Core, Sorting & Map Discovery | `MergeSort.hpp`, `explore.html`, Leaflet clustering, `index.html` |
| **Module 4** | **Amanjot Kaur**<br>`amanjotkaur.87270@gmail.com` | Operations Console, Priority Engine & Scoreboard | `MaxHeap.hpp`, `Queue.hpp`, `admin.html`, `stats.html` (Chart.js), `contact.html`, notification worker |

---

## 4. Setup, Build & Run Instructions

### Prerequisites
- Modern C++17 compiler (MSVC 2019+ on Windows, GCC 9+ or Clang 10+ on Linux)
- CMake 3.15 or newer
- Python 3.8+ (for automated integration test suites)

### Windows (MSVC / Powershell)
```powershell
# 1. Clone repository
git clone <repo-url> civicfix
cd civicfix

# 2. Configure and build via CMake
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release

# 3. Start the CivicFix server
.\build\Release\civicfix.exe

# 4. Open in browser
# Visit: http://localhost:8080
```

### Linux / macOS
```bash
# 1. Clone and navigate
git clone <repo-url> civicfix
cd civicfix

# 2. Configure and compile
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release

# 3. Run the backend
./build/Release/civicfix

# 4. Open in browser
# Visit: http://localhost:8080
```

---

## 5. Demo Accounts

The database seeds automatically on first launch at `data/civicfix.db`:

| Role | Email Address | Password | Permissions & Access |
|---|---|---|---|
| **Administrator** | `admin@civicfix.local` | `Admin@123` | Full access to `/admin.html`, status updates, spam deletion, inbox |
| **Citizen 1** | `rohit.sharma@example.com` | `Password123` | Report issues, upvote, comment, receive notifications |
| **Citizen 2** | `priya.patel@example.com` | `Password123` | Report issues, upvote, comment, receive notifications |
| **Citizen 3** | `amit.kumar@example.com` | `Password123` | Report issues, upvote, comment, receive notifications |

---

## 6. Running Test Suites

### 1. Advanced Data Structures Unit Tests & Benchmark
```powershell
.\build\Release\ds_tests.exe
```
*Validates 22 algorithmic invariants across Max-Heap, Queue, Merge Sort, Trie, and Quadtree.*

### 2. Full Integration Test Suites
```powershell
# Phase E Tests: Upvotes, flagging, rate-limited comments, notification queue
python scripts\test_phase_e.py

# Phase F Tests: Admin authentication, statistics, issue deletion, file cleanup
python scripts\test_phase_f.py
```

---

## 7. Complete Page Directory

| URL Path | Page Title | Functionality |
|---|---|---|
| [`/`](public/index.html) | Home | Hero with stamped street photo, live stats strip, 3-step workflow, "Needs attention" list (Max-Heap), recently fixed slider |
| [`/explore.html`](public/explore.html) | Explore & Search | Split view with Leaflet map, Trie autocomplete search, category filters, and Merge Sort |
| [`/report.html`](public/report.html) | Report Wizard | 3-step reporting wizard with GPS pin drop, browser image compression, and 100m Quadtree duplicate detection |
| [`/issue.html?id=CF-0001`](public/issue.html) | Issue Detail | Rubber-stamp status label, timeline history, upvoting, comments thread, and interactive Before/After photo slider |
| [`/admin.html`](public/admin.html) | Authority Dashboard | Admin control panel: summary cards, filterable issue table, status update modal with note & photo, spam queue, contact inbox |
| [`/stats.html`](public/stats.html) | Public Scoreboard | City totals, fix rate %, average days, Chart.js category bar chart, weekly activity trend chart, area scoreboard |
| [`/how-it-works.html`](public/how-it-works.html) | How It Works | End-to-end guide to the reporting cycle, status meanings, Max-Heap priority formula, and overdue logic |
| [`/faq.html`](public/faq.html) | FAQ | 10 accessible accordion questions covering costs, privacy, photo rules, resolution timelines, and project scope |
| [`/about.html`](public/about.html) | About & Team | Mission, honest student project disclaimer, C++17 architecture summary, and team roster loaded from `team.json` |
| [`/contact.html`](public/contact.html) | Contact | Direct citizen feedback form connected to `POST /api/contact` and the admin inbox |
| [`/my-reports.html`](public/my-reports.html) | My Reports | Authenticated citizen dashboard showing reported issues and upvoted tracking items |
| [`/notifications.html`](public/notifications.html) | Notifications | In-app notification feed powered by the background FIFO Queue |
| [`/privacy.html`](public/privacy.html) | Privacy Policy | Plain-English privacy notice explaining data collection and zero-tracking policy |
| [`/terms.html`](public/terms.html) | Terms of Use | Plain-English terms including non-emergency disclaimers and photo conduct rules |
| [`/404.html`](public/404.html) | Not Found | On-brand 404 page featuring a digital pothole illustration and quick navigation links |

---

## 8. Documentation Index

- [`docs/DESIGN.md`](docs/DESIGN.md): Design tokens, color palette, typography hierarchy, spacing scale, component specifications, and tone of voice.
- [`docs/DATA_STRUCTURES.md`](docs/DATA_STRUCTURES.md): Detailed algorithm analysis and Big-O proofs for all 6 hand-written structures.
- [`docs/API.md`](docs/API.md): Full REST API documentation with request/response schemas, error codes, and curl examples.
- [`docs/DATABASE.md`](docs/DATABASE.md): Relational schema, indexes, prepared statement policies, and caching strategy.
- [`docs/VIVA_QA.md`](docs/VIVA_QA.md): 30 comprehensive university viva examination questions with concise answers.
- [`docs/CREDITS.md`](docs/CREDITS.md): Photographic asset credits, vector illustrations, and open-source library licenses.

---

## 9. License

This university project is licensed under the **MIT License**.
Third-party libraries (`cpp-httplib`, `nlohmann/json`, `sqlite3`, `picosha2`, `leaflet`, `chart.js`) are licensed under their respective open-source licenses (MIT, Public Domain, BSD).

## Team Contributions

Developed collaboratively by our project team.
