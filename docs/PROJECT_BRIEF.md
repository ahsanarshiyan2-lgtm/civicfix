ROLE
You are a senior C++ full-stack developer, a product designer and a patient teacher. Build a complete, working university project called "CivicFix", a Civic Issue Reporter website. The backend must be in C++17. This is for an ADS (Advanced Data Structures) course, so the main data structures must be written by hand and clearly visible in the code. The website must look like a real product made by a thoughtful human designer, not like a template or an AI demo.

GOAL AND AUDIENCE
Any local user (students, shopkeepers, parents, older people on a phone) can report a local problem (pothole, broken streetlight, garbage, water leakage, open drain) with a photo and a map location. Everyone can see all issues on a public map and list, upvote them, and track the status (Reported -> In Progress -> Fixed). An admin, acting as the local authority, updates the status and can add an "after" photo when the issue is fixed.
CivicFix is a student project. It must say this honestly in the footer and on the About page: reports are not sent to real government offices.

TECH RULES
- Backend: C++17 only, one server program. Use cpp-httplib (HTTP and file upload), nlohmann/json, SQLite3 (amalgamation files) and picosha2 (SHA-256). Download these single-file libraries into third_party/ yourself.
- Frontend: plain HTML, CSS and JavaScript. No React, no Node.js, no build step, no CSS framework (no Bootstrap, no Tailwind). Write our own CSS. The C++ server serves the files from public/.
- Map: Leaflet + Leaflet.markercluster (CDN), light map tiles (CARTO Positron, with correct OpenStreetMap attribution; fall back to standard OpenStreetMap tiles if they fail). Charts: Chart.js (CDN).
- Fonts: Google Fonts with a system-font fallback so the site still looks fine if the font fails to load.
- Build: CMake. It must build on Windows (MSVC or MinGW-w64) and on Linux. Give the exact build and run commands.
- Database: SQLite file at data/civicfix.db. Create the tables and seed data automatically on first run.
- Use prepared statements for every SQL query. Never build SQL by joining strings.
- Write simple, beginner-friendly C++. Clear names, a short comment above every function. No advanced template tricks. Templates are allowed only for the generic data structures.
- Keep a config.json for: port, default map center (lat, lng), upload folder, max upload size, overdue days (default 7).

DATA STRUCTURES (write these by hand in src/ds/)
Do not use std::unordered_map, std::map, std::priority_queue or std::sort for these. You may use std::vector and std::string as building blocks. Put Big-O time complexity in a comment on every operation.
1. Max-Heap: powers the "Needs attention" list. Priority score = (upvotes x 2) + days_open. Ignore Fixed issues. Rebuild the heap on request with heapify (O(n)), then extract the top k (O(k log n)).
2. Hash Table (chaining): fast lookup of session token -> user id, and email -> user id at login.
3. Trie: search box autocomplete. Index issue title words, category names and area names. Return up to 8 suggestions for a prefix.
4. Quadtree (spatial index): store all issues by latitude/longitude. Used for (a) the duplicate warning (same category within 100 metres, using the haversine formula) and (b) loading only the issues inside the visible map area.
5. Queue (FIFO, linked list or circular array): notification queue. When an admin changes a status, push a message into the queue. A worker step takes messages out and saves them in the notifications table.
6. Merge Sort: sort issue lists by newest, oldest, most upvoted.
On server start, load issues from SQLite into the Quadtree and Trie. Keep them in sync on every create, update and delete. SQLite stays the permanent storage.

DATABASE TABLES
- users(id, name, email unique, password_hash, salt, role user/admin, created_at)
- sessions(token, user_id, created_at, expires_at)
- categories(id, name, icon_key)
- issues(id, user_id, title, description, category_id, latitude, longitude, address_text, area_name, status, upvote_count, flag_count, created_at, updated_at, fixed_at)
- issue_images(id, issue_id, file_path, thumb_path, kind report/fixed, created_at)
- status_updates(id, issue_id, admin_id, old_status, new_status, note, created_at)
- upvotes(user_id, issue_id), unique pair
- flags(user_id, issue_id), unique pair, for spam reports
- comments(id, issue_id, user_id, text, created_at)
- notifications(id, user_id, issue_id, message, is_read, created_at)
- contact_messages(id, name, email, message, created_at)
Add foreign keys and indexes on the columns used in filters. The public ticket number is shown as CF-0001 style (made from the issue id).

