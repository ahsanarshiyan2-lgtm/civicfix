# CivicFix — Comprehensive University Viva Q&A Guide
### 30 Likely Viva Questions and Concise Answers for ADS Coursework Examination

---

### Category 1: Advanced Data Structures & Algorithms

#### Q1. Why did you choose a 2D Quadtree for geographical indexing instead of a standard binary search tree or B-tree?
**Answer:** A standard BST or B-tree only indexes data along one dimension (e.g. either latitude or longitude). Querying a 2D bounding box or a circular radius would require scanning a wide 1D range and filtering every point manually. A Quadtree recursively partitions 2D space into four quadrants (NW, NE, SW, SE). This allows spatial pruning where entire quadrants outside our search area are eliminated in O(1) time, achieving O(K + log N) spatial search efficiency.

#### Q2. What is the Big-O time and space complexity of the Quadtree operations?
**Answer:**
- **Insert:** O(log N) average, O(N) worst-case (degenerate spatial clustering at identical coordinates). Auxiliary space: O(1) per node.
- **Range Query:** O(K + log N) average, where K is the number of points retrieved and N is total points. Prunes non-intersecting quadrant bounding boxes.
- **Radius Search (Haversine):** O(K + log N) by first pruning via an outer bounding box, then applying exact Great-Circle Haversine distance calculations only to candidate points.
- **Remove:** O(N) worst-case tree traversal to locate and purge the issue node.
- **Total Tree Space:** O(N) total allocated memory.

#### Q3. What were the results of the 10,000-point speed test comparing the Quadtree against a linear brute-force loop?
**Answer:** In our benchmark (`ds_tests.exe`), querying 1,000 viewports across 10,000 spatial coordinates took **74.02 ms** using a plain linear scan (10,000,000 distance checks), whereas our hand-written Quadtree completed the exact same queries in **1.97 ms** — achieving a **37.4x speedup factor**.

#### Q4. How does the 100-meter duplicate detection work during report submission?
**Answer:** In `report.html`, when a user selects a problem category and drops a pin, `GET /api/issues/nearby` queries the Quadtree for existing unresolved issues of the same category within a 100-meter radius using the Haversine formula. If found, a duplicate warning banner appears with a link to the existing issue and a one-click button to upvote it instead of filing a duplicate.

#### Q5. How does the Max-Heap work, and what priority formula does it compute?
**Answer:** The Max-Heap powers the "Needs attention" list. It dynamically computes a mathematical priority score for each unresolved issue:
$$\text{Priority Score} = (\text{Upvotes} \times 2) + \text{Days Open}$$
Fixed issues are excluded. High upvotes give immediate priority to severe hazards, while days open ensures older neglected reports steadily climb the queue over time.

#### Q6. Why did you use Floyd's O(N) `heapify` followed by O(K log N) extraction instead of sorting all issues with `std::sort`?
**Answer:** Sorting an array of $N$ issues takes $O(N \log N)$ time and sorts every single issue, even though the user only requested the top $K$ (e.g. $K = 10$). Building a binary heap using bottom-up `heapify` takes linear $O(N)$ time. Extracting the top $K$ elements takes $O(K \log N)$. When $K \ll N$, $O(N + K \log N)$ is asymptotically and practically faster than full sorting.

#### Q7. How does your hand-written Prefix Trie work for autocomplete search suggestions?
**Answer:** Each node in our Trie represents an ASCII character transition using an array of 128 child pointers. Inserting a word takes $O(L)$ time, where $L$ is word length. When a user types a prefix into the search box, the Trie traverses $L$ steps to reach the prefix root in $O(L)$ time, then collects suggestions.

#### Q8. Why did you use Breadth-First Search (BFS) inside the Trie rather than Depth-First Search (DFS)?
**Answer:** Autocomplete should naturally surface the shortest and closest keyword matches first. A DFS might dive deep down an alphabetical rabbit hole returning obscure 20-character titles. BFS visits child nodes level by level, ensuring that shorter, highly relevant prefixes are returned first within the 8-suggestion limit.

