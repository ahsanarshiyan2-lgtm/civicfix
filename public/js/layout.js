/**
 * CivicFix — Shared Site Layout (Header & Footer)
 * Automatically mounts consistent navigation and honest footer on every page.
 */

(function () {
  'use strict';

  function getUser() {
    try {
      const userStr = localStorage.getItem('civicfix_user');
      return userStr ? JSON.parse(userStr) : null;
    } catch (e) {
      return null;
    }
  }

  function getToken() {
    return localStorage.getItem('civicfix_token') || null;
  }

  function logout() {
    const token = getToken();
    if (token) {
      fetch('/api/logout', {
        method: 'POST',
        headers: {
          'Authorization': 'Bearer ' + token
        }
      }).catch(function () {});
    }
    localStorage.removeItem('civicfix_token');
    localStorage.removeItem('civicfix_user');
    window.location.href = '/login.html';
  }

  function showToast(message, type = 'info') {
    let container = document.querySelector('.toast-container');
    if (!container) {
      container = document.createElement('div');
      container.className = 'toast-container';
      document.body.appendChild(container);
    }

    const toast = document.createElement('div');
    toast.className = `toast toast-${type}`;
    toast.setAttribute('role', 'alert');
    toast.setAttribute('aria-live', 'assertive');
    toast.innerHTML = `<span>${message}</span>`;
    container.appendChild(toast);

    setTimeout(() => {
      toast.style.opacity = '0';
      toast.style.transform = 'translateY(10px)';
      toast.style.transition = 'all 0.3s ease';
      setTimeout(() => toast.remove(), 300);
    }, 3500);
  }

  function renderHeader() {
    let headerEl = document.getElementById('site-header');
    if (!headerEl) {
      headerEl = document.createElement('header');
      headerEl.id = 'site-header';
      headerEl.className = 'site-header';
      document.body.insertBefore(headerEl, document.body.firstChild);
    }

    const user = getUser();
    const currentPath = window.location.pathname;
    const isHomePage = (currentPath === '/' || currentPath === '/index.html' || currentPath.endsWith('/index.html') || currentPath === '');

    const backBtnHtml = !isHomePage ? `
      <button type="button" id="global-back-btn" class="btn btn-sm btn-outline back-btn" aria-label="Go to previous page" title="Go back to previous page" style="display:inline-flex;align-items:center;gap:6px;font-size:12px;font-weight:700;padding:5px 12px;cursor:pointer;margin-right:2px;">
        <span style="font-size:14px;line-height:1;">&larr;</span> Back
      </button>
    ` : '';

    let authHtml = '';
    if (user) {
      const roleBadge = user.role === 'admin' ? '<span class="chip chip-overdue" style="margin-left:4px">Admin</span>' : '';
      authHtml = `
        <div class="user-menu" style="display:flex;align-items:center;gap:12px;">
          <a href="/notifications.html" class="notif-bell-link" aria-label="View notifications" title="Notifications" style="position:relative;display:inline-flex;align-items:center;justify-content:center;padding:6px;border-radius:4px;">
            <svg class="icon icon-sm"><use href="/img/icons.svg#icon-alert"></use></svg>
            <span class="notif-badge" id="notif-unread-count" style="display:none;">0</span>
          </a>
          <a href="/my-reports.html" class="mono" style="font-size:13px;font-weight:700;display:flex;align-items:center;gap:6px;">
            <svg class="icon icon-sm"><use href="/img/icons.svg#icon-user"></use></svg>
            ${escapeHtml(user.name)}${roleBadge}
          </a>
          <button id="logout-btn" class="btn btn-outline btn-sm">Log out</button>
        </div>
      `;
    } else {
      authHtml = `
        <div style="display:flex;align-items:center;gap:8px;">
          <a href="/login.html" class="btn btn-outline btn-sm">Login</a>
          <a href="/register.html" class="btn btn-secondary btn-sm">Register</a>
        </div>
      `;
    }

    headerEl.innerHTML = `
      <div class="container header-inner">
        <div style="display:flex;align-items:center;gap:10px;">
          ${backBtnHtml}
          <a href="/" class="logo-link" aria-label="CivicFix Home">
            <svg><use href="/img/icons.svg#icon-pin"></use></svg>
            <span>Civic<span style="color:var(--status-reported)">Fix</span></span>
          </a>
        </div>

        <nav class="site-nav" id="main-nav" aria-label="Main Navigation">
          <a href="/explore.html" class="nav-link ${currentPath.includes('explore') ? 'active' : ''}">Explore</a>
          <a href="/how-it-works.html" class="nav-link ${currentPath.includes('how-it-works') ? 'active' : ''}">How it works</a>
          <a href="/stats.html" class="nav-link ${currentPath.includes('stats') ? 'active' : ''}">Scoreboard</a>
          ${user && user.role === 'admin' ? `<a href="/admin.html" class="nav-link ${currentPath.includes('admin') ? 'active' : ''}">Admin</a>` : ''}
        </nav>

        <div class="header-actions">
          <a href="/report.html" class="btn btn-primary btn-sm">
            <svg class="icon icon-sm"><use href="/img/icons.svg#icon-pin"></use></svg>
            Report a problem
          </a>
          ${authHtml}
          <button class="mobile-menu-btn" id="mobile-toggle" aria-label="Toggle menu">
            <svg class="icon"><use href="/img/icons.svg#icon-menu"></use></svg>
          </button>
        </div>
      </div>
    `;

    // Global back button listener
    const backBtn = document.getElementById('global-back-btn');
    if (backBtn) {
      backBtn.addEventListener('click', (e) => {
        e.preventDefault();
        if (window.history.length > 1) {
          window.history.back();
        } else {
          window.location.href = '/';
        }
      });
    }

    // Logout listener
    const logoutBtn = document.getElementById('logout-btn');
    if (logoutBtn) {
      logoutBtn.addEventListener('click', logout);
    }

    // Mobile nav toggle
    const toggleBtn = document.getElementById('mobile-toggle');
    const mainNav = document.getElementById('main-nav');
    if (toggleBtn && mainNav) {
      toggleBtn.addEventListener('click', () => {
        mainNav.classList.toggle('open');
      });
    }
  }

  function renderFooter() {
    let footerEl = document.getElementById('site-footer');
    if (!footerEl) {
      footerEl = document.createElement('footer');
      footerEl.id = 'site-footer';
      footerEl.className = 'site-footer';
      document.body.appendChild(footerEl);
    }

    footerEl.innerHTML = `
      <div class="container">
        <div class="footer-grid">
          <div class="footer-col">
            <div style="display:flex;align-items:center;gap:8px;margin-bottom:12px;">
              <svg class="icon" style="color:var(--color-accent);"><use href="/img/icons.svg#icon-pin"></use></svg>
              <h3 style="font-size:1.3rem;margin:0;">CivicFix</h3>
            </div>
            <p style="font-size:0.95rem;line-height:1.6;margin-bottom:16px;">
              Spotted a problem on your street? Put it on record. Drop a pin, add a photo, and watch local issues go from reported to fixed.
            </p>
            <div class="mono" style="font-size:12px;color:var(--color-muted);">
              C++17 • SQLite • Hand-written Data Structures
            </div>
          </div>

          <div class="footer-col">
            <h4>Explore & Track</h4>
            <ul class="footer-links">
              <li><a href="/explore.html">Public Issues Map</a></li>
              <li><a href="/report.html">Report a Problem</a></li>
              <li><a href="/how-it-works.html">How It Works</a></li>
              <li><a href="/stats.html">City Scoreboard</a></li>
              <li><a href="/faq.html">Common Questions (FAQ)</a></li>
              <li><a href="/about.html">About &amp; Architecture</a></li>
              <li><a href="/contact.html">Contact the Team</a></li>
            </ul>
          </div>

          <div class="footer-col">
            <h4>Categories</h4>
            <ul class="footer-links">
              <li><a href="/explore.html?category=1">Roads & Potholes</a></li>
              <li><a href="/explore.html?category=2">Street Lighting</a></li>
              <li><a href="/explore.html?category=3">Garbage & Sanitation</a></li>
              <li><a href="/explore.html?category=4">Water Leakage</a></li>
              <li><a href="/explore.html?category=5">Open Drains</a></li>
            </ul>
          </div>

          <div class="footer-col">
            <h4>Contact &amp; Support</h4>
            <p style="font-size:0.92rem;line-height:1.6;margin-bottom:12px;color:var(--color-muted);">
              Have questions, feedback, or want to report an issue? Reach our project leads directly:
            </p>
            <ul class="footer-links" style="display:flex;flex-direction:column;gap:8px;">
              <li>
                <a href="mailto:ahsanarshiyan2@gmail.com" style="display:inline-flex;align-items:center;gap:6px;font-weight:700;color:var(--color-ink);font-size:0.92rem;">
                  <svg class="icon" style="width:14px;height:14px;color:var(--status-fixed);flex-shrink:0;"><use href="/img/icons.svg#icon-check"></use></svg>
                  ahsanarshiyan2@gmail.com
                </a>
              </li>
              <li>
                <a href="mailto:amanjotkaur.87270@gmail.com" style="display:inline-flex;align-items:center;gap:6px;font-weight:700;color:var(--color-ink);font-size:0.92rem;">
                  <svg class="icon" style="width:14px;height:14px;color:var(--status-fixed);flex-shrink:0;"><use href="/img/icons.svg#icon-check"></use></svg>
                  amanjotkaur.87270@gmail.com
                </a>
              </li>
              <li style="margin-top:4px;">
                <a href="/contact.html" style="font-size:0.88rem;color:var(--color-muted);text-decoration:underline;">
                  Direct message form &rarr;
                </a>
              </li>
            </ul>
          </div>
        </div>

        <div class="footer-bottom">
          <div>CivicFix &bull; <a href="/privacy.html">Privacy</a> &bull; <a href="/terms.html">Terms</a> &bull; <a href="mailto:ahsanarshiyan2@gmail.com">ahsanarshiyan2@gmail.com</a> &bull; <a href="mailto:amanjotkaur.87270@gmail.com">amanjotkaur.87270@gmail.com</a></div>
          <div>Ticket standard: CF-0000 &bull; Built with C++17</div>
        </div>
      </div>
    `;
  }

  function escapeHtml(text) {
    if (!text) return '';
    const map = {
      '&': '&amp;',
      '<': '&lt;',
      '>': '&gt;',
      '"': '&quot;',
      "'": '&#039;'
    };
    return text.replace(/[&<>"']/g, function (m) { return map[m]; });
  }

  // Expose global helper
  window.CivicFix = {
    getUser: getUser,
    getToken: getToken,
    logout: logout,
    toast: showToast,
    escapeHtml: escapeHtml
  };

  async function fetchUnreadNotifications() {
    const token = getToken();
    if (!token) return;
    try {
      const res = await fetch('/api/notifications', {
        headers: { 'Authorization': 'Bearer ' + token }
      });
      if (!res.ok) return;
      const data = await res.json();
      const count = data.unread_count || 0;
      const badge = document.getElementById('notif-unread-count');
      if (badge) {
        if (count > 0) {
          badge.textContent = count > 9 ? '9+' : count;
          badge.style.display = 'inline-flex';
        } else {
          badge.style.display = 'none';
        }
      }
    } catch (e) {}
  }

  // Run layout injection once DOM is ready
  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', () => {
      renderHeader();
      renderFooter();
      fetchUnreadNotifications();
    });
  } else {
    renderHeader();
    renderFooter();
    fetchUnreadNotifications();
  }
})();
