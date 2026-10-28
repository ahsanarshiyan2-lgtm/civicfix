/**
 * CivicFix — Authority Dashboard Logic (js/admin.js)
 * Phase F Admin Operations: Triage, Status updates, Spam moderation & Contact inbox.
 */

(function () {
  'use strict';

  // State Management
  const state = {
    token: null,
    user: null,
    currentPage: 1,
    limit: 10,
    totalPages: 1,
    totalIssues: 0,
    activeTab: 'issues',
    search: '',
    status: 'all',
    category: 0,
    overdue: false,
    categories: []
  };

  // DOM Elements
  const gateScreen = document.getElementById('admin-gate-screen');
  const dashboard = document.getElementById('admin-dashboard');

  const tabBtnIssues = document.getElementById('tab-btn-issues');
  const tabBtnFlagged = document.getElementById('tab-btn-flagged');
  const tabBtnMessages = document.getElementById('tab-btn-messages');

  const sectionIssues = document.getElementById('section-issues');
  const sectionFlagged = document.getElementById('section-flagged');
  const sectionMessages = document.getElementById('section-messages');

  // Status Modal Elements
  const statusModal = document.getElementById('status-modal');
  const statusForm = document.getElementById('status-update-form');
  const modalTicketId = document.getElementById('modal-ticket-id');
  const modalIssueId = document.getElementById('modal-issue-id');
  const modalStatusSelect = document.getElementById('modal-status-select');
  const modalNoteInput = document.getElementById('modal-note-input');
  const modalPhotoInput = document.getElementById('modal-photo-input');
  const modalAfterPhotoContainer = document.getElementById('modal-after-photo-container');
  const modalCloseBtn = document.getElementById('modal-close-btn');
  const modalCancelBtn = document.getElementById('modal-cancel-btn');
  const modalSubmitBtn = document.getElementById('modal-submit-btn');

  // Helper: Escape HTML
  function escapeHtml(str) {
    if (!str) return '';
    return String(str)
      .replace(/&/g, '&amp;')
      .replace(/</g, '&lt;')
      .replace(/>/g, '&gt;')
      .replace(/"/g, '&quot;')
      .replace(/'/g, '&#039;');
  }

  // Helper: Format relative timestamp
  function formatRelativeTime(epochSecs) {
    if (!epochSecs) return 'recently';
    const nowSecs = Math.floor(Date.now() / 1000);
    const diff = nowSecs - epochSecs;
    if (diff < 60) return 'just now';
    if (diff < 3600) return `${Math.floor(diff / 60)}m ago`;
    if (diff < 86400) return `${Math.floor(diff / 3600)}h ago`;
    const days = Math.floor(diff / 86400);
    if (days === 1) return 'yesterday';
    if (days < 30) return `${days}d ago`;
    return new Date(epochSecs * 1000).toLocaleDateString();
  }

  // Toast Notification
  function notify(msg, type = 'info') {
    if (window.CivicFixLayout && typeof window.CivicFixLayout.showToast === 'function') {
      window.CivicFixLayout.showToast(msg, type);
    } else {
      let container = document.querySelector('.toast-container');
      if (!container) {
        container = document.createElement('div');
        container.className = 'toast-container';
        document.body.appendChild(container);
      }
      const t = document.createElement('div');
      t.className = `toast toast-${type}`;
      t.innerHTML = `<span>${escapeHtml(msg)}</span>`;
      container.appendChild(t);
      setTimeout(() => t.remove(), 3500);
    }
  }

  // Check Admin Authorization
  function checkAuth() {
    state.token = localStorage.getItem('civicfix_token');
    const userStr = localStorage.getItem('civicfix_user');
    try {
      state.user = userStr ? JSON.parse(userStr) : null;
    } catch (e) {
      state.user = null;
    }

    if (!state.token || !state.user || state.user.role !== 'admin') {
      gateScreen.style.display = 'block';
      dashboard.style.display = 'none';
      return false;
    }

    gateScreen.style.display = 'none';
    dashboard.style.display = 'block';
    return true;
  }

  // API Call Wrapper with Authorization
  async function apiCall(endpoint, options = {}) {
    options.headers = options.headers || {};
    if (state.token) {
      options.headers['Authorization'] = 'Bearer ' + state.token;
    }
    const res = await fetch(endpoint, options);
    const data = await res.json().catch(() => ({}));
    if (!res.ok) {
      throw { status: res.status, data };
    }
    return data;
  }

  // Fetch Categories for Dropdown
  async function loadCategories() {
    try {
      const cats = await apiCall('/api/categories');
      state.categories = cats;
      const select = document.getElementById('admin-category-filter');
      if (select) {
        select.innerHTML = '<option value="0">All Categories</option>' +
          cats.map(c => `<option value="${c.id}">${escapeHtml(c.name)}</option>`).join('');
      }
    } catch (err) {
      console.warn('Failed to load categories', err);
    }
  }

  // Fetch Metrics & Summary Cards
  async function loadAdminStats() {
    try {
      const stats = await apiCall('/api/admin/stats');
      document.getElementById('metric-total-issues').textContent = stats.total_issues || '0';
      document.getElementById('sub-reported').textContent = `${stats.total_reported || 0} reported`;
      document.getElementById('sub-progress').textContent = `${stats.total_in_progress || 0} in progress`;
      document.getElementById('sub-fixed').textContent = `${stats.total_fixed || 0} fixed`;

      document.getElementById('metric-fix-rate').textContent = `${stats.fix_rate_percent || 0}%`;
      document.getElementById('metric-avg-days').textContent = stats.avg_days_to_fix || '0';

      document.getElementById('metric-overdue-count').textContent = stats.total_overdue || '0';
      document.getElementById('overdue-limit-days').textContent = stats.overdue_days || '7';

      document.getElementById('metric-flagged-count').textContent = stats.total_flagged || '0';
      document.getElementById('metric-messages-count').textContent = stats.total_messages || '0';

      document.getElementById('tab-count-issues').textContent = stats.total_issues || '0';
      document.getElementById('tab-count-flagged').textContent = stats.total_flagged || '0';
      document.getElementById('tab-count-messages').textContent = stats.total_messages || '0';
    } catch (err) {
      console.error('Failed to load admin stats', err);
      notify('Failed to load administrative metrics', 'error');
    }
  }

  // Fetch & Render Main Issues Table
  async function loadIssuesTable() {
    const tbody = document.getElementById('issues-table-body');
    tbody.innerHTML = `<tr><td colspan="7" style="text-align:center; padding:32px;" class="text-muted">Loading municipal issues...</td></tr>`;

    let url = `/api/issues?page=${state.currentPage}&limit=${state.limit}&sort=newest`;
    if (state.status !== 'all') url += `&status=${encodeURIComponent(state.status)}`;
    if (state.category > 0) url += `&category=${state.category}`;
    if (state.search.trim()) url += `&search=${encodeURIComponent(state.search.trim())}`;
    if (state.overdue) url += `&overdue=1`;

    try {
      const data = await apiCall(url);
      const issues = data.issues || [];
      state.totalIssues = data.total || 0;
      state.totalPages = data.total_pages || 1;

      renderPagination(data);

      if (issues.length === 0) {
        tbody.innerHTML = `
          <tr>
            <td colspan="7" style="text-align:center; padding:48px 16px;" class="text-muted">
              <div style="font-size:2rem; margin-bottom:8px;">📋</div>
              <strong>No matching issues found</strong>
              <div style="font-size:13px; margin-top:4px;">Try loosening your filters or search keywords.</div>
            </td>
          </tr>
        `;
        return;
      }

      tbody.innerHTML = issues.map(item => {
        let statusBadgeClass = 'chip-reported';
        let statusLabel = 'Reported';
        if (item.status === 'in_progress') {
          statusBadgeClass = 'chip-in-progress';
          statusLabel = 'In Progress';
        } else if (item.status === 'fixed') {
          statusBadgeClass = 'chip-fixed';
          statusLabel = 'Fixed';
        }

        const isOverdue = Boolean(item.is_overdue);
        const overdueBadge = isOverdue
          ? `<span class="chip chip-sm" style="background:var(--status-overdue-bg); color:var(--status-overdue); border:1px solid var(--status-overdue); font-weight:800; font-size:10px;">⚠️ OVERDUE</span>`
          : '';

        let thumbHtml = '';
        if (item.images && item.images.length > 0) {
          const imgUrl = item.images[0].thumb_path || item.images[0].file_path;
          thumbHtml = `<img src="${escapeHtml(imgUrl)}" alt="thumb" loading="lazy" style="width:40px; height:40px; object-fit:cover; border-radius:3px; border:1px solid var(--color-lines); flex-shrink:0;">`;
        }

        const flagBadge = item.flag_count > 0
          ? `<span class="chip chip-sm" style="background:#FFE6E6; color:#B5361E; border:1px solid #B5361E; font-size:11px;" title="${item.flag_count} user flags">🚩 ${item.flag_count}</span>`
          : `<span class="text-muted" style="font-size:11px;">0</span>`;

        return `
          <tr class="${isOverdue ? 'row-overdue' : ''}" style="${isOverdue ? 'background:rgba(181, 54, 30, 0.03);' : ''}">
            <td>
              <a href="/issue.html?id=${escapeHtml(item.ticket_number)}" class="mono" style="font-weight:700; color:var(--color-ink);" target="_blank">
                ${escapeHtml(item.ticket_number)}
              </a>
            </td>
            <td>
              <div style="display:flex; align-items:center; gap:10px;">
                ${thumbHtml}
                <div>
                  <a href="/issue.html?id=${escapeHtml(item.ticket_number)}" target="_blank" style="font-weight:700; color:var(--color-ink); display:block; line-height:1.3;">
                    ${escapeHtml(item.title)}
                  </a>
                  <span class="text-muted" style="font-size:12px; display:inline-flex; align-items:center; gap:4px; margin-top:2px;">
                    <svg class="icon icon-xs"><use href="/img/icons.svg#icon-pin"></use></svg>
                    ${escapeHtml(item.area_name || item.address_text || 'Delhi')}
                  </span>
                </div>
              </div>
            </td>
            <td>
              <span class="chip chip-sm chip-outline" style="font-size:11px;">
                ${escapeHtml(item.category_name || 'Civic')}
              </span>
            </td>
            <td>
              <div style="display:flex; flex-direction:column; gap:4px; align-items:flex-start;">
                <span class="chip chip-sm ${statusBadgeClass}">
                  ${statusLabel}
                </span>
                ${overdueBadge}
              </div>
            </td>
            <td style="text-align:center;">
              <span class="mono font-bold" style="font-size:13px;">${item.upvote_count || 0}</span>
            </td>
            <td>
              <span class="text-muted mono" style="font-size:12px;">
                ${formatRelativeTime(item.created_at)}
              </span>
            </td>
            <td style="text-align:right;">
              <div style="display:inline-flex; gap:6px;">
                <button class="btn btn-outline btn-sm btn-update-status" 
                        data-id="${item.id}" 
                        data-ticket="${escapeHtml(item.ticket_number)}" 
                        data-status="${escapeHtml(item.status)}"
                        data-title="${escapeHtml(item.title)}"
                        title="Update operational status">
                  Update
                </button>
                <button class="btn btn-secondary btn-sm btn-delete-issue" 
                        data-id="${item.id}" 
                        data-ticket="${escapeHtml(item.ticket_number)}"
                        style="color:#B5361E;"
                        title="Delete issue">
                  ✕
                </button>
              </div>
            </td>
          </tr>
        `;
      }).join('');

      // Bind Update buttons
      tbody.querySelectorAll('.btn-update-status').forEach(btn => {
        btn.addEventListener('click', () => {
          openStatusModal({
            id: btn.dataset.id,
            ticket: btn.dataset.ticket,
            status: btn.dataset.status,
            title: btn.dataset.title
          });
        });
      });

      // Bind Delete buttons
      tbody.querySelectorAll('.btn-delete-issue').forEach(btn => {
        btn.addEventListener('click', () => {
          deleteIssue(btn.dataset.id, btn.dataset.ticket);
        });
      });

    } catch (err) {
      console.error('Failed to load issues', err);
      tbody.innerHTML = `<tr><td colspan="7" style="text-align:center; padding:32px; color:var(--status-reported);">Failed to fetch issues from backend.</td></tr>`;
    }
  }

  // Update Pagination Controls
  function renderPagination(data) {
    const info = document.getElementById('pagination-info');
    const prevBtn = document.getElementById('prev-page-btn');
    const nextBtn = document.getElementById('next-page-btn');

    const start = (state.currentPage - 1) * state.limit + 1;
    const end = Math.min(state.currentPage * state.limit, state.totalIssues);
    info.textContent = state.totalIssues > 0
      ? `Showing ${start} to ${end} of ${state.totalIssues} issues`
      : 'No issues found';

    prevBtn.disabled = state.currentPage <= 1;
    nextBtn.disabled = state.currentPage >= state.totalPages;
  }

  // Fetch & Render Flagged Issues (Spam Queue)
  async function loadFlaggedTable() {
    const tbody = document.getElementById('flagged-table-body');
    tbody.innerHTML = `<tr><td colspan="7" style="text-align:center; padding:32px;" class="text-muted">Loading flagged spam queue...</td></tr>`;

    try {
      const data = await apiCall('/api/admin/flagged');
      const flagged = data.flagged || [];

      document.getElementById('tab-count-flagged').textContent = flagged.length;
      document.getElementById('metric-flagged-count').textContent = flagged.length;

      if (flagged.length === 0) {
        tbody.innerHTML = `
          <tr>
            <td colspan="7" style="text-align:center; padding:48px 16px;" class="text-muted">
              <div style="font-size:2rem; margin-bottom:8px;">✅</div>
              <strong>Spam queue is clean!</strong>
              <div style="font-size:13px; margin-top:4px;">No citizen-flagged reports require moderation at this time.</div>
            </td>
          </tr>
        `;
        return;
      }

      tbody.innerHTML = flagged.map(item => `
        <tr>
          <td>
            <a href="/issue.html?id=${escapeHtml(item.ticket_number)}" class="mono" style="font-weight:700;" target="_blank">
              ${escapeHtml(item.ticket_number)}
            </a>
          </td>
          <td>
            <strong style="display:block; line-height:1.3;">${escapeHtml(item.title)}</strong>
            <p class="text-muted" style="margin:2px 0 0 0; font-size:12px; max-width:360px; overflow:hidden; text-overflow:ellipsis; white-space:nowrap;">
              ${escapeHtml(item.description)}
            </p>
          </td>
          <td>
            <span class="chip chip-sm chip-outline" style="font-size:11px;">
              ${escapeHtml(item.category_name || 'General')}
            </span>
          </td>
          <td style="text-align:center;">
            <span class="chip chip-sm" style="background:#FFE6E6; color:#B5361E; border:1px solid #B5361E; font-weight:800; font-size:12px;">
              🚩 ${item.flag_count}
            </span>
          </td>
          <td>
            <span class="chip chip-sm chip-outline" style="text-transform:capitalize;">
              ${escapeHtml(item.status)}
            </span>
          </td>
          <td>
            <span style="font-size:12px; font-weight:600;">${escapeHtml(item.user_name || 'Citizen')}</span>
          </td>
          <td style="text-align:right;">
            <div style="display:inline-flex; gap:6px;">
              <a href="/issue.html?id=${escapeHtml(item.ticket_number)}" class="btn btn-outline btn-sm" target="_blank">
                View
              </a>
              <button class="btn btn-secondary btn-sm btn-delete-spam" 
                      data-id="${item.id}" 
                      data-ticket="${escapeHtml(item.ticket_number)}"
                      style="color:#B5361E;">
                Delete Spam
              </button>
            </div>
          </td>
        </tr>
      `).join('');

      tbody.querySelectorAll('.btn-delete-spam').forEach(btn => {
        btn.addEventListener('click', () => {
          deleteIssue(btn.dataset.id, btn.dataset.ticket, true);
        });
      });

    } catch (err) {
      console.error('Failed to load flagged queue', err);
      tbody.innerHTML = `<tr><td colspan="7" style="text-align:center; padding:32px; color:var(--status-reported);">Failed to load flagged reports.</td></tr>`;
    }
  }

  // Fetch & Render Contact Messages
  async function loadContactMessages() {
    const container = document.getElementById('messages-container');
    container.innerHTML = `<p class="text-muted" style="text-align:center; padding:32px;">Loading contact messages...</p>`;

    try {
      const data = await apiCall('/api/admin/messages');
      const messages = data.messages || [];

      document.getElementById('tab-count-messages').textContent = messages.length;
      document.getElementById('metric-messages-count').textContent = messages.length;

      if (messages.length === 0) {
        container.innerHTML = `
          <div style="text-align:center; padding:48px 16px;" class="text-muted">
            <div style="font-size:2rem; margin-bottom:8px;">📬</div>
            <strong>No citizen messages yet</strong>
            <div style="font-size:13px; margin-top:4px;">Messages submitted via the Contact page will appear here.</div>
          </div>
        `;
        return;
      }

      container.innerHTML = messages.map(m => `
        <div class="card p-4 mb-3" style="border:var(--border-subtle); background:var(--color-card); border-left:3px solid var(--color-accent);">
          <div style="display:flex; justify-content:space-between; align-items:flex-start; margin-bottom:8px; flex-wrap:wrap; gap:8px;">
            <div>
              <strong style="font-size:1.05rem;">${escapeHtml(m.name)}</strong>
              <a href="mailto:${escapeHtml(m.email)}" class="mono text-muted" style="margin-left:8px; font-size:12px;">
                &lt;${escapeHtml(m.email)}&gt;
              </a>
            </div>
            <span class="mono text-muted" style="font-size:12px;">
              ${new Date(m.created_at * 1000).toLocaleString()}
            </span>
          </div>
          <div style="font-size:0.95rem; line-height:1.5; color:var(--color-ink); white-space:pre-wrap;">${escapeHtml(m.message)}</div>
        </div>
      `).join('');

    } catch (err) {
      console.error('Failed to load messages', err);
      container.innerHTML = `<p style="text-align:center; padding:32px; color:var(--status-reported);">Failed to load inquiries.</p>`;
    }
  }

  // Open Status Update Modal
  function openStatusModal(issue) {
    modalIssueId.value = issue.id;
    modalTicketId.textContent = issue.ticket;
    modalStatusSelect.value = issue.status || 'reported';
    modalNoteInput.value = '';
    modalPhotoInput.value = '';

    modalAfterPhotoContainer.style.display = (modalStatusSelect.value === 'fixed') ? 'block' : 'none';
    statusModal.style.display = 'flex';
    modalNoteInput.focus();
  }

  // Close Status Modal
  function closeStatusModal() {
    statusModal.style.display = 'none';
  }

  // Submit Status Update
  statusForm.addEventListener('submit', async (e) => {
    e.preventDefault();
    const id = modalIssueId.value;
    const newStatus = modalStatusSelect.value;
    const note = modalNoteInput.value.trim();

    if (!note) {
      notify('Please provide an official note explaining this status update.', 'error');
      modalNoteInput.focus();
      return;
    }

    modalSubmitBtn.disabled = true;
    modalSubmitBtn.textContent = 'Saving Update...';

    try {
      const hasPhoto = modalPhotoInput.files && modalPhotoInput.files[0];
      let resData;

      if (hasPhoto) {
        // Multipart request
        const formData = new FormData();
        formData.append('status', newStatus);
        formData.append('note', note);
        formData.append('after_photo', modalPhotoInput.files[0]);

        const res = await fetch(`/api/admin/issues/${id}/status`, {
          method: 'PATCH',
          headers: {
            'Authorization': 'Bearer ' + state.token
          },
          body: formData
        });
        resData = await res.json();
        if (!res.ok) throw { status: res.status, data: resData };
      } else {
        // JSON request
        resData = await apiCall(`/api/admin/issues/${id}/status`, {
          method: 'PATCH',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify({ status: newStatus, note: note })
        });
      }

      notify(`Status for ${modalTicketId.textContent} updated to ${newStatus.replace('_', ' ')}!`, 'success');
      closeStatusModal();
      loadAdminStats();
      loadIssuesTable();
      if (state.activeTab === 'flagged') loadFlaggedTable();

    } catch (err) {
      console.error('Status update failed', err);
      const errMsg = err.data && err.data.error ? err.data.error : 'Failed to save status update.';
      notify(errMsg, 'error');
    } finally {
      modalSubmitBtn.disabled = false;
      modalSubmitBtn.textContent = 'Save Status Update';
    }
  });

  // Delete Issue Action
  async function deleteIssue(id, ticket, isSpam = false) {
    const confirmPrompt = isSpam
      ? `Are you sure you want to permanently delete spam report ${ticket}?\n\nThis will remove the issue, uploaded photos, comments, and data structure indexes permanently.`
      : `Are you sure you want to permanently delete issue ${ticket}?\n\nThis action cannot be undone.`;

    if (!window.confirm(confirmPrompt)) {
      return;
    }

    try {
      const res = await apiCall(`/api/admin/issues/${id}`, { method: 'DELETE' });
      notify(res.message || `Issue ${ticket} has been deleted.`, 'success');
      loadAdminStats();
      loadIssuesTable();
      if (state.activeTab === 'flagged' || isSpam) {
        loadFlaggedTable();
      }
    } catch (err) {
      console.error('Failed to delete issue', err);
      const errMsg = err.data && err.data.error ? err.data.error : 'Failed to delete issue.';
      notify(errMsg, 'error');
    }
  }

  // Tab Switching
  function setupTabs() {
    const tabs = [
      { btn: tabBtnIssues, sec: sectionIssues, name: 'issues' },
      { btn: tabBtnFlagged, sec: sectionFlagged, name: 'flagged' },
      { btn: tabBtnMessages, sec: sectionMessages, name: 'messages' }
    ];

    tabs.forEach(t => {
      t.btn.addEventListener('click', () => {
        tabs.forEach(other => {
          other.btn.classList.remove('active');
          other.btn.setAttribute('aria-selected', 'false');
          other.sec.style.display = 'none';
        });
        t.btn.classList.add('active');
        t.btn.setAttribute('aria-selected', 'true');
        t.sec.style.display = 'block';
        state.activeTab = t.name;

        if (t.name === 'issues') loadIssuesTable();
        else if (t.name === 'flagged') loadFlaggedTable();
        else if (t.name === 'messages') loadContactMessages();
      });
    });
  }

  // Filter & Search Listeners
  function setupFilters() {
    let debounceTimer;
    document.getElementById('admin-search-input').addEventListener('input', (e) => {
      clearTimeout(debounceTimer);
      debounceTimer = setTimeout(() => {
        state.search = e.target.value;
        state.currentPage = 1;
        loadIssuesTable();
      }, 250);
    });

    document.getElementById('admin-status-filter').addEventListener('change', (e) => {
      state.status = e.target.value;
      state.currentPage = 1;
      loadIssuesTable();
    });

    document.getElementById('admin-category-filter').addEventListener('change', (e) => {
      state.category = parseInt(e.target.value, 10) || 0;
      state.currentPage = 1;
      loadIssuesTable();
    });

    document.getElementById('admin-overdue-checkbox').addEventListener('change', (e) => {
      state.overdue = e.target.checked;
      state.currentPage = 1;
      loadIssuesTable();
    });

    document.getElementById('prev-page-btn').addEventListener('click', () => {
      if (state.currentPage > 1) {
        state.currentPage--;
        loadIssuesTable();
      }
    });

    document.getElementById('next-page-btn').addEventListener('click', () => {
      if (state.currentPage < state.totalPages) {
        state.currentPage++;
        loadIssuesTable();
      }
    });

    document.getElementById('refresh-admin-btn').addEventListener('click', () => {
      loadAdminStats();
      if (state.activeTab === 'issues') loadIssuesTable();
      else if (state.activeTab === 'flagged') loadFlaggedTable();
      else if (state.activeTab === 'messages') loadContactMessages();
      notify('Dashboard refreshed', 'info');
    });

    // Dynamic photo upload visibility in modal
    modalStatusSelect.addEventListener('change', (e) => {
      modalAfterPhotoContainer.style.display = (e.target.value === 'fixed') ? 'block' : 'none';
    });

    modalCloseBtn.addEventListener('click', closeStatusModal);
    modalCancelBtn.addEventListener('click', closeStatusModal);
    statusModal.addEventListener('click', (e) => {
      if (e.target === statusModal) closeStatusModal();
    });
  }

  // Initialization
  async function init() {
    if (!checkAuth()) return;
    setupTabs();
    setupFilters();
    await loadCategories();
    loadAdminStats();
    loadIssuesTable();
  }

  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', init);
  } else {
    init();
  }
})();
