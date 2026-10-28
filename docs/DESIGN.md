# CivicFix — Design Specification & Style Guide

This document defines the visual design system, typography, color tokens, component guidelines, tone of voice, and full page structure for **CivicFix**, a civic issue reporting platform.

---

## 1. Design Direction

### Overall Feel
CivicFix carries a warm, trustworthy, slightly "municipal notice board" look. It evokes physical paper, permanent ink, road-sign yellow, and crisp rubber stamps. It feels friendly, practical, and confident — never corporate, never futuristic.

### Design Tokens (`css/tokens.css`)

```css
:root {
  /* Surfaces & Ink */
  --color-paper: #FBF8F3;
  --color-card: #FFFFFF;
  --color-ink: #1D2327;
  --color-muted: #5B6469;
  --color-lines: #E4DED3;

  /* Accent */
  --color-accent: #FFC93C; /* Signal Yellow */
  --color-accent-hover: #EBB328;

  /* Status Colors */
  --status-reported: #C8553D;   /* Terracotta */
  --status-in-progress: #2E6FA7; /* Steel Blue */
  --status-fixed: #3A7D5C;       /* Forest Green */
  --status-overdue: #A12A2A;     /* Dark Red */

  /* Typography */
  --font-heading: "Bricolage Grotesque", -apple-system, BlinkMacSystemFont, "Segoe UI", sans-serif;
  --font-body: "Public Sans", -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
  --font-mono: "JetBrains Mono", ui-monospace, SFMono-Regular, Menlo, Monaco, Consolas, monospace;

  /* 8px Spacing Scale */
  --space-1: 8px;
  --space-2: 16px;
  --space-3: 24px;
  --space-4: 32px;
  --space-5: 40px;
  --space-6: 48px;
  --space-8: 64px;

  /* Border Radii (Intentional, not uniform) */
  --radius-input-card: 4px;
  --radius-image: 12px;
  --radius-chip: 9999px;

  /* Borders & Shadows */
  --border-ink: 1.5px solid var(--color-ink);
  --border-subtle: 1px solid var(--color-lines);
  --shadow-flat-offset: 3px 3px 0px var(--color-ink);
  --shadow-flat-offset-hover: 5px 5px 0px var(--color-ink);
}
```

### Signature Human-Made Details
- **Rubber-Stamp Status**: On issue photos and the detail page, status is shown as a rubber-stamp label, slightly rotated (~ -2 degrees), bold, with an outline border. Small plain chips are used on cards.
- **Monospace Ticket Numbers**: Receipt-style ticket numbers like `CF-0142` set in `JetBrains Mono`.
- **Hand-Drawn Heading Underline**: Slightly uneven inline SVG yellow underline under one key word in major headings.
- **Custom Line Icons**: SVG icons in a single unified line style. Never emoji as icons.
- **Teardrop Pins**: Custom SVG map markers coloured by status (Terracotta, Steel Blue, Forest Green) with marker clustering.
- **CivicFix Wordmark Logo**: Clean wordmark with a pin-and-check SVG icon, also used as the favicon.
- **Real Photography**: High-quality street photography (Unsplash/Pexels CC0/free licence) for hero and seed issues. Never grey placeholder boxes.
- **Subtle Paper Texture**: Tiny inline SVG noise under 4% opacity on the paper background.

### Layout Rules
- **Asymmetric Hero**: Big headline and action buttons on the left, real street photo on the right stamped with a status badge and an overlapping live "latest report" card.
- **Varied Layout Rhythm**: Shift section layouts between split columns, full-width data strips, overlapping cards, and offset grids. Never repeat three equal rounded cards in a row more than once.
- **Generous Contrast & Whitespace**: Large headings, comfortable 16–18px body text, line length under 70 characters.
- **Responsive Breakpoints**: Tested at 360px (mobile), 768px (tablet), 1024px (small desktop), and 1440px (large desktop). On mobile, map and list switch via tabs, and the "Report a problem" button stays thumb-reachable.

### Anti-Patterns (Do NOT Do)
- No purple/indigo gradients, gradient text, neon glows, or glassmorphic frosted blurs.
- No emoji icons. No corporate filler text or stock marketing speak.
- No centred-everything layouts; no identical card grids repeated down the page.
- No default Bootstrap, Tailwind, or Leaflet styles.

### Purposeful Motion
- Upvote button pops slightly with counter increment.
- Map markers drop in smoothly. Cards lift 2px on hover with flat offset shadow.
- Status timeline steps fade in sequentially.
- Skeleton loading bars instead of generic spinning circles.
- Before/after comparison photo slider with drag handle on fixed issues.
- Respects `prefers-reduced-motion: reduce` by disabling all transitions.

---

## 2. Writing Style for All Text