API ENDPOINTS (JSON, token sent in the Authorization: Bearer header)
- POST /api/register, POST /api/login, POST /api/logout, GET /api/me
- POST /api/issues (multipart: fields + photo + thumb, photo max 5 MB, jpg/png only)
- GET /api/issues (filters: status, category, search, sort, page)
- GET /api/issues/:id (images, status history, comments)
- GET /api/issues/map?minLat&maxLat&minLng&maxLng (Quadtree range query)
- GET /api/issues/nearby?lat&lng&category (duplicate check, 100 m)
- GET /api/issues/top?limit=10 (Max-Heap)
- GET /api/issues/recently-fixed?limit=6 (with before and after photos)
- GET /api/search/suggest?q= (Trie)
- GET /api/stats/public (no login: totals, fix rate, average days to fix, area scoreboard, issues per week)
- POST /api/issues/:id/upvote (toggle), POST /api/issues/:id/flag, POST /api/issues/:id/comments
- GET /api/my/issues, GET /api/notifications, POST /api/notifications/read
- POST /api/contact
- Admin only: PATCH /api/admin/issues/:id/status (with note; when the new status is Fixed, accept an optional "after" photo), DELETE /api/admin/issues/:id, GET /api/admin/flagged, GET /api/admin/stats, GET /api/admin/messages

DESIGN DIRECTION (read this carefully, it matters as much as the code)
Overall feel: a warm, trustworthy, slightly "municipal notice board" look. Think paper, ink, road-sign yellow and rubber stamps. Friendly and confident, never corporate, never futuristic.

Starting design tokens (put them as CSS variables in css/tokens.css, change a value only if contrast fails):
- Paper background: #FBF8F3. Card surface: #FFFFFF. Ink (main text): #1D2327. Muted text: #5B6469. Lines: #E4DED3.
- Accent (highlights, primary button background with ink text): Signal Yellow #FFC93C.
- Status colours: Reported #C8553D (terracotta), In Progress #2E6FA7 (steel blue), Fixed #3A7D5C (forest green), Overdue #A12A2A.
- Fonts: headings "Bricolage Grotesque", body "Public Sans", ticket numbers and small labels "JetBrains Mono".
- Spacing: use an 8 px scale only. Corner radius: 4 px for inputs and cards, 12 px for large image blocks, fully round only for small chips. Do not use the same radius on everything.
- Borders and shadows: thin 1.5 px ink borders on key cards. On button hover use a flat offset shadow (no blur). No big soft drop shadows anywhere.
- A very subtle paper texture on the page background (tiny inline SVG noise, under 4% opacity).

Signature details that make it feel human-made:
- Status shown as a rubber-stamp style label (slightly rotated, about -2 degrees, bold, outlined) on issue photos and the issue page. Small plain chips on cards.
- Ticket numbers (CF-0142) in the monospace font, like a receipt.
- A hand-drawn style yellow underline (inline SVG, slightly uneven) under one key word in major headings.
- Custom SVG icons for categories and UI, in one consistent line style. Draw them yourself. No emoji as icons.
- Custom map markers: teardrop pins coloured by status, with clustering. No default blue Leaflet marker.
- A simple custom logo: a wordmark "CivicFix" with a small pin-and-check mark, made in SVG, also used as the favicon.
- Real photography: download 12 to 15 free-licence photos (Unsplash or Pexels) of real streets, potholes, garbage, broken lights, drains into public/seed/, and credit the photographers in docs/CREDITS.md. Use them for the hero and the seed issues. If downloading fails, draw clean SVG illustrations instead. Never use grey placeholder boxes.

Layout rules:
- Asymmetric hero: big headline and buttons on the left, a real photo on the right with a status stamp on top and a small live "latest report" card overlapping it. No centred gradient hero.
- Vary the layout from section to section (split, full-width strip, overlapping, offset grid). Do not repeat "3 equal rounded cards in a row" more than once on the whole site.
- Generous white space, strong type size contrast (large headings, comfortable 16 to 18 px body text, line length under 70 characters).
- Responsive and tested at 360, 768, 1024 and 1440 px widths. On mobile the map and list switch with tabs, and the Report button stays reachable.

