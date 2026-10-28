/**
 * CivicFix — Authentication Handler (public/js/auth.js)
 * Connects login.html and register.html to Phase A backend endpoints.
 */

(function () {
  'use strict';

  document.addEventListener('DOMContentLoaded', () => {
    setupPasswordToggle();
    setupLoginForm();
    setupRegisterForm();
  });

  function setupPasswordToggle() {
    const toggleBtns = document.querySelectorAll('.password-toggle-btn');
    toggleBtns.forEach(btn => {
      btn.addEventListener('click', function () {
        const input = this.parentElement.querySelector('input');
        if (!input) return;
        if (input.type === 'password') {
          input.type = 'text';
          this.textContent = 'Hide';
        } else {
          input.type = 'password';
          this.textContent = 'Show';
        }
      });
    });
  }

  function setupLoginForm() {
    const form = document.getElementById('login-form');
    if (!form) return;

    const errorBanner = document.getElementById('auth-error');
    const submitBtn = form.querySelector('button[type="submit"]');

    form.addEventListener('submit', async (e) => {
      e.preventDefault();
      if (errorBanner) errorBanner.style.display = 'none';

      const email = document.getElementById('email').value.trim();
      const password = document.getElementById('password').value;

      if (!email || !password) {
        showError('Both email and password are required.');
        return;
      }

      setLoading(submitBtn, true, 'Signing in...');

      try {
        const res = await fetch('/api/login', {
          method: 'POST',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify({ email, password })
        });

        const data = await res.json();

        if (!res.ok) {
          showError(data.error || 'Invalid email or password.');
          setLoading(submitBtn, false, 'Sign In');
          return;
        }

        // Save token and user details safely in localStorage
        localStorage.setItem('civicfix_token', data.session_token);
        localStorage.setItem('civicfix_user', JSON.stringify(data.user));

        CivicFix.toast('Welcome back, ' + data.user.name + '!', 'success');
        setTimeout(() => {
          const params = new URLSearchParams(window.location.search);
          const redirectUrl = params.get('redirect');
          if (redirectUrl) {
            window.location.href = redirectUrl.includes('?') ? `${redirectUrl}&resumed=1` : `${redirectUrl}?resumed=1`;
          } else {
            window.location.href = '/';
          }
        }, 500);
      } catch (err) {
        showError('Could not reach the server. Please check your connection.');
        setLoading(submitBtn, false, 'Sign In');
      }
    });

    function showError(msg) {
      if (errorBanner) {
        errorBanner.textContent = msg;
        errorBanner.style.display = 'block';
      }
    }
  }

  function setupRegisterForm() {
    const form = document.getElementById('register-form');
    if (!form) return;

    const errorBanner = document.getElementById('auth-error');
    const submitBtn = form.querySelector('button[type="submit"]');

    form.addEventListener('submit', async (e) => {
      e.preventDefault();
      if (errorBanner) errorBanner.style.display = 'none';

      const name = document.getElementById('name').value.trim();
      const email = document.getElementById('email').value.trim();
      const password = document.getElementById('password').value;

      if (!name) {
        showError('Please enter your full name.');
        return;
      }
      if (!email || !email.includes('@')) {
        showError('Please enter a valid email address.');
        return;
      }
      if (password.length < 6) {
        showError('Password must be at least 6 characters long.');
        return;
      }

      setLoading(submitBtn, true, 'Creating account...');

      try {
        const res = await fetch('/api/register', {
          method: 'POST',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify({ name, email, password })
        });

        const data = await res.json();

        if (!res.ok) {
          showError(data.error || 'Could not complete registration.');
          setLoading(submitBtn, false, 'Create Citizen Account');
          return;
        }

        // Save token and user details in localStorage
        localStorage.setItem('civicfix_token', data.session_token);
        localStorage.setItem('civicfix_user', JSON.stringify(data.user));

        CivicFix.toast('Account created! Welcome to CivicFix, ' + data.user.name + '.', 'success');
        setTimeout(() => {
          const params = new URLSearchParams(window.location.search);
          const redirectUrl = params.get('redirect');
          if (redirectUrl) {
            window.location.href = redirectUrl.includes('?') ? `${redirectUrl}&resumed=1` : `${redirectUrl}?resumed=1`;
          } else {
            window.location.href = '/';
          }
        }, 600);
      } catch (err) {
        showError('Server connection error. Please try again.');
        setLoading(submitBtn, false, 'Create Citizen Account');
      }
    });

    function showError(msg) {
      if (errorBanner) {
        errorBanner.textContent = msg;
        errorBanner.style.display = 'block';
      }
    }
  }

  function setLoading(btn, isLoading, text) {
    if (!btn) return;
    btn.disabled = isLoading;
    btn.textContent = text;
    if (isLoading) {
      btn.style.opacity = '0.75';
    } else {
      btn.style.opacity = '1';
    }
  }
})();