#### Q9. How is the hand-written FIFO Queue used in CivicFix?
**Answer:** It decouples status transitions from notification persistence. When an administrator changes an issue status (e.g. to In Progress or Fixed), a `NotificationJob` is pushed into the `ds::Queue<NotificationJob>`. The server worker dequeues jobs in FIFO order, resolves all subscribed citizens (the reporter plus all upvoters), and inserts notifications into SQLite.

#### Q10. How does your hand-written Hash Table handle collisions, and what is its complexity?
**Answer:** It uses separate chaining (linked list buckets with an array of prime capacity, default 101 buckets). Lookups, insertions, and deletions take $O(1)$ average time and $O(N)$ worst-case (if all keys hash to the same bucket). In CivicFix, it caches active session tokens and user emails in memory for instant lookups on every HTTP request.

#### Q11. Why did you choose Merge Sort over Quicksort or Heapsort for sorting issue lists?
**Answer:** Merge Sort is **guaranteed stable** ($O(N \log N)$ in all cases, worst-case and best-case). Stability is crucial for user experience: when two issues have the exact same upvote count or date, their relative secondary order is preserved without random shuffling between page requests.

---

### Category 2: Backend Architecture & Database

#### Q12. Why did you choose SQLite over an external database server like MySQL or PostgreSQL?
**Answer:** SQLite is an in-process, self-contained serverless library embedded directly into our C++ binary. It requires zero network latency, zero external daemon configuration, and stores data in a single cross-platform file (`data/civicfix.db`). This makes the university project 100% reproducible on any clean machine with no database server setup.

#### Q13. How are SQL injection attacks prevented across the backend?
**Answer:** Every database query in `Database.cpp` strictly uses SQLite prepared statements (`sqlite3_prepare_v2`) and parameter binding (`sqlite3_bind_text`, `sqlite3_bind_int64`, `sqlite3_bind_double`). Raw SQL strings are never concatenated with user input.

#### Q14. How are passwords stored and verified securely?
**Answer:** Passwords are never stored in plain text. On registration, the server generates a cryptographically random 16-byte salt and computes `SHA-256(password + salt)`. On login, the server retrieves the salt, recomputes the SHA-256 hash, and compares it in constant time. This prevents rainbow table attacks.

#### Q15. How do session tokens work and when do they expire?
**Answer:** When a user logs in, the server generates a random 32-character hexadecimal token stored in `sessions` with `expires_at = now + 604800` (7 days). Tokens are cached in the in-memory `HashTable` for $O(1)$ verification. Requests pass the token via the `Authorization: Bearer <token>` header. If expired, the token is pruned and HTTP 401 is returned.

#### Q16. How does CivicFix maintain data consistency between SQLite and in-memory data structures?
**Answer:** On server startup (`warm_caches()`), all issues, sessions, and emails are loaded from SQLite into the Quadtree, Trie, and Hash Tables. On write operations (`create_issue`, `delete_issue`), SQLite is updated first inside a database transaction; once committed, the corresponding node is inserted or removed from the Quadtree and Trie in memory under thread-safe `std::mutex` locks.

#### Q17. How does the deletion of an issue work across the system?
**Answer:** `DELETE /api/admin/issues/:id` is transactional:
1. Gathers physical image paths from `issue_images`.
2. Cascades deletion across `comments`, `upvotes`, `flags`, `status_updates`, `notifications`, `issue_images`, and `issues`.
3. Evicts the point from the Quadtree (`spatial_index_.remove(id)`).
4. Purges all keyword suggestions from the Trie (`search_trie_.remove_by_id(id)`).
5. Deletes physical image files from `public/uploads/` on disk.

#### Q18. How does the upvote toggle prevent duplicate voting and race conditions?
**Answer:** The `upvotes` table has a composite primary key `(user_id, issue_id)`. The toggle operation runs in a SQLite transaction: it checks if a row exists; if yes, it deletes the row and decrements `upvote_count`; if no, it inserts the row and increments `upvote_count`. This ensures exactly one vote per resident with atomic counter integrity.

#### Q19. How is the comment submission rate-limited?
**Answer:** `POST /api/issues/:id/comments` validates text length ($\le 500$ chars) and queries the user's latest comment timestamp. If the user commented less than 15 seconds ago, the server rejects the request with HTTP 429 and `RATE_LIMITED`.

---

### Category 3: Frontend UX, Accessibility & Design