Do NOT do any of these (they make a site look AI-generated):
- Purple, indigo or blue-to-pink gradients. Gradient text. Neon glows. Glassmorphism or frosted blur cards everywhere.
- Emoji as icons. Stock phrases and filler text (see WRITING STYLE). Lorem ipsum.
- Everything centred. Identical cards repeated down the page. Same shadow and same radius on every element.
- Default Bootstrap, Tailwind or Leaflet look. Fake testimonials, fake user quotes or fake company logos.

Motion (small and purposeful, always off when the user prefers reduced motion):
- Upvote button pops slightly and the number counts up.
- New map markers drop in. Cards lift 2 px on hover. Status timeline steps fade in one by one.
- Skeleton loading placeholders instead of spinners. Short toast messages for success and errors.
- Before/after photo slider (drag handle) on fixed issues.

WEBSITE PAGES AND WHAT EACH CONTAINS
- index.html (Home): top bar (logo, Explore, How it works, Scoreboard, Report a problem button, Login). Hero with a clear promise and two buttons. A live numbers strip from real data (reported, fixed, average days to fix). "How it works" in 3 numbered steps connected by a line, with small drawings. "Recently fixed" with the before/after slider. "Needs attention" list (Max-Heap). A map preview with real markers. Category shortcuts. A short honest section on what happens after you report. FAQ teaser. Final call to action. Full footer.
- explore.html: split view, map on one side, list on the other. Search with autocomplete (Trie), filters (status, category, overdue only), sort (Merge Sort), pagination or "load more". Map and list stay in sync (click a card to highlight its pin and the reverse).
- report.html: a 3-step wizard with a progress bar. Step 1: pick the problem type using large icon buttons. Step 2: pick the place (click the map, drag the pin, or "use my current location"; show the address text). Step 3: title, description, photo (compressed in the browser to max 1280 px plus a 400 px thumbnail), then a preview. Before submit, show the duplicate warning ("Someone already reported something close to here") with a link and a choice to upvote instead. Save the draft in localStorage. Success screen shows the ticket number and a "Track this report" button.
- issue.html: big photo with status stamp, ticket number, area, time reported ("3 days ago"), description, status timeline with admin notes and dates, upvote, flag as spam, comments, "Overdue" badge when needed, before/after photos when fixed, share link button.
- stats.html (Public Scoreboard): totals, fix rate, average days to fix, issues by category and by week (charts), area-wise scoreboard (which areas fix fastest). Add a short line under each chart saying what it means in plain words.
- how-it-works.html: the full process, what each status means, what happens when many people upvote, what happens to overdue issues.
- faq.html: 10 real, useful questions in an accordion (is it free, who sees my report, can I report anonymously, what photos are allowed, how long does a fix take, why was my report deleted, etc.). Be honest that this is a student project.
- about.html: why this project exists, the honest "not connected to real authorities" note, how it was built (short tech list), and a team section that reads names and roles from public/data/team.json (4 members, edit later). Keep this the only place with editable placeholder names.
- contact.html: simple form saved to the database, admin can read messages.
- privacy.html and terms.html: short, plain-English, honest for a student project.
- login.html, register.html: clear labels, show/hide password, helpful error messages.
- my-reports.html and notifications.html (bell icon with unread count in the top bar).
- admin.html: summary cards, issues table with filters, change status with a note, upload the "after" photo, flagged issues, delete spam, contact messages.
- 404.html: friendly and on-brand (a pothole joke is welcome).

WRITING STYLE FOR ALL TEXT ON THE SITE
- Write like a helpful local person. Short sentences, plain words, contractions ("you'll", "it's"), active voice, specific nouns.
- Never use: seamless, empower, leverage, unlock, revolutionize, effortless, cutting-edge, next-generation, "community-driven solution", "in today's fast-paced world". Avoid em dashes and piles of exclamation marks.
- Buttons are verbs: "Report a problem", "Track my report", "See what's fixed".
- Sample tone to copy:
  Hero headline: "Spotted a problem on your street? Put it on record."
  Hero text: "Take a photo, drop a pin, done. Everyone can see it, vote on it and watch it go from reported to fixed."
  Empty list: "Nothing reported here yet. Either it's a quiet street, or nobody's said anything."
  Error: "That didn't go through. Check your connection and try again."
  Success: "Got it. Your report is CF-0142. You'll get a notification when its status changes."
  Duplicate warning: "Looks like someone already reported this. Add your vote instead? It helps it move up."
