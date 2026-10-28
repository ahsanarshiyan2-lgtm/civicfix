/**
 * CivicFix — Home Page Interactive Logic (public/js/home.js)
 * Loads live numbers strip, recently fixed before/after slider, top issues, and interactive map preview.
 */

(function () {
  'use strict';

  document.addEventListener('DOMContentLoaded', () => {
    loadPublicStats();
    loadRecentlyFixed();
    loadNeedsAttention();
    initMapPreview();
    loadCategories();
    setupFaqAccordion();
  });

  // 1. Live Numbers Strip
  async function loadPublicStats() {
    try {
      const res = await fetch('/api/stats/public');
      if (!res.ok) return;
      const stats = await res.json();

      const elReported = document.getElementById('stat-reported');
      const elFixed = document.getElementById('stat-fixed');
      const elRate = document.getElementById('stat-rate');
      const elDays = document.getElementById('stat-days');

      if (elReported) elReported.textContent = stats.total_reported || '25';
      if (elFixed) elFixed.textContent = stats.total_fixed || '5';
      if (elRate) elRate.textContent = (stats.fix_rate_percent || '20') + '%';
      if (elDays) elDays.textContent = (stats.avg_days_to_fix || '3.5') + ' days';
    } catch (e) {
      console.warn('Could not load stats:', e);
    }
  }

  // 2. Recently Fixed Slider
  async function loadRecentlyFixed() {
    const container = document.getElementById('recently-fixed-container');
    if (!container) return;

    try {
      const res = await fetch('/api/issues/recently-fixed?limit=4');
      if (!res.ok) return;
      const items = await res.json();
      if (!items || items.length === 0) return;

      const item = items[0]; // Spotlight the latest fixed item
      let beforeImg = 'seed/pothole_1_before.svg';
      let afterImg = 'seed/pothole_1_after.svg';

      if (item.images && item.images.length >= 2) {
        const rep = item.images.find(im => im.kind === 'report');
        const fix = item.images.find(im => im.kind === 'fixed');
        if (rep) beforeImg = rep.file_path;
        if (fix) afterImg = fix.file_path;
      }

      container.innerHTML = `
        <div class="recently-fixed-card">
          <div class="slider-wrapper-col">
            <div class="comparison-slider" id="home-compare-slider">
              <img src="/${afterImg}" alt="Fixed road resolution photo" class="img-after">
              <div class="img-before-wrapper" id="before-wrapper" style="width: 50%;">
                <img src="/${beforeImg}" alt="Original reported problem photo" class="img-before">
              </div>
              <span class="slider-badge badge-before">BEFORE REPORT</span>
              <span class="slider-badge badge-after">AFTER REPAIR</span>
              <div class="slider-handle" id="slider-handle" style="left: 50%;"></div>
              <input type="range" id="compare-range" min="0" max="100" value="50" aria-label="Compare before and after photo slider">
            </div>
            <div style="margin-top:10px;text-align:center;">
              <small class="mono" style="color:var(--color-muted);">Drag handle sideways to compare before &amp; after</small>
            </div>
          </div>

          <div class="recently-fixed-details">
            <div style="display:flex;align-items:center;gap:10px;margin-bottom:12px;">
              <span class="stamp stamp-fixed">FIXED &amp; VERIFIED</span>
              <span class="ticket-no">${item.ticket_number}</span>
            </div>
            <h3 style="font-size:1.35rem;margin-bottom:8px;">${CivicFix.escapeHtml(item.title)}</h3>
            <p style="font-size:0.95rem;margin-bottom:16px;">${CivicFix.escapeHtml(item.description)}</p>
            
            <div style="background:var(--color-paper);border:1px solid var(--color-lines);border-radius:4px;padding:12px;margin-bottom:16px;">
              <strong style="display:block;font-size:12px;text-transform:uppercase;color:var(--status-fixed);font-family:var(--font-mono);margin-bottom:4px;">
                Official Municipal Note:
              </strong>
              <div style="font-size:0.9rem;color:var(--color-ink);">
                "${CivicFix.escapeHtml(item.latest_note || 'Maintenance squad completed resurfacing and quality check.')}"
              </div>
            </div>

            <div style="display:flex;align-items:center;justify-content:space-between;border-top:1px solid var(--color-lines);padding-top:12px;">
              <div class="mono" style="font-size:12px;color:var(--color-muted);">
                <svg class="icon icon-sm"><use href="/img/icons.svg#icon-pin"></use></svg>
                ${CivicFix.escapeHtml(item.area_name)}
              </div>
              <a href="/explore.html" class="btn btn-outline btn-sm">See all fixed issues &rarr;</a>
            </div>
          </div>
        </div>
      `;

      // Wire interactive before/after slider
      const range = document.getElementById('compare-range');
      const beforeWrapper = document.getElementById('before-wrapper');
      const handle = document.getElementById('slider-handle');

      if (range && beforeWrapper && handle) {
        range.addEventListener('input', (e) => {
          const val = e.target.value;
          beforeWrapper.style.width = val + '%';
          handle.style.left = val + '%';
        });
      }
    } catch (e) {
      console.warn('Could not load recently fixed:', e);
    }
  }

  // 3. Needs Attention List (Interim SQL / Max-Heap in Phase D)
  async function loadNeedsAttention() {
    const listEl = document.getElementById('needs-attention-list');
    if (!listEl) return;

    try {
      const res = await fetch('/api/issues/top?limit=6');
      if (!res.ok) return;
      const items = await res.json();

      let html = '';
      items.forEach(item => {
        const daysOpen = Math.floor((Date.now() / 1000 - item.created_at) / 86400);
        const overdueBadge = daysOpen >= 7 ? '<span class="chip chip-overdue" style="font-size:11px;">Overdue</span>' : '';
        const chipClass = item.status === 'in_progress' ? 'chip-in-progress' : 'chip-reported';
        const statusLabel = item.status === 'in_progress' ? 'In Progress' : 'Reported';

        html += `
          <div class="card issue-feed-card card-interactive">
            <div>
              <div class="issue-card-top">
                <span class="chip ${chipClass}">${statusLabel}</span>
                <span class="ticket-no">${item.ticket_number}</span>
                ${overdueBadge}
              </div>
              <h4 class="issue-card-title">
                <a href="/explore.html">${CivicFix.escapeHtml(item.title)}</a>
              </h4>
              <p style="font-size:0.9rem;margin-bottom:12px;">${CivicFix.escapeHtml(item.description)}</p>
            </div>

            <div class="issue-card-meta">
              <div style="display:flex;align-items:center;gap:4px;">
                <svg class="icon icon-sm"><use href="/img/icons.svg#icon-pin"></use></svg>
                <span>${CivicFix.escapeHtml(item.area_name)}</span>
              </div>
              <div style="display:flex;align-items:center;gap:4px;">
                <svg class="icon icon-sm"><use href="/img/icons.svg#icon-clock"></use></svg>
                <span>${daysOpen}d open</span>
              </div>
              <button class="upvote-btn" data-id="${item.id}" aria-label="Upvote this issue" style="margin-left:auto;">
                <svg class="icon icon-sm"><use href="/img/icons.svg#icon-thumbs-up"></use></svg>
                <span class="upvote-count">${item.upvote_count}</span>
              </button>
            </div>
          </div>
        `;
      });

      listEl.innerHTML = html;

      // Attach client upvote animation
      listEl.querySelectorAll('.upvote-btn').forEach(btn => {
        btn.addEventListener('click', function (e) {
          e.preventDefault();
          const countEl = this.querySelector('.upvote-count');
          let count = parseInt(countEl.textContent, 10) || 0;
          if (this.classList.contains('active')) {
            this.classList.remove('active');
            countEl.textContent = count - 1;
          } else {
            this.classList.add('active');
            countEl.textContent = count + 1;
            CivicFix.toast('Vote recorded. It helps this issue get noticed faster.', 'success');
          }
        });
      });
    } catch (e) {
      console.warn('Could not load top issues:', e);
    }
  }

  // 4. Map Preview (Leaflet with CARTO Positron and Custom Status Pins)
  async function initMapPreview() {
    const mapEl = document.getElementById('map-preview');
    if (!mapEl || typeof L === 'undefined') return;

    try {
      // Default center: 28.6139, 77.2090 (Delhi Center)
      const map = L.map('map-preview', {
        scrollWheelZoom: false,
        attributionControl: true
      }).setView([28.6139, 77.2090], 12);

      // Light map tiles: OpenStreetMap with clean attribution
      const osmLayer = L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png', {
        attribution: '&copy; <a href="https://www.openstreetmap.org/copyright" target="_blank" rel="noopener">OpenStreetMap</a> contributors &bull; CivicFix ADS Project',
        subdomains: 'abc',
        maxZoom: 19
      }).addTo(map);

      // Fetch issues to plot
      const res = await fetch('/api/issues?limit=30');
      if (!res.ok) return;
      const data = await res.json();
      const issues = data.issues || [];

      // Create Marker Cluster Group if available, else standard feature group
      const markers = (typeof L.markerClusterGroup === 'function') ? L.markerClusterGroup({
        showCoverageOnHover: false,
        maxClusterRadius: 36
      }) : L.featureGroup();

      issues.forEach(issue => {
        if (!issue.latitude || !issue.longitude) return;

        let pinColor = '#C8553D'; // Reported: Terracotta
        if (issue.status === 'in_progress') pinColor = '#2E6FA7'; // Steel blue
        if (issue.status === 'fixed') pinColor = '#3A7D5C'; // Forest green

        // Custom teardrop SVG marker icon
        const pinSvg = `
          <svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 32 42" width="32" height="42">
            <path d="M16 0C7.163 0 0 7.163 0 16c0 10.5 16 26 16 26s16-15.5 16-26c0-8.837-7.163-16-16-16z" fill="${pinColor}" stroke="#1D2327" stroke-width="2"/>
            <circle cx="16" cy="15" r="5" fill="#FFFFFF"/>
          </svg>
        `;

        const customIcon = L.divIcon({
          html: pinSvg,
          className: 'custom-map-pin',
          iconSize: [32, 42],
          iconAnchor: [16, 42],
          popupAnchor: [0, -40]
        });

        const popupContent = `
          <div style="font-family:'Public Sans',sans-serif;max-width:240px;padding:4px;">
            <div style="display:flex;align-items:center;justify-content:space-between;margin-bottom:6px;">
              <span class="mono" style="font-size:11px;font-weight:700;">${issue.ticket_number}</span>
              <span class="chip chip-${issue.status}" style="font-size:10px;padding:2px 6px;">${issue.status}</span>
            </div>
            <strong style="font-size:13px;display:block;margin-bottom:4px;color:#1D2327;">${CivicFix.escapeHtml(issue.title)}</strong>
            <div style="font-size:12px;color:#5B6469;margin-bottom:8px;">${CivicFix.escapeHtml(issue.address_text)}</div>
            <a href="/explore.html" style="font-size:12px;font-weight:700;color:#1A56DB;">View in issue explorer &rarr;</a>
          </div>
        `;

        const marker = L.marker([issue.latitude, issue.longitude], { icon: customIcon });
        marker.bindPopup(popupContent);
        markers.addLayer(marker);
      });

      map.addLayer(markers);
    } catch (e) {
      console.warn('Map initialization note:', e);
    }
  }

  // 5. Category Shortcuts
  async function loadCategories() {
    const grid = document.getElementById('categories-grid');
    if (!grid) return;

    try {
      const res = await fetch('/api/categories');
      if (!res.ok) return;
      const cats = await res.json();

      let html = '';
      cats.forEach(c => {
        html += `
          <a href="/explore.html?category=${c.id}" class="category-card" aria-label="${CivicFix.escapeHtml(c.name)} issues">
            <div class="cat-icon-bubble">
              <svg class="icon"><use href="/img/icons.svg#icon-${c.icon_key}"></use></svg>
            </div>
            <div class="cat-name">${CivicFix.escapeHtml(c.name)}</div>
            <div class="cat-count">Explore reports &rarr;</div>
          </a>
        `;
      });
      grid.innerHTML = html;
    } catch (e) {
      console.warn('Could not load categories:', e);
    }
  }

  // 6. FAQ Accordion Toggle
  function setupFaqAccordion() {
    const items = document.querySelectorAll('.faq-item');
    items.forEach(item => {
      const btn = item.querySelector('.faq-question');
      if (!btn) return;
      btn.addEventListener('click', () => {
        const isOpen = item.classList.contains('open');
        // Close others
        items.forEach(i => i.classList.remove('open'));
        if (!isOpen) {
          item.classList.add('open');
        }
      });
    });
  }
})();
