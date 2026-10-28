/**
 * CivicFix — Citizen Notifications Feed (public/js/notifications.js)
 */

(function () {
  'use strict';

  document.addEventListener('DOMContentLoaded', () => {
    const token = CivicFix.getToken();
    const promptEl = document.getElementById('notif-auth-prompt');
    const container = document.getElementById('notifications-container');

    if (!token) {
      if (promptEl) promptEl.style.display = 'block';
      if (container) container.style.display = 'none';
      return;
    }

    if (promptEl) promptEl.style.display = 'none';
    if (container) container.style.display = 'block';

    loadNotifications(token);
    setupMarkAllRead(token);
  });

  async function loadNotifications(token) {
    const feed = document.getElementById('notifications-feed');
    const emptyEl = document.getElementById('notifications-empty');
    const markAllBtn = document.getElementById('mark-all-read-btn');

    try {
      const res = await fetch('/api/notifications', {
        headers: { 'Authorization': 'Bearer ' + token }
      });

      if (!res.ok) throw new Error('Failed to load notifications');
      const data = await res.json();
      const list = data.notifications || [];

      if (list.length === 0) {
        if (feed) feed.innerHTML = '';
        if (emptyEl) emptyEl.style.display = 'block';
        if (markAllBtn) markAllBtn.style.display = 'none';
        return;
      }

      if (emptyEl) emptyEl.style.display = 'none';
      if (markAllBtn) markAllBtn.style.display = 'inline-flex';

      let html = '';
      list.forEach(item => {
        const unreadClass = !item.is_read ? 'unread-item' : '';
        html += `
          <div class="card notif-card ${unreadClass}" data-id="${item.id}">
            <div class="notif-left-icon">
              <span class="notif-dot" ${item.is_read ? 'style="visibility:hidden;"' : ''}></span>
              <svg class="icon"><use href="/img/icons.svg#icon-alert"></use></svg>
            </div>
            <div class="notif-content">
              <div class="notif-meta">
                <span class="mono ticket-no">${item.ticket_number}</span>
                <span class="notif-time">${formatRelativeTime(item.created_at)}</span>
              </div>
              <p class="notif-message">${CivicFix.escapeHtml(item.message)}</p>
              <div class="notif-actions">
                <a href="/issue.html?id=${item.ticket_number}" class="btn btn-sm btn-secondary">
                  View issue report &rarr;
                </a>
              </div>
            </div>
          </div>
        `;
      });

      if (feed) feed.innerHTML = html;
    } catch (e) {
      console.error('Error loading notifications:', e);
      CivicFix.toast('Could not load notifications.', 'error');
    }
  }

  function setupMarkAllRead(token) {
    const btn = document.getElementById('mark-all-read-btn');
    if (!btn) return;

    btn.addEventListener('click', async () => {
      btn.disabled = true;
      try {
        const res = await fetch('/api/notifications/read', {
          method: 'POST',
          headers: {
            'Content-Type': 'application/json',
            'Authorization': 'Bearer ' + token
          },
          body: JSON.stringify({})
        });

        if (res.ok) {
          CivicFix.toast('All notifications marked as read.', 'success');
          document.querySelectorAll('.notif-card').forEach(c => c.classList.remove('unread-item'));
          document.querySelectorAll('.notif-dot').forEach(d => d.style.visibility = 'hidden');
          const badge = document.getElementById('notif-unread-count');
          if (badge) badge.style.display = 'none';
        }
      } catch (e) {
        CivicFix.toast('Error updating notifications.', 'error');
      } finally {
        btn.disabled = false;
      }
    });
  }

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

})();
