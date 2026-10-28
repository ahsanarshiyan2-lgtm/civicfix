/**
 * CivicFix — Public Scoreboard Visualizations (js/stats.js)
 * Phase F Public Analytics: Chart.js visualizations & Area Scoreboard.
 */

(function () {
  'use strict';

  // Palette Tokens for Chart.js
  const PALETTE = {
    ink: '#1D2327',
    muted: '#5B6469',
    lines: '#E4DED3',
    card: '#FFFFFF',
    paper: '#FBF8F3',
    accent: '#FFC93C',
    reported: '#B5361E',
    reportedBg: 'rgba(181, 54, 30, 0.12)',
    progress: '#1C5A8A',
    progressBg: 'rgba(28, 90, 138, 0.12)',
    fixed: '#2E6B4E',
    fixedBg: 'rgba(46, 107, 78, 0.15)',
    overdue: '#941B1B',
    categoryColors: [
      '#2E6B4E', // Forest Green
      '#1C5A8A', // Steel Blue
      '#FFC93C', // Signal Yellow
      '#B5361E', // Terracotta
      '#6C5CE7', // Iris Purple
      '#00B894', // Mint
      '#E17055', // Coral
      '#636E72'  // Slate
    ]
  };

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

  // Fetch Public Stats API
  async function fetchStats() {
    try {
      const res = await fetch('/api/stats/public');
      if (!res.ok) throw new Error('HTTP ' + res.status);
      return await res.json();
    } catch (err) {
      console.error('Failed to fetch public stats', err);
      return null;
    }
  }

  // Populate Key Metric Counters
  function renderMetrics(data) {
    document.getElementById('stat-total-reported').textContent = data.total_reported || '0';
    document.getElementById('stat-fix-rate').textContent = `${data.fix_rate_percent || 0}%`;
    document.getElementById('stat-total-fixed').textContent = data.total_fixed || '0';
    document.getElementById('stat-avg-days').textContent = `${data.avg_days_to_fix || '0'} days`;
    document.getElementById('stat-total-progress').textContent = data.total_in_progress || '0';
    document.getElementById('stat-total-overdue').textContent = data.total_overdue || '0';
    document.getElementById('stat-overdue-days').textContent = data.overdue_days || '7';
  }

  // Build Chart 1: Categories Breakdown (Bar Chart)
  function renderCategoryChart(categories) {
    const canvas = document.getElementById('chart-categories');
    if (!canvas) return;

    const labels = categories.map(c => c.name);
    const counts = categories.map(c => c.count);
    const bgColors = categories.map((_, i) => PALETTE.categoryColors[i % PALETTE.categoryColors.length]);

    // Build Chart.js Bar Chart
    new Chart(canvas, {
      type: 'bar',
      data: {
        labels: labels,
        datasets: [{
          label: 'Total Reports',
          data: counts,
          backgroundColor: bgColors,
          borderColor: PALETTE.ink,
          borderWidth: 1.5,
          borderRadius: 3
        }]
      },
      options: {
        responsive: true,
        maintainAspectRatio: false,
        plugins: {
          legend: { display: false },
          tooltip: {
            backgroundColor: PALETTE.ink,
            titleFont: { family: 'Public Sans', weight: 'bold' },
            bodyFont: { family: 'Public Sans' },
            padding: 10,
            cornerRadius: 4,
            callbacks: {
              label: (ctx) => ` ${ctx.parsed.y} reported problems`
            }
          }
        },
        scales: {
          x: {
            grid: { display: false },
            ticks: {
              font: { family: 'Public Sans', size: 11, weight: '600' },
              color: PALETTE.ink,
              maxRotation: 30,
              minRotation: 0
            }
          },
          y: {
            beginAtZero: true,
            grid: { color: PALETTE.lines },
            ticks: {
              font: { family: 'JetBrains Mono', size: 11 },
              color: PALETTE.muted,
              precision: 0
            }
          }
        }
      }
    });

    // Plain-words line explanation
    if (categories.length > 0) {
      const topCat = categories[0];
      const secondCat = categories[1] || { name: 'other services', count: 0 };
      document.getElementById('caption-categories').textContent =
        `${topCat.name} (${topCat.count} reports) and ${secondCat.name} represent the highest volume of neighborhood complaints.`;
    }

    // Accessible text alternative table for screen readers
    const srContainer = document.getElementById('sr-table-categories');
    if (srContainer) {
      srContainer.innerHTML = `
        <table>
          <caption>Text alternative: Issues reported per category</caption>
          <thead><tr><th>Category</th><th>Reports</th></tr></thead>
          <tbody>
            ${categories.map(c => `<tr><td>${escapeHtml(c.name)}</td><td>${c.count}</td></tr>`).join('')}
          </tbody>
        </table>
      `;
    }
  }

  // Build Chart 2: Weekly Resolution Activity (Line Chart)
  function renderWeeklyChart(weeks) {
    const canvas = document.getElementById('chart-weekly');
    if (!canvas) return;

    const labels = weeks.map(w => w.week_label || w.week_code || w.week);
    const reportedData = weeks.map(w => w.reported);
    const fixedData = weeks.map(w => w.fixed);

    new Chart(canvas, {
      type: 'line',
      data: {
        labels: labels,
        datasets: [
          {
            label: 'Reported',
            data: reportedData,
            borderColor: PALETTE.reported,
            backgroundColor: PALETTE.reportedBg,
            pointBackgroundColor: PALETTE.reported,
            pointBorderColor: PALETTE.ink,
            pointBorderWidth: 1.5,
            pointRadius: 4.5,
            borderWidth: 2.5,
            fill: true,
            tension: 0.25
          },
          {
            label: 'Fixed',
            data: fixedData,
            borderColor: PALETTE.fixed,
            backgroundColor: PALETTE.fixedBg,
            pointBackgroundColor: PALETTE.fixed,
            pointBorderColor: PALETTE.ink,
            pointBorderWidth: 1.5,
            pointRadius: 4.5,
            borderWidth: 2.5,
            fill: true,
            tension: 0.25
          }
        ]
      },
      options: {
        responsive: true,
        maintainAspectRatio: false,
        plugins: {
          legend: {
            position: 'top',
            labels: {
              font: { family: 'Public Sans', weight: '700', size: 12 },
              color: PALETTE.ink,
              boxWidth: 14,
              boxHeight: 14,
              usePointStyle: true
            }
          },
          tooltip: {
            backgroundColor: PALETTE.ink,
            titleFont: { family: 'Public Sans', weight: 'bold' },
            bodyFont: { family: 'Public Sans' },
            padding: 10,
            cornerRadius: 4
          }
        },
        scales: {
          x: {
            grid: { color: PALETTE.lines },
            ticks: {
              font: { family: 'Public Sans', size: 11, weight: '600' },
              color: PALETTE.ink
            }
          },
          y: {
            beginAtZero: true,
            grid: { color: PALETTE.lines },
            ticks: {
              font: { family: 'JetBrains Mono', size: 11 },
              color: PALETTE.muted,
              precision: 0
            }
          }
        }
      }
    });

    // Plain-words line explanation
    const lastWeek = weeks[weeks.length - 1];
    if (lastWeek) {
      document.getElementById('caption-weekly').textContent =
        `In ${lastWeek.week_label || 'the latest period'}, ${lastWeek.fixed} civic problems were resolved and verified against ${lastWeek.reported} incoming reports.`;
    }

    // Accessible text alternative table
    const srContainer = document.getElementById('sr-table-weekly');
    if (srContainer) {
      srContainer.innerHTML = `
        <table>
          <caption>Text alternative: Weekly reported vs fixed issues</caption>
          <thead><tr><th>Week</th><th>Reported</th><th>Fixed</th></tr></thead>
          <tbody>
            ${weeks.map(w => `<tr><td>${escapeHtml(w.week_label || w.week)}</td><td>${w.reported}</td><td>${w.fixed}</td></tr>`).join('')}
          </tbody>
        </table>
      `;
    }
  }

  // Render Area Scoreboard Table
  function renderAreaScoreboard(areas) {
    const tbody = document.getElementById('scoreboard-table-body');
    if (!tbody) return;

    if (!areas || areas.length === 0) {
      tbody.innerHTML = `<tr><td colspan="6" style="text-align:center; padding:32px;" class="text-muted">No neighborhood data available yet.</td></tr>`;
      return;
    }

    // Sort areas by highest resolution rate, then fixed count, then fastest turnaround
    const sorted = [...areas].sort((a, b) => {
      const rateA = a.total > 0 ? (a.fixed / a.total) : 0;
      const rateB = b.total > 0 ? (b.fixed / b.total) : 0;
      if (rateB !== rateA) return rateB - rateA;
      if (b.fixed !== a.fixed) return b.fixed - a.fixed;
      return (a.avg_days || 99) - (b.avg_days || 99);
    });

    tbody.innerHTML = sorted.map((area, index) => {
      const rank = index + 1;
      const rate = area.total > 0 ? Math.round((area.fixed / area.total) * 100) : 0;

      let rankBadge = `<span class="mono font-bold" style="font-size:13px; color:var(--color-muted);">#${rank}</span>`;
      if (rank === 1) {
        rankBadge = `<span class="chip chip-sm" style="background:#FFEAA7; color:#D63031; border:1px solid #D63031; font-weight:800;">🥇 #1</span>`;
      } else if (rank === 2) {
        rankBadge = `<span class="chip chip-sm" style="background:#DFE6E9; color:#2D3436; border:1px solid #2D3436; font-weight:800;">🥈 #2</span>`;
      } else if (rank === 3) {
        rankBadge = `<span class="chip chip-sm" style="background:#FFEAA7; color:#B7791F; border:1px solid #B7791F; font-weight:800;">🥉 #3</span>`;
      }

      const progressColor = rate >= 70 ? 'var(--status-fixed)' : (rate >= 40 ? 'var(--status-in-progress)' : 'var(--status-reported)');

      return `
        <tr>
          <td style="text-align:center;">${rankBadge}</td>
          <td>
            <strong style="font-size:1rem; color:var(--color-ink);">${escapeHtml(area.area_name || 'General NCR')}</strong>
          </td>
          <td style="text-align:center;">
            <span class="mono font-bold" style="font-size:13px;">${area.total}</span>
          </td>
          <td style="text-align:center;">
            <span class="mono font-bold" style="font-size:13px; color:var(--status-fixed);">${area.fixed}</span>
          </td>
          <td>
            <div style="display:flex; align-items:center; gap:8px;">
              <div style="flex:1; height:8px; background:var(--color-lines); border-radius:4px; overflow:hidden; border:1px solid var(--color-lines-dark);">
                <div style="width:${rate}%; height:100%; background:${progressColor};"></div>
              </div>
              <span class="mono font-bold" style="font-size:12px; width:36px; text-align:right;">${rate}%</span>
            </div>
          </td>
          <td style="text-align:right;">
            <span class="mono font-bold" style="font-size:13px; color:var(--status-in-progress);">
              ${area.avg_days || '3.5'}d
            </span>
          </td>
        </tr>
      `;
    }).join('');
  }

  // Main Page Initialization
  async function init() {
    const data = await fetchStats();
    if (!data) return;

    renderMetrics(data);
    renderCategoryChart(data.issues_per_category || data.category_breakdown || []);
    renderWeeklyChart(data.issues_per_week || []);
    renderAreaScoreboard(data.area_scoreboard || []);
  }

  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', init);
  } else {
    init();
  }
})();
