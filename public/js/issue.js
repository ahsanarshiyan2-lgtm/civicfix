/**
 * CivicFix — Issue Detail & Social Interaction Logic (public/js/issue.js)
 * Phase E: Timeline animation, upvoting with pop, comments, rate limits, and before/after slider.
 */

(function () {
  'use strict';

  let currentIssue = null;
  let miniMap = null;

  document.addEventListener('DOMContentLoaded', () => {
    const params = new URLSearchParams(window.location.search);
    let idStr = params.get('id');

    if (!idStr) {
      showError();
      return;
    }

    // Extract ID (pure number or CF-xxxx)
    let issueId = idStr;
    if (idStr.toUpperCase().startsWith('CF-')) {
      issueId = idStr.substring(3);
    }

    loadIssueDetail(issueId);
    setupCharCounter();
    setupCommentForm(issueId);
    setupShareButton();
  });

  async function loadIssueDetail(issueId) {
    const loadingEl = document.getElementById('issue-loading');
    const contentEl = document.getElementById('issue-content');
    const errorEl = document.getElementById('issue-error');

    const token = CivicFix.getToken();
    const headers = {};
    if (token) headers['Authorization'] = 'Bearer ' + token;

    try {
      const res = await fetch(`/api/issues/${issueId}`, { headers });
      if (!res.ok) {
        showError();
        return;
      }

      currentIssue = await res.json();
      renderIssue(currentIssue);

      if (loadingEl) loadingEl.style.display = 'none';
      if (errorEl) errorEl.style.display = 'none';
      if (contentEl) contentEl.style.display = 'grid';
    } catch (e) {
      console.error('Error loading issue:', e);
      showError();
    }
  }

  function showError() {
    const loadingEl = document.getElementById('issue-loading');
    const contentEl = document.getElementById('issue-content');
    const errorEl = document.getElementById('issue-error');

    if (loadingEl) loadingEl.style.display = 'none';
    if (contentEl) contentEl.style.display = 'none';
    if (errorEl) errorEl.style.display = 'block';
  }

  function renderIssue(data) {
    const issue = data;
    const now = Math.floor(Date.now() / 1000);

    // Title and Breadcrumb
    document.title = `${issue.ticket_number}: ${issue.title} \u2022 CivicFix`;
    const crumbTicket = document.getElementById('crumb-ticket');
    if (crumbTicket) crumbTicket.textContent = issue.ticket_number;

    const titleEl = document.getElementById('issue-title');
    if (titleEl) titleEl.textContent = issue.title;

    const descEl = document.getElementById('issue-description');
    if (descEl) descEl.textContent = issue.description;

    const catNameEl = document.getElementById('category-name');
    if (catNameEl) catNameEl.textContent = issue.category_name || 'General';

    const catIconEl = document.getElementById('category-icon');
    if (catIconEl && issue.icon_key) {
      catIconEl.innerHTML = `<use href="/img/icons.svg#icon-${issue.icon_key}"></use>`;
    }

    const timeAgoEl = document.getElementById('time-ago-readout');
    if (timeAgoEl) {
      timeAgoEl.textContent = `Reported ${formatRelativeTime(issue.created_at)}`;
    }

    const reporterNameEl = document.getElementById('reporter-name');
    if (reporterNameEl) {
      reporterNameEl.textContent = issue.user_name || 'Citizen Contributor';
    }

    const reporterInitialEl = document.getElementById('reporter-initial');
    if (reporterInitialEl && issue.user_name) {
      reporterInitialEl.textContent = issue.user_name.charAt(0).toUpperCase();
    }

    // Sidebar Ticket & Upvotes
    const sidebarTicket = document.getElementById('sidebar-ticket');
    if (sidebarTicket) sidebarTicket.textContent = issue.ticket_number;

    const sidebarUpvotes = document.getElementById('sidebar-upvote-count');
    if (sidebarUpvotes) sidebarUpvotes.textContent = issue.upvote_count;

    const sidebarArea = document.getElementById('sidebar-area-name');
    if (sidebarArea) sidebarArea.textContent = issue.area_name || 'Neighborhood';

    const sidebarAddr = document.getElementById('sidebar-address-text');
    if (sidebarAddr) sidebarAddr.textContent = issue.address_text || 'Reported street coordinates';

    // Status Stamp & Overdue Badge
    const stampEl = document.getElementById('issue-stamp');
    if (stampEl) {
      if (issue.status === 'fixed') {
        stampEl.className = 'stamp stamp-fixed';
        stampEl.textContent = 'FIXED & VERIFIED';
      } else if (issue.status === 'in_progress') {
        stampEl.className = 'stamp stamp-progress';
        stampEl.textContent = 'IN PROGRESS';
      } else {
        stampEl.className = 'stamp stamp-reported';
        stampEl.textContent = 'REPORTED';
      }
    }

    const daysOpen = Math.floor((now - issue.created_at) / 86400);
    const overdueBadge = document.getElementById('issue-overdue-badge');
    if (overdueBadge) {
      if (daysOpen > 7 && issue.status !== 'fixed') {
        overdueBadge.style.display = 'inline-block';
        overdueBadge.textContent = `⚠️ OVERDUE (${daysOpen} DAYS PENDING)`;
      } else {
        overdueBadge.style.display = 'none';
      }
    }

    // Photo Display: Before/After Slider or Hero Photo
    renderPhotos(issue);

    // Mini Map
    initMiniMap(issue.latitude, issue.longitude, issue.status, issue.title);

    // Status Timeline
    renderTimeline(issue.status_history || [], issue.created_at, issue.status);

    // Upvote Button
    setupUpvoteButton(issue.id, issue.upvote_count, issue.user_has_upvoted);

    // Flag Button
    setupFlagButton(issue.id, issue.user_has_flagged);

    // Comments List
    renderComments(issue.comments || []);
  }

  function renderPhotos(issue) {
    const singleWrap = document.getElementById('single-photo-wrap');
    const sliderWrap = document.getElementById('fixed-slider-wrap');
    const heroImg = document.getElementById('issue-hero-img');

    const images = issue.images || [];
    const reportImg = images.find(im => im.kind === 'report');
    const fixedImg = images.find(im => im.kind === 'fixed');

    // If Fixed AND has both report & fixed photos, show Before/After slider!
    if (issue.status === 'fixed' && reportImg && fixedImg) {
      if (singleWrap) singleWrap.style.display = 'none';
      if (sliderWrap) {
        sliderWrap.style.display = 'block';
        const imgBefore = document.getElementById('slider-img-before');
        const imgAfter = document.getElementById('slider-img-after');
        if (imgBefore) imgBefore.src = reportImg.file_path;
        if (imgAfter) imgAfter.src = fixedImg.file_path;

        initComparisonSlider();
      }
    } else {
      if (sliderWrap) sliderWrap.style.display = 'none';
      if (singleWrap) {
        singleWrap.style.display = 'block';
        let src = '/seed/pothole_1_before.svg';
        if (images.length > 0) {
          src = images[0].file_path || images[0].thumb_path || src;
        }
        if (heroImg) {
          heroImg.src = src;
          heroImg.onerror = function() { this.src = '/seed/pothole_1_before.svg'; };
        }
      }
    }
  }

  function initComparisonSlider() {
    const range = document.getElementById('issue-compare-range');
    const beforeWrap = document.getElementById('issue-before-wrapper');
    const handle = document.getElementById('issue-slider-handle');

    if (!range || !beforeWrap || !handle) return;

    range.addEventListener('input', (e) => {
      const val = e.target.value;
      beforeWrap.style.width = val + '%';
      handle.style.left = val + '%';
    });
  }

  function initMiniMap(lat, lng, status, title) {
    const mapEl = document.getElementById('issue-mini-map');
    if (!mapEl || typeof L === 'undefined') return;

    if (miniMap) {
      miniMap.remove();
      miniMap = null;
    }

    miniMap = L.map('issue-mini-map', {
      zoomControl: false,
      scrollWheelZoom: false,
      attributionControl: false
    }).setView([lat, lng], 15);

    L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png', {
      maxZoom: 19
    }).addTo(miniMap);

    let pinColor = '#C8553D';
    if (status === 'in_progress') pinColor = '#2E6FA7';
    if (status === 'fixed') pinColor = '#3A7D5C';

    const pinIcon = L.divIcon({
      className: 'custom-map-pin',
      html: `
        <div class="pin-marker-wrapper">
          <svg viewBox="0 0 32 42" width="28" height="38">
            <path d="M16 0C7.163 0 0 7.163 0 16c0 10.5 16 26 16 26s16-15.5 16-26c0-8.837-7.163-16-16-16z" fill="${pinColor}" stroke="#1D2327" stroke-width="2"/>
            <circle cx="16" cy="15" r="4.5" fill="#FFFFFF"/>
          </svg>
        </div>
      `,
      iconSize: [28, 38],
      iconAnchor: [14, 38]
    });

    L.marker([lat, lng], { icon: pinIcon }).addTo(miniMap);
  }

  function renderTimeline(history, reportedAt, currentStatus) {
    const container = document.getElementById('timeline-steps');
    if (!container) return;

    let steps = [
      {
        status: 'reported',
        label: 'Problem Reported',
        admin_name: 'Citizen Report Logged',
        note: 'Issue coordinates and initial photo verified on public register.',
        timestamp: reportedAt,
        is_done: true
      }
    ];

    history.forEach(item => {
      let label = item.new_status === 'fixed' ? 'Repairs Completed & Verified' :
                  item.new_status === 'in_progress' ? 'Crew Dispatched / Work In Progress' : 'Status Updated';
      steps.push({
        status: item.new_status,
        label: label,
        admin_name: item.admin_name || 'Municipal Supervisor',
        note: item.note,
        timestamp: item.created_at,
        is_done: true
      });
    });

    let html = '';
    steps.forEach((step, idx) => {
      let icon = step.status === 'fixed' ? '✓' : step.status === 'in_progress' ? '⚡' : '📍';
      let statusClass = step.status === 'fixed' ? 'step-fixed' :
                        step.status === 'in_progress' ? 'step-progress' : 'step-reported';

      html += `
        <div class="timeline-step ${statusClass}" style="animation-delay: ${idx * 0.14}s;">
          <div class="step-marker">${icon}</div>
          <div class="step-content">
            <div class="step-header">
              <strong class="step-title">${step.label}</strong>
              <span class="mono step-time">${formatDate(step.timestamp)}</span>
            </div>
            <div class="step-actor">${CivicFix.escapeHtml(step.admin_name)}</div>
            ${step.note ? `<p class="step-note">&ldquo;${CivicFix.escapeHtml(step.note)}&rdquo;</p>` : ''}
          </div>
        </div>
      `;
    });

    container.innerHTML = html;
  }

  function setupUpvoteButton(issueId, currentCount, userHasUpvoted) {
    const btn = document.getElementById('issue-upvote-btn');
    const badge = document.getElementById('sidebar-upvote-count');
    if (!btn) return;

    if (userHasUpvoted) {
      btn.classList.add('active');
    }

    btn.addEventListener('click', async () => {
      const token = CivicFix.getToken();
      if (!token) {
        CivicFix.toast('Please log in to upvote this report.', 'error');
        setTimeout(() => {
          window.location.href = `/login.html?redirect=${encodeURIComponent(window.location.pathname + window.location.search)}`;
        }, 800);
        return;
      }

      btn.disabled = true;
      try {
        const res = await fetch(`/api/issues/${issueId}/upvote`, {
          method: 'POST',
          headers: { 'Authorization': 'Bearer ' + token }
        });

        if (!res.ok) throw new Error('Upvote request failed');
        const data = await res.json();

        if (data.upvoted) {
          btn.classList.add('active');
          CivicFix.toast('Upvote recorded. This boosts repair priority on the scoreboard.', 'success');
        } else {
          btn.classList.remove('active');
          CivicFix.toast('Upvote removed.', 'info');
        }

        if (badge) {
          badge.textContent = data.upvote_count;
          badge.classList.add('pop-anim');
          setTimeout(() => badge.classList.remove('pop-anim'), 400);
        }
      } catch (e) {
        console.error('Upvote error:', e);
        CivicFix.toast('Could not register upvote. Try again.', 'error');
      } finally {
        btn.disabled = false;
      }
    });
  }

  function setupFlagButton(issueId, userHasFlagged) {
    const flagBtn = document.getElementById('flag-spam-btn');
    if (!flagBtn) return;

    if (userHasFlagged) {
      flagBtn.classList.add('flagged');
      flagBtn.textContent = 'Flagged for review';
      flagBtn.disabled = true;
    }

    flagBtn.addEventListener('click', async () => {
      const token = CivicFix.getToken();
      if (!token) {
        CivicFix.toast('Please log in to flag inappropriate reports.', 'error');
        return;
      }

      if (!confirm('Flag this report as inappropriate or spam for administrative review?')) return;

      try {
        const res = await fetch(`/api/issues/${issueId}/flag`, {
          method: 'POST',
          headers: { 'Authorization': 'Bearer ' + token }
        });

        const data = await res.json();
        if (res.ok) {
          flagBtn.classList.add('flagged');
          flagBtn.textContent = 'Flagged for review';
          flagBtn.disabled = true;
          CivicFix.toast('Report flagged for administrative review. Thank you for keeping CivicFix clean.', 'success');
        } else {
          CivicFix.toast(data.error || 'Could not flag report.', 'error');
        }
      } catch (e) {
        CivicFix.toast('Network error while flagging.', 'error');
      }
    });
  }

  function renderComments(comments) {
    const list = document.getElementById('comments-list');
    const countEl = document.getElementById('comments-count');
    if (!list) return;

    if (countEl) countEl.textContent = comments.length;

    if (comments.length === 0) {
      list.innerHTML = `
        <div class="comments-empty-notice">
          No comments yet. Be the first to share an update from this street.
        </div>
      `;
      return;
    }

    let html = '';
    comments.forEach(c => {
      html += `
        <div class="comment-item">
          <div class="comment-header">
            <strong class="comment-author">${CivicFix.escapeHtml(c.user_name || 'Resident')}</strong>
            <span class="mono comment-time">${formatRelativeTime(c.created_at)}</span>
          </div>
          <div class="comment-text">${CivicFix.escapeHtml(c.text)}</div>
        </div>
      `;
    });
    list.innerHTML = html;
  }

  function setupCharCounter() {
    const textarea = document.getElementById('comment-input');
    const counter = document.getElementById('char-counter');
    if (!textarea || !counter) return;

    textarea.addEventListener('input', () => {
      const len = textarea.value.length;
      counter.textContent = `${len} / 500`;
      if (len > 480) {
        counter.style.color = 'var(--status-reported)';
      } else {
        counter.style.color = 'var(--color-muted)';
      }
    });
  }

  function setupCommentForm(issueId) {
    const form = document.getElementById('comment-form');
    const textarea = document.getElementById('comment-input');
    const submitBtn = document.getElementById('submit-comment-btn');
    if (!form || !textarea) return;

    form.addEventListener('submit', async (e) => {
      e.preventDefault();
      const text = textarea.value.trim();
      if (!text) return;

      const token = CivicFix.getToken();
      if (!token) {
        CivicFix.toast('Please log in to post a comment.', 'error');
        setTimeout(() => {
          window.location.href = `/login.html?redirect=${encodeURIComponent(window.location.pathname + window.location.search)}`;
        }, 800);
        return;
      }

      submitBtn.disabled = true;
      submitBtn.textContent = 'Posting...';

      try {
        const res = await fetch(`/api/issues/${issueId}/comments`, {
          method: 'POST',
          headers: {
            'Content-Type': 'application/json',
            'Authorization': 'Bearer ' + token
          },
          body: json_stringify({ comment: text })
        });

        const data = await res.json();
        if (res.ok) {
          CivicFix.toast('Your comment has been posted.', 'success');
          textarea.value = '';
          const counter = document.getElementById('char-counter');
          if (counter) counter.textContent = '0 / 500';

          // Add to current issue list and re-render
          if (currentIssue && currentIssue.comments) {
            currentIssue.comments.push(data.comment);
            renderComments(currentIssue.comments);
          }
        } else {
          CivicFix.toast(data.error || 'Failed to post comment.', 'error');
        }
      } catch (e) {
        console.error('Comment submit error:', e);
        CivicFix.toast('Failed to post comment. Check your connection.', 'error');
      } finally {
        submitBtn.disabled = false;
        submitBtn.textContent = 'Post comment';
      }
    });
  }

  function setupShareButton() {
    const shareBtn = document.getElementById('share-link-btn');
    if (!shareBtn) return;

    shareBtn.addEventListener('click', () => {
      if (navigator.clipboard) {
        navigator.clipboard.writeText(window.location.href).then(() => {
          CivicFix.toast('Report link copied to clipboard!', 'success');
        }).catch(() => {
          prompt('Copy this report link:', window.location.href);
        });
      } else {
        prompt('Copy this report link:', window.location.href);
      }
    });
  }

  function json_stringify(obj) {
    return JSON.stringify(obj);
  }

  function formatRelativeTime(timestamp) {
    if (!timestamp) return 'recently';
    const now = Math.floor(Date.now() / 1000);
    const diff = now - timestamp;
    if (diff < 60) return 'just now';
    if (diff < 3600) return `${Math.floor(diff / 60)} minutes ago`;
    if (diff < 86400) return `${Math.floor(diff / 3600)} hours ago`;
    const days = Math.floor(diff / 86400);
    return days === 1 ? 'yesterday' : `${days} days ago`;
  }

  function formatDate(timestamp) {
    if (!timestamp) return '';
    const d = new Date(timestamp * 1000);
    return d.toLocaleDateString('en-IN', {
      day: 'numeric',
      month: 'short',
      year: 'numeric',
      hour: '2-digit',
      minute: '2-digit'
    });
  }

})();