- All seed issue titles and descriptions must read like real people wrote them (specific place, what happened, why it matters). Example: "Open manhole near the bus stop. Two bikes have already slipped here."

UX, ACCESSIBILITY AND PERFORMANCE
- Every form field has a visible label, clear validation messages and a loading state on the submit button.
- Colour contrast at least 4.5:1. Visible keyboard focus. Alt text on every image. The map has a list alternative. Toasts use aria-live. Respect prefers-reduced-motion.
- Lazy-load images, use the thumbnails in lists, set image width and height to avoid layout jumps.
- Each page has a proper title, meta description, Open Graph tags and a favicon.
- Target Lighthouse: Performance 85+, Accessibility 90+, Best Practices 90+.
- No console errors, no broken links, no dead buttons.

SECURITY AND QUALITY
- Hash passwords with a random salt + SHA-256. Check password length and email format.
- Session tokens are random and expire after 7 days.
- Every admin route must check the role. Users can only change their own data.
- Check upload file type and size, rename uploaded files to random names.
- Escape all user text before showing it in the browser (prevent XSS).
- Return correct HTTP status codes and clear error messages.

SEED DATA
- 1 admin account (admin@civicfix.local / Admin@123), 3 normal users, 8 categories, 25 realistic sample issues around the default map center with different statuses, ages, upvotes and comments, at least 5 Fixed issues with before and after photos, and 3 overdue issues. Mark the data as demo data in the README.

PROJECT STRUCTURE
CMakeLists.txt, config.json, src/ (main.cpp, server/, db/, ds/, models/, utils/), third_party/, public/ (html pages, css/ with tokens.css, base.css, components.css, pages.css, js/, img/, seed/, fonts/, data/team.json), uploads/, data/, docs/.
Organise the code into 4 modules so 4 team members can each own one:
- Module 1: Auth, users, my reports, notifications page
- Module 2: Report wizard, upload, duplicate check, issue page
- Module 3: Home, explore, map, search, heap, trie, quadtree, sorting
- Module 4: Admin, status history, stats, scoreboard, notification queue, contact
Add a "Who owns what" table in the README.

DOCUMENTS TO CREATE
- README.md: setup, build and run steps for Windows and Linux, demo accounts, feature list, screenshots
- docs/DESIGN.md: palette, fonts, spacing, components, tone of voice, sitemap (write this BEFORE building the UI)
- docs/DATA_STRUCTURES.md: for each structure, what it is, where it is used in the project, Big-O, a small example
- docs/API.md: every endpoint with input and output
- docs/DATABASE.md: tables, relations, simple explanation
- docs/VIVA_QA.md: 30 likely viva questions with simple answers about this code (why Quadtree, why heap, why SQLite, how login works, how duplicates are found, etc.)
- docs/CREDITS.md: photo and library credits

HOW TO WORK
1. First write docs/DESIGN.md and show a short plan.
2. Build in phases: (a) skeleton + database + auth, (b) home page UI first, so the design direction is locked early, (c) report wizard + upload, (d) data structures + map + explore + search + duplicate check, (e) issue page + admin + stats + notifications + static pages, (f) polish + documents.
3. After each phase, compile and test with curl. For every UI phase, open the site in the browser, take screenshots at mobile (360 px) and desktop (1440 px), look at them critically and fix spacing, alignment, contrast and anything that looks generic or broken before moving on.
4. No placeholders, no TODOs, no fake data in the code. Every endpoint, button and page must really work.
5. At the end, run the full flow (register, report with photo, upvote, admin marks it In Progress then Fixed with an after photo, notification appears, scoreboard updates) and give a checklist of what passed and anything that did not.

DEFINITION OF DONE
- Builds and runs with the documented commands on a clean machine.
- All pages in the list exist, work on mobile and desktop, and share one consistent look.
- All 6 data structures are hand-written, used in real features, and explained in docs/DATA_STRUCTURES.md.
- A person who has never seen the site can report an issue in under a minute without help.
- The site passes the "Do NOT do" list above.

OUT OF SCOPE
Real email or SMS, payments, native mobile app, real government integration. Notifications are in-app only.

OPTIONAL BONUS (only if everything above is done and tested)
- Hindi/English toggle for the main interface text
- Dark mode that keeps the same personality
- Installable web app (manifest + icons)