#### Q20. Why were modern CSS frameworks like Bootstrap and Tailwind forbidden?
**Answer:** To prove mastery of core web fundamentals. Frameworks produce bloated, generic AI-looking templates with repetitive rounded cards and gradients. Building custom CSS (`tokens.css`, `base.css`, `components.css`, `pages.css`) enabled a warm, authentic "municipal notice board" aesthetic with strict 8px spacing, ink borders, and flat offset shadows.

#### Q21. How is the "Overdue" status determined, and how is it kept consistent everywhere?
**Answer:** The threshold is defined in `config.json` (`overdue_days: 7`). Any non-fixed issue created more than 7 days ago is tagged with `is_overdue: true` by the backend. It is rendered with an overdue stamp on the Home, Explore, Issue Detail, Admin, and Public Scoreboard pages.

#### Q22. How does the Before/After photo comparison slider work on fixed issues?
**Answer:** In `issue.html`, when an issue is marked `fixed` and has both an initial report photo and an "After" repair photo, a split container renders the "After" photo layered over the "Before" photo with a draggable divider handle. Dragging adjusts `clip-path` in real-time, letting citizens slide back and forth to inspect repair quality.

#### Q23. How did you optimize photo uploads for mobile devices?
**Answer:** In `report.html`, when a user selects a camera photo (often 5 to 12 MB), an HTML5 `<canvas>` compresses and resizes the image in the browser down to a maximum dimension of 1280px (JPEG 85% quality) and generates a 400px thumbnail before uploading. This keeps uploads under 400 KB and saves cellular bandwidth.

#### Q24. How is keyboard focus and accessibility (WCAG AA) handled?
**Answer:**
- Visible focus outlines (`:focus-visible { outline: 2px solid var(--color-ink); outline-offset: 3px; }`).
- Color contrast meets or exceeds 4.5:1 for all text combinations.
- Form inputs have explicit `<label for="...">` associations.
- Toasts use `role="alert"` and `aria-live="assertive"`.
- Chart canvases have `role="img"`, `aria-label`, and hidden `.sr-only` HTML tables for screen readers.

#### Q25. How is `prefers-reduced-motion` respected?
**Answer:** `base.css` includes a media query `@media (prefers-reduced-motion: reduce)` that overrides all animations, transitions, and smooth scrolling to `0.01ms !important`. Users with vestibular motion sensitivities experience zero distracting motion.

#### Q26. How are XSS (Cross-Site Scripting) vulnerabilities prevented on the frontend?
**Answer:** All user-generated text (titles, descriptions, comments, author names) passes through an `escapeHtml()` sanitization helper before insertion into the DOM, replacing `&`, `<`, `>`, `"`, and `'` with their respective HTML entities.

---

### Category 4: Coursework Scope & Project Management

#### Q27. What is the role division across the 4 student modules?
**Answer:**
- **Module 1 (Aarav):** Authentication, registration, salted hashing, session token Hash Table, and citizen notification center.
- **Module 2 (Priya):** 3-step reporting wizard, client image resizing, duplicate check UI, and issue detail before/after slider.
- **Module 3 (Rohan):** Split Explore view, Leaflet map clustering, 2D Quadtree spatial indexing, Prefix Trie autocomplete, and stable Merge Sort.
- **Module 4 (Ananya):** Authority dashboard, Max-Heap priority engine, asynchronous FIFO notification queue, and Public Scoreboard.

#### Q28. What happens if CARTO Positron map tiles fail to load?
**Answer:** Leaflet tile layers are configured to seamlessly fall back to standard OpenStreetMap tile servers (`https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png`) with full open attribution.

#### Q29. Why does the footer honestly state that this is a student project?
**Answer:** Ethical software engineering. Citizens must never be misled into believing an academic course project is an official municipal helpline. Transparent disclaimers appear in the footer, on the About page, on the FAQ page, and in the Terms of Use.

#### Q30. How can an external examiner compile and run CivicFix from scratch?
**Answer:**
```powershell
# Windows
git clone <repo-url>
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
.\build\Release\civicfix.exe
# Open http://localhost:8080 in browser
```
Running `.\build\Release\ds_tests.exe` runs all 22 data structure unit tests and the 10,000-point Quadtree speed benchmark.