### Tone & Voice
- Write like a helpful local neighbour.
- Short sentences, plain words, natural contractions (*you'll*, *it's*, *we've*), active voice, specific nouns.
- **Forbidden Words**: *seamless, empower, leverage, unlock, revolutionize, effortless, cutting-edge, next-generation, community-driven solution, in today's fast-paced world*.
- No em dashes. No piles of exclamation marks.
- Buttons are action verbs: *"Report a problem"*, *"Track my report"*, *"See what's fixed"*.

### Sample Phrasing
- **Hero headline**: "Spotted a problem on your street? Put it on record."
- **Hero subhead**: "Take a photo, drop a pin, done. Everyone can see it, vote on it and watch it go from reported to fixed."
- **Empty state**: "Nothing reported here yet. Either it's a quiet street, or nobody's said anything."
- **Error message**: "That didn't go through. Check your connection and try again."
- **Success notification**: "Got it. Your report is CF-0142. You'll get a notification when its status changes."
- **Duplicate warning**: "Looks like someone already reported this. Add your vote instead? It helps it move up."
- **Seed issue example**: "Open manhole near the bus stop. Two bikes have already slipped here."

---

## 3. Website Pages & Contents

1. **`index.html` (Home)**
   - Top bar: CivicFix logo, Explore, How it works, Scoreboard, "Report a problem" button, Login.
   - Asymmetric hero with headline, two primary buttons, and stamped photo with live card.
   - Live numbers strip from real data: total reported, fixed, average days to fix.
   - "How it works": 3 numbered steps connected by a line with line drawings.
   - "Recently fixed": Before/after photo slider on completed repairs.
   - "Needs attention" list: Top priority issues powered by hand-written Max-Heap.
   - Interactive map preview with custom status markers.
   - Category shortcuts (Roads, Lighting, Waste, Water, etc.).
   - "What happens after you report" honest breakdown.
   - FAQ teaser & final call to action.
   - Honest student project footer note.

2. **`explore.html` (Explore & Search)**
   - Split view: Leaflet map on one side, issue list on the other (tab-switchable on mobile).
   - Search box with autocomplete suggestions powered by hand-written Trie.
   - Filter chips: status (Reported, In Progress, Fixed), category, overdue only.
   - Sort dropdown: Newest, Oldest, Most Upvoted (powered by hand-written Merge Sort).
   - Bi-directional sync: clicking a card highlights its pin; clicking a pin scrolls to its card.

3. **`report.html` (Report Wizard)**
   - 3-step wizard with visual progress bar.
   - Step 1: Problem type selection using large custom line-icon buttons.
   - Step 2: Location picker (map click, draggable pin, geolocation button, address readout).
   - Step 3: Title, description, photo upload (client-side resize to 1280px + 400px thumbnail), preview.
   - Duplicate warning before submit: "Someone already reported something close to here" with link and one-click upvote alternative (powered by Quadtree).
   - LocalStorage draft auto-save.
   - Success screen with ticket number (`CF-0142`) and "Track this report" button.

4. **`issue.html` (Issue Detail)**
   - High-resolution photo stamped with rubber-stamp status.
   - Monospace receipt ticket number (`CF-0142`), neighborhood area, relative timestamp.
   - Full description, map snippet.
   - Status timeline with dates and official admin notes.
   - Interactive upvote button and spam flag button.
   - Comments thread and comment submission form.
   - "Overdue" badge if older than overdue threshold.
   - Before/after photo slider when status is Fixed.

5. **`stats.html` (Public Scoreboard)**
   - Totals, fix rate percentage, average days to resolution.
   - Chart.js charts: issues by category, issues reported vs fixed per week.
   - Area-wise scoreboard: table ranking neighborhoods by repair speed.
   - Short explanatory plain-English caption under each chart.

6. **`how-it-works.html` (Process Guide)**
   - End-to-end explanation of the reporting cycle.
   - Definitions of Reported, In Progress, Fixed, and Overdue.
   - How upvotes prioritize issues; escalation rules for overdue items.

7. **`faq.html` (Frequently Asked Questions)**
   - 10 practical questions in an accordion format (costs, anonymity, photo rules, resolution timelines, spam policy).
   - Transparent disclaimer regarding academic student project scope.

8. **`about.html` (About & Team)**
   - Mission and purpose of the project.
   - Disclaimer: reports are not forwarded to real municipal agencies.
   - Technical stack summary (C++17, hand-written data structures, vanilla frontend).
   - Team section dynamically populated from `public/data/team.json`.

9. **`contact.html` (Contact)**
   - Simple contact form saved directly to the database for administrative review.

10. **`privacy.html` & `terms.html`**
    - Plain-English privacy and usage guidelines tailored for an educational project.

11. **`login.html` & `register.html`**
    - Clean form inputs with visible labels, show/hide password toggle, accessible field validation errors.

12. **`my-reports.html`**
    - Authenticated citizen view showing reported issues, status badges, and upvoted tracking list.

13. **`notifications.html`**
    - In-app notification center (linked to top-bar bell icon with unread count badge).

14. **`admin.html` (Authority Dashboard)**
    - Metric summary cards, filterable issue management table.
    - Status updater modal with required note and optional "after" photo upload for Fixed state.
    - Flagged spam queue with delete controls.
    - Inbox for contact messages.

15. **`404.html` (Not Found)**
    - Friendly, on-brand 404 page featuring a humorous road pothole illustration and quick links back home.
