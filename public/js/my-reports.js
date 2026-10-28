/**
 * CivicFix — Citizen Activity & Followed Reports (public/js/my-reports.js)
 */

(function () {
  'use strict';

  document.addEventListener('DOMContentLoaded', () => {
    const token = CivicFix.getToken();
    const authNotice = document.getElementById('auth-required-notice');
    const dashboard = document.getElementById('activity-dashboard');

    if (!token) {
      if (authNotice) authNotice.style.display = 'block';
      if (dashboard) dashboard.style.display = 'none';
      return;
    }

    if (authNotice) authNotice.style.display = 'none';
    if (dashboard) dashboard.style.display = 'block';

    setupTabs();
    loadActivityData(token);
  });

  function setupTabs() {
    const repBtn = document.getElementById('tab-reported-btn');
    const upvBtn = document.getElementById('tab-upvoted-btn');
    const repPane = document.getElementById('pane-reported');
    const upvPane = document.getElementById('pane-upvoted');

    if (repBtn && upvBtn && repPane && upvPane) {
      repBtn.addEventListener('click', () => {
        repBtn.classList.add('active');
        upvBtn.classList.remove('active');
        repPane.style.display = 'block';
        upvPane.style.display = 'none';
      });

      upvBtn.addEventListener('click', () => {
        upvBtn.classList.add('active');
        repBtn.classList.remove('active');
        upvPane.style.display = 'block';
        repPane.style.display = 'none';
      });
    }
  }

  async function loadActivityData(token) {
    try {
      const res = await fetch('/api/my/issues', {
        headers: { 'Authorization': 'Bearer ' + token }
      });

      if (!res.ok) throw new Error('Failed to load activity');
      const data = await res.json();

      const reported = data.reported || [];
      const upvoted = data.upvoted || [];

      // Update counters
      const repCount = document.getElementById('reported-count');
      const upvCount = document.getElementById('upvoted-count');
      if (repCount) repCount.textContent = reported.length;
      if (upvCount) upvCount.textContent = upvoted.length;

      renderCards('reported-cards-list', 'reported-empty', reported);
      renderCards('upvoted-cards-list', 'upvoted-empty', upvoted);
    } catch (e) {
      console.error('Error loading activity:', e);
      CivicFix.toast('Could not load activity. Please check your connection.', 'error');
    }
  }

  function renderCards(listId, emptyId, issues) {
    const listEl = document.getElementById(listId);
    const emptyEl = document.getElementById(emptyId);
    if (!listEl || !emptyEl) return;

    if (issues.length === 0) {
      listEl.innerHTML = '';
      emptyEl.style.display = 'block';
      return;
    }

    emptyEl.style.display = 'none';

    let html = '';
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

      let thumb = '/seed/pothole_1_before.svg';
      if (item.images && item.images.length > 0) {
        thumb = item.images[0].thumb_path || item.images[0].file_path || thumb;
      }

      html += `
        <article class="card activity-issue-card">
          <div class="activity-card-thumb-wrap">
            <img src="${thumb}" alt="${CivicFix.escapeHtml(item.title)}" onerror="this.onerror=null;this.src='/seed/pothole_1_before.svg';" loading="lazy" class="activity-card-thumb">
            <span class="stamp ${statusClass} activity-stamp">${statusLabel}</span>
          </div>
          <div class="activity-card-body">
            <div class="activity-card-meta">
              <span class="mono ticket-no">${item.ticket_number}</span>
              <span class="activity-cat-tag">📍 ${CivicFix.escapeHtml(item.area_name || 'Central')}</span>
            </div>
            <h3 class="activity-card-title">${CivicFix.escapeHtml(item.title)}</h3>
            <p class="activity-card-desc">${CivicFix.escapeHtml(item.description)}</p>
            <div class="activity-card-footer">
              <span class="upvotes-readout">▲ ${item.upvote_count} upvotes</span>
              <a href="/issue.html?id=${item.ticket_number}" class="btn btn-secondary btn-sm">
                Track report
              </a>
            </div>
          </div>
        </article>
      `;
    });

    listEl.innerHTML = html;
  }

})();
