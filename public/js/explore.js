/**
 * CivicFix — Explore & Search Page Interactive Logic (public/js/explore.js)
 * 
 * ADS INTEGRATIONS:
 * 1. Trie Autocomplete: GET /api/search/suggest?q= (instant live suggestions)
 * 2. Quadtree Range Query: GET /api/issues/map (visible viewport pins)
 * 3. Merge Sort: GET /api/issues?sort= (newest, oldest, most_upvoted, priority)
 * 4. Bi-directional Map & Card Sync with Marker Clustering
 * 5. URL Filter Persistence (shareable links)
 */

(function () {
  'use strict';

  // Global state
  const state = {
    search: '',
    status: 'all',
    category: 0,
    sort: 'newest',
    overdue: false,
    page: 1,
    limit: 12,
    total: 0,
    loadedIssues: [],
    map: null,
    clusterGroup: null,
    markersMap: new Map(), // issue.id -> Leaflet Marker
    activeCardId: null,
    searchDebounceTimer: null
  };

  document.addEventListener('DOMContentLoaded', () => {
    initUrlParams();
    initCategories();
    initMap();
    setupEventListeners();
    loadIssues(true);
  });

  // =========================================================================
  // 1. URL STATE MANAGEMENT
  // =========================================================================
  function initUrlParams() {
    const params = new URLSearchParams(window.location.search);
    if (params.has('search')) state.search = params.get('search');
    if (params.has('status')) state.status = params.get('status');
    if (params.has('category')) state.category = parseInt(params.get('category'), 10) || 0;
    if (params.has('sort')) state.sort = params.get('sort');
    if (params.has('overdue')) state.overdue = params.get('overdue') === '1' || params.get('overdue') === 'true';

    // Reflect into UI
    const searchInput = document.getElementById('explore-search');
    if (searchInput && state.search) {
      searchInput.value = state.search;
      const clearBtn = document.getElementById('clear-search-btn');
      if (clearBtn) clearBtn.style.display = 'block';
    }

    document.querySelectorAll('.status-chips-group .chip').forEach(chip => {
      if (chip.getAttribute('data-status') === state.status) {
        chip.classList.add('active');
      } else {
        chip.classList.remove('active');
      }
    });

    const sortSelect = document.getElementById('sort-filter');
    if (sortSelect) sortSelect.value = state.sort;

    const overdueCheckbox = document.getElementById('overdue-filter');
    if (overdueCheckbox) overdueCheckbox.checked = state.overdue;
  }

  function updateUrlParams() {
    const params = new URLSearchParams();
    if (state.search.trim()) params.set('search', state.search.trim());
    if (state.status && state.status !== 'all') params.set('status', state.status);
    if (state.category > 0) params.set('category', state.category);
    if (state.sort && state.sort !== 'newest') params.set('sort', state.sort);
    if (state.overdue) params.set('overdue', '1');

    const query = params.toString();
    const newUrl = window.location.pathname + (query ? '?' + query : '');
    window.history.replaceState({}, '', newUrl);

    // Show/hide "Clear all filters" button
    const hasFilters = Boolean(state.search.trim() || (state.status !== 'all') || state.category > 0 || state.overdue || state.sort !== 'newest');
    const resetBtn = document.getElementById('reset-all-filters-btn');
    if (resetBtn) resetBtn.style.display = hasFilters ? 'inline-block' : 'none';
  }

  // =========================================================================
  // 2. CATEGORIES INITIALIZATION
  // =========================================================================
  async function initCategories() {
    try {
      const res = await fetch('/api/categories');
      if (!res.ok) return;
      const categories = await res.json();
      const select = document.getElementById('category-filter');
      if (!select) return;

      categories.forEach(cat => {
        const opt = document.createElement('option');
        opt.value = cat.id;
        opt.textContent = cat.name;
        if (state.category === cat.id) opt.selected = true;
        select.appendChild(opt);
      });
    } catch (e) {
      console.warn('Could not load categories:', e);
    }
  }

  // =========================================================================
  // 3. LEAFLET MAP & QUADTREE VIEWPORT SYNC
  // =========================================================================
  function initMap() {
    const mapEl = document.getElementById('explore-map');
    if (!mapEl || typeof L === 'undefined') return;

    // Center on NCR coordinates: 28.6139, 77.2090
    state.map = L.map('explore-map', {
      zoomControl: true,
      scrollWheelZoom: true,
      attributionControl: true
    }).setView([28.6139, 77.2090], 12);

    L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png', {
      attribution: '&copy; <a href="https://www.openstreetmap.org/copyright" target="_blank" rel="noopener">OpenStreetMap</a> contributors &bull; CivicFix ADS',
      maxZoom: 19
    }).addTo(state.map);

    // Marker cluster group
    state.clusterGroup = (typeof L.markerClusterGroup === 'function') ? L.markerClusterGroup({
      showCoverageOnHover: false,
      maxClusterRadius: 40,
      spiderfyOnMaxZoom: true
    }) : L.featureGroup();

    state.map.addLayer(state.clusterGroup);

    // Event: Query visible pins when map is dragged/zoomed
    state.map.on('moveend', () => {
      fetchMapViewportPins();
    });

    fetchMapViewportPins();
  }

  // Fetches map pins using Quadtree range query GET /api/issues/map
  async function fetchMapViewportPins() {
    if (!state.map) return;

    const bounds = state.map.getBounds();
    const params = new URLSearchParams({
      minLat: bounds.getSouth().toFixed(6),
      maxLat: bounds.getNorth().toFixed(6),
      minLng: bounds.getWest().toFixed(6),
      maxLng: bounds.getEast().toFixed(6)
    });

    if (state.status && state.status !== 'all') params.set('status', state.status);
    if (state.category > 0) params.set('category', state.category);

    try {
      const res = await fetch(`/api/issues/map?${params.toString()}`);
      if (!res.ok) return;
      const data = await res.json();
      renderMapPins(data.issues || []);
    } catch (e) {
      console.warn('Could not fetch viewport map pins:', e);
    }
  }

  function renderMapPins(pins) {
    if (!state.clusterGroup) return;

    state.clusterGroup.clearLayers();
    state.markersMap.clear();

    pins.forEach(pin => {
      let pinColor = '#C8553D'; // Reported: Terracotta
      if (pin.status === 'in_progress') pinColor = '#2E6FA7'; // Steel blue
      if (pin.status === 'fixed') pinColor = '#3A7D5C'; // Forest green

      const pinIcon = L.divIcon({
        className: 'custom-map-pin',
        html: `
          <div class="pin-marker-wrapper" data-id="${pin.id}">
            <svg viewBox="0 0 32 42" width="28" height="38">
              <path d="M16 0C7.163 0 0 7.163 0 16c0 10.5 16 26 16 26s16-15.5 16-26c0-8.837-7.163-16-16-16z" fill="${pinColor}" stroke="#1D2327" stroke-width="2"/>
              <circle cx="16" cy="15" r="4.5" fill="#FFFFFF"/>
            </svg>
          </div>
        `,
        iconSize: [28, 38],
        iconAnchor: [14, 38],
        popupAnchor: [0, -36]
      });

      const marker = L.marker([pin.latitude, pin.longitude], { icon: pinIcon });

      const statusStamp = pin.status === 'fixed'
        ? '<span class="stamp stamp-fixed" style="font-size:10px;">FIXED</span>'
        : pin.status === 'in_progress'
        ? '<span class="stamp stamp-progress" style="font-size:10px;">IN PROGRESS</span>'
        : '<span class="stamp stamp-reported" style="font-size:10px;">REPORTED</span>';

      const thumbImg = pin.thumb_path ? `<img src="${pin.thumb_path}" alt="" style="width:100%;height:100px;object-fit:cover;border-radius:3px;margin-bottom:8px;border:1px solid #ddd;">` : '';

      const popupHtml = `
        <div class="map-popup-card">
          ${thumbImg}
          <div style="display:flex;align-items:center;justify-content:space-between;margin-bottom:6px;">
            ${statusStamp}
            <span class="mono" style="font-size:11px;font-weight:700;">${pin.ticket_number}</span>
          </div>
          <h4 style="font-size:13px;font-weight:700;margin:0 0 6px 0;line-height:1.3;">${CivicFix.escapeHtml(pin.title)}</h4>
          <div style="font-size:11px;color:#555;margin-bottom:8px;">
            📍 ${CivicFix.escapeHtml(pin.area_name || 'Neighborhood')} &bull; ▲ ${pin.upvote_count} votes
          </div>
          <button type="button" class="btn btn-sm btn-secondary" onclick="window.CivicFixExplore.focusCard(${pin.id})" style="width:100%;font-size:11px;padding:4px 8px;">
            Highlight in list
          </button>
        </div>
      `;

      marker.bindPopup(popupHtml);

      // Bi-directional sync: clicking a pin scrolls and highlights corresponding list card
      marker.on('click', () => {
        focusCardInList(pin.id);
      });

      state.clusterGroup.addLayer(marker);
      state.markersMap.set(pin.id, marker);
    });
  }

  // =========================================================================
  // 4. TRIE AUTOCOMPLETE SEARCH
  // =========================================================================
  function setupTrieAutocomplete() {
    const searchInput = document.getElementById('explore-search');
    const dropdown = document.getElementById('trie-suggestions');
    const clearBtn = document.getElementById('clear-search-btn');
    if (!searchInput || !dropdown) return;

    searchInput.addEventListener('input', () => {
      const q = searchInput.value.trim();
      if (clearBtn) clearBtn.style.display = q ? 'block' : 'none';

      clearTimeout(state.searchDebounceTimer);
      if (q.length < 2) {
        dropdown.style.display = 'none';
        dropdown.innerHTML = '';
        return;
      }

      state.searchDebounceTimer = setTimeout(async () => {
        try {
          // Hand-written Trie API endpoint
          const res = await fetch(`/api/search/suggest?q=${encodeURIComponent(q)}`);
          if (!res.ok) return;
          const data = await res.json();
          renderTrieSuggestions(data.suggestions || [], q);
        } catch (e) {
          console.warn('Trie autocomplete error:', e);
        }
      }, 200);
    });

    searchInput.addEventListener('keydown', (e) => {
      if (e.key === 'Enter') {
        e.preventDefault();
        dropdown.style.display = 'none';
        state.search = searchInput.value.trim();
        state.page = 1;
        updateUrlParams();
        loadIssues(true);
      } else if (e.key === 'Escape') {
        dropdown.style.display = 'none';
      }
    });

    if (clearBtn) {
      clearBtn.addEventListener('click', () => {
        searchInput.value = '';
        clearBtn.style.display = 'none';
        dropdown.style.display = 'none';
        state.search = '';
        state.page = 1;
        updateUrlParams();
        loadIssues(true);
      });
    }

    // Close suggestions on outside click
    document.addEventListener('click', (e) => {
      if (!searchInput.contains(e.target) && !dropdown.contains(e.target)) {
        dropdown.style.display = 'none';
      }
    });
  }

  function renderTrieSuggestions(suggestions, query) {
    const dropdown = document.getElementById('trie-suggestions');
    if (!dropdown) return;

    if (!suggestions || suggestions.length === 0) {
      dropdown.style.display = 'none';
      dropdown.innerHTML = '';
      return;
    }

    let html = '';
    suggestions.forEach(item => {
      html += `
        <div class="trie-sugg-item" data-id="${item.id}" data-text="${CivicFix.escapeHtml(item.title)}">
          <div class="trie-sugg-top">
            <span class="mono trie-sugg-ticket">${item.ticket_number}</span>
            <span class="trie-sugg-cat">${CivicFix.escapeHtml(item.category || 'General')}</span>
          </div>
          <div class="trie-sugg-title">${CivicFix.escapeHtml(item.title)}</div>
        </div>
      `;
    });

    dropdown.innerHTML = html;
    dropdown.style.display = 'block';

    dropdown.querySelectorAll('.trie-sugg-item').forEach(el => {
      el.addEventListener('click', () => {
        const text = el.getAttribute('data-text');
        const id = parseInt(el.getAttribute('data-id'), 10);
        const searchInput = document.getElementById('explore-search');
        if (searchInput) searchInput.value = text;
        dropdown.style.display = 'none';

        state.search = text;
        state.page = 1;
        updateUrlParams();
        loadIssues(true, () => {
          if (id) focusCardInList(id);
        });
      });
    });
  }

  // =========================================================================
  // 5. LOAD ISSUES (MERGE SORTED)
  // =========================================================================
  async function loadIssues(reset = false, callback = null) {
    const container = document.getElementById('issues-cards-container');
    const emptyState = document.getElementById('empty-state');
    const loadMoreContainer = document.getElementById('load-more-container');
    const countReadout = document.getElementById('issues-count-readout');

    if (reset) {
      state.page = 1;
      state.loadedIssues = [];
      renderSkeletons(container);
      if (emptyState) emptyState.style.display = 'none';
    }

    const params = new URLSearchParams({
      page: state.page,
      limit: state.limit,
      sort: state.sort
    });

    if (state.status && state.status !== 'all') params.set('status', state.status);
    if (state.category > 0) params.set('category', state.category);
    if (state.search.trim()) params.set('search', state.search.trim());

    try {
      const res = await fetch(`/api/issues?${params.toString()}`);
      if (!res.ok) throw new Error('Failed to fetch issues');
      const data = await res.json();

      let issues = data.issues || [];
      state.total = data.total || 0;

      // Filter Overdue client-side if enabled (> 7 days and status != fixed)
      if (state.overdue) {
        const now = Math.floor(Date.now() / 1000);
        issues = issues.filter(iss => {
          const daysOpen = (now - iss.created_at) / 86400;
          return daysOpen > 7 && iss.status !== 'fixed';
        });
      }

      if (reset) {
        state.loadedIssues = issues;
        container.innerHTML = '';
      } else {
        state.loadedIssues = state.loadedIssues.concat(issues);
      }

      if (state.loadedIssues.length === 0) {
        if (emptyState) emptyState.style.display = 'block';
        if (loadMoreContainer) loadMoreContainer.style.display = 'none';
        if (countReadout) countReadout.textContent = '0 issues found';
        return;
      }

      if (emptyState) emptyState.style.display = 'none';
      if (countReadout) {
        countReadout.textContent = `Showing ${state.loadedIssues.length} of ${state.total} issues`;
      }

      appendIssueCards(container, issues);

      // "Load More" visibility
      if (loadMoreContainer) {
        const canLoadMore = state.loadedIssues.length < state.total;
        loadMoreContainer.style.display = canLoadMore ? 'block' : 'none';
      }

      // Sync map pins with latest search/status bounds
      fetchMapViewportPins();

      if (typeof callback === 'function') {
        callback();
      }
    } catch (e) {
      console.error('Error loading issues:', e);
      if (container) container.innerHTML = '<div class="error-notice">Could not load issues. Please check your connection.</div>';
    }
  }

  function renderSkeletons(container) {
    if (!container) return;
    let html = '';
    for (let i = 0; i < 4; ++i) {
      html += `
        <div class="issue-card-skeleton">
          <div class="skeleton-thumb"></div>
          <div class="skeleton-body">
            <div class="skeleton-line line-short"></div>
            <div class="skeleton-line line-title"></div>
            <div class="skeleton-line line-desc"></div>
            <div class="skeleton-line line-meta"></div>
          </div>
        </div>
      `;
    }
    container.innerHTML = html;
  }

  function appendIssueCards(container, issues) {
    const now = Math.floor(Date.now() / 1000);

    issues.forEach(item => {
      let statusClass = 'stamp-reported';
      let statusLabel = 'REPORTED';
      if (item.status === 'in_progress') {
        statusClass = 'stamp-progress';
        statusLabel = 'IN PROGRESS';
      } else if (item.status === 'fixed') {
        statusClass = 'stamp-fixed';
        statusLabel = 'FIXED';
      }

      const daysOpen = Math.floor((now - item.created_at) / 86400);
      const isOverdue = daysOpen > 7 && item.status !== 'fixed';

      let thumbPath = '/seed/pothole_1_before.svg';
      if (item.images && item.images.length > 0) {
        thumbPath = item.images[0].thumb_path || item.images[0].file_path || thumbPath;
      }

      const card = document.createElement('article');
      card.className = 'card explore-issue-card';
      card.id = `issue-card-${item.id}`;
      card.setAttribute('data-id', item.id);
      card.setAttribute('tabindex', '0');

      card.innerHTML = `
        <div class="card-thumb-wrap">
          <img src="${thumbPath}" alt="${CivicFix.escapeHtml(item.title)}" onerror="this.onerror=null;this.src='/seed/pothole_1_before.svg';" loading="lazy" class="card-thumb">
          <div class="card-stamp-overlay">
            <span class="stamp ${statusClass}">${statusLabel}</span>
            ${isOverdue ? '<span class="stamp stamp-overdue">⚠️ OVERDUE</span>' : ''}
          </div>
        </div>
        <div class="card-content">
          <div class="card-meta-top">
            <span class="mono ticket-no">${item.ticket_number}</span>
            <span class="category-tag">
              <svg class="icon icon-sm"><use href="/img/icons.svg#icon-${item.icon_key || 'alert'}"></use></svg>
              ${CivicFix.escapeHtml(item.category_name || 'General')}
            </span>
          </div>

          <h3 class="card-title">${CivicFix.escapeHtml(item.title)}</h3>
          <p class="card-desc">${CivicFix.escapeHtml(item.description)}</p>

          <div class="card-footer">
            <div class="card-loc-time">
              <span class="area-badge">
                <svg class="icon icon-sm"><use href="/img/icons.svg#icon-pin"></use></svg>
                ${CivicFix.escapeHtml(item.area_name || 'Central')}
              </span>
              <span class="time-readout">&bull; ${formatRelativeTime(item.created_at)}</span>
            </div>

            <button type="button" class="upvote-btn" data-id="${item.id}" aria-label="Upvote this issue">
              <svg class="upvote-arrow" viewBox="0 0 24 24"><path d="M12 4l-8 8h6v8h4v-8h6z" fill="currentColor"/></svg>
              <span class="upvote-count">${item.upvote_count}</span>
            </button>
          </div>
        </div>
      `;

      // Bi-directional sync: card click pans map and bounces pin
      card.addEventListener('click', (e) => {
        // Prevent if upvote button was clicked
        if (e.target.closest('.upvote-btn')) return;
        focusPinOnMap(item.id, item.latitude, item.longitude);
      });

      // Upvote handler
      const upBtn = card.querySelector('.upvote-btn');
      if (upBtn) {
        upBtn.addEventListener('click', function (e) {
          e.stopPropagation();
          const countEl = this.querySelector('.upvote-count');
          let count = parseInt(countEl.textContent, 10) || 0;
          if (this.classList.contains('active')) {
            this.classList.remove('active');
            countEl.textContent = count - 1;
          } else {
            this.classList.add('active');
            countEl.textContent = count + 1;
            CivicFix.toast('Vote recorded. It boosts priority on the public scoreboard.', 'success');
          }
        });
      }

      container.appendChild(card);
    });
  }

  // =========================================================================
  // 6. BI-DIRECTIONAL SYNC HELPERS
  // =========================================================================
  function focusPinOnMap(issueId, lat, lng) {
    if (!state.map) return;

    // Highlight card
    highlightCardElement(issueId);

    // Center map and open popup
    state.map.setView([lat, lng], 15, { animate: true });

    const marker = state.markersMap.get(issueId);
    if (marker) {
      if (state.clusterGroup && typeof state.clusterGroup.zoomToShowLayer === 'function') {
        state.clusterGroup.zoomToShowLayer(marker, () => {
          marker.openPopup();
        });
      } else {
        marker.openPopup();
      }
    }
  }

  function focusCardInList(issueId) {
    highlightCardElement(issueId);

    const card = document.getElementById(`issue-card-${issueId}`);
    if (card) {
      card.scrollIntoView({ behavior: 'smooth', block: 'center' });
    }
  }

  function highlightCardElement(issueId) {
    document.querySelectorAll('.explore-issue-card').forEach(c => c.classList.remove('card-highlighted'));
    const target = document.getElementById(`issue-card-${issueId}`);
    if (target) {
      target.classList.add('card-highlighted');
    }
  }

  // =========================================================================
  // 7. EVENT LISTENERS
  // =========================================================================
  function setupEventListeners() {
    setupTrieAutocomplete();

    // Status chips
    document.querySelectorAll('.status-chips-group .chip').forEach(chip => {
      chip.addEventListener('click', function () {
        document.querySelectorAll('.status-chips-group .chip').forEach(c => c.classList.remove('active'));
        this.classList.add('active');
        state.status = this.getAttribute('data-status') || 'all';
        state.page = 1;
        updateUrlParams();
        loadIssues(true);
      });
    });

    // Category dropdown
    const catSelect = document.getElementById('category-filter');
    if (catSelect) {
      catSelect.addEventListener('change', () => {
        state.category = parseInt(catSelect.value, 10) || 0;
        state.page = 1;
        updateUrlParams();
        loadIssues(true);
      });
    }

    // Sort dropdown
    const sortSelect = document.getElementById('sort-filter');
    if (sortSelect) {
      sortSelect.addEventListener('change', () => {
        state.sort = sortSelect.value;
        state.page = 1;
        updateUrlParams();
        loadIssues(true);
      });
    }

    // Overdue checkbox
    const overdueCheckbox = document.getElementById('overdue-filter');
    if (overdueCheckbox) {
      overdueCheckbox.addEventListener('change', () => {
        state.overdue = overdueCheckbox.checked;
        state.page = 1;
        updateUrlParams();
        loadIssues(true);
      });
    }

    // Load More button
    const loadMoreBtn = document.getElementById('load-more-btn');
    if (loadMoreBtn) {
      loadMoreBtn.addEventListener('click', () => {
        state.page += 1;
        loadIssues(false);
      });
    }

    // Reset filters buttons
    const resetAllBtn = document.getElementById('reset-all-filters-btn');
    const emptyClearBtn = document.getElementById('empty-clear-btn');
    const resetHandler = () => {
      state.search = '';
      state.status = 'all';
      state.category = 0;
      state.sort = 'newest';
      state.overdue = false;
      state.page = 1;

      const searchInput = document.getElementById('explore-search');
      if (searchInput) searchInput.value = '';
      const clearBtn = document.getElementById('clear-search-btn');
      if (clearBtn) clearBtn.style.display = 'none';

      document.querySelectorAll('.status-chips-group .chip').forEach(c => {
        c.classList.toggle('active', c.getAttribute('data-status') === 'all');
      });

      if (catSelect) catSelect.value = '0';
      if (sortSelect) sortSelect.value = 'newest';
      if (overdueCheckbox) overdueCheckbox.checked = false;

      updateUrlParams();
      loadIssues(true);
    };

    if (resetAllBtn) resetAllBtn.addEventListener('click', resetHandler);
    if (emptyClearBtn) emptyClearBtn.addEventListener('click', resetHandler);

    // Map locate me button
    const locateBtn = document.getElementById('map-locate-me-btn');
    if (locateBtn && navigator.geolocation) {
      locateBtn.addEventListener('click', () => {
        navigator.geolocation.getCurrentPosition(
          pos => {
            if (state.map) {
              state.map.setView([pos.coords.latitude, pos.coords.longitude], 14, { animate: true });
            }
          },
          err => {
            CivicFix.toast('Could not retrieve current location.', 'error');
          }
        );
      });
    }

    // Map reset bounds
    const resetBoundsBtn = document.getElementById('map-reset-bounds-btn');
    if (resetBoundsBtn) {
      resetBoundsBtn.addEventListener('click', () => {
        if (state.map) state.map.setView([28.6139, 77.2090], 12, { animate: true });
      });
    }

    // Mobile View Switcher (Tabs)
    const tabListBtn = document.getElementById('tab-list-btn');
    const tabMapBtn = document.getElementById('tab-map-btn');
    const mapPane = document.getElementById('explore-map-pane');
    const listPane = document.getElementById('explore-list-pane');

    if (tabListBtn && tabMapBtn && mapPane && listPane) {
      tabListBtn.addEventListener('click', () => {
        tabListBtn.classList.add('active');
        tabMapBtn.classList.remove('active');
        listPane.classList.add('active-pane');
        mapPane.classList.remove('active-pane');
      });

      tabMapBtn.addEventListener('click', () => {
        tabMapBtn.classList.add('active');
        tabListBtn.classList.remove('active');
        mapPane.classList.add('active-pane');
        listPane.classList.remove('active-pane');
        if (state.map) {
          setTimeout(() => state.map.invalidateSize(), 150);
        }
      });
    }
  }

  // Relative time helper
  function formatRelativeTime(timestamp) {
    if (!timestamp) return 'recently';
    const now = Math.floor(Date.now() / 1000);
    const diff = now - timestamp;
    if (diff < 60) return 'just now';
    if (diff < 3600) return `${Math.floor(diff / 60)}m ago`;
    if (diff < 86400) return `${Math.floor(diff / 3600)}h ago`;
    const days = Math.floor(diff / 86400);
    return days === 1 ? 'yesterday' : `${days}d ago`;
  }

  // Expose global helper for popup button
  window.CivicFixExplore = {
    focusCard: focusCardInList
  };

})();
