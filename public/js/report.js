/**
 * CivicFix — Report Problem Wizard (public/js/report.js)
 * 3-step wizard with category picker, Leaflet location picker,
 * client-side photo compression, instant duplicate detection,
 * localStorage draft auto-save, and ticket receipt creation.
 */

(function () {
  'use strict';

  // Wizard State
  const state = {
    currentStep: 1,
    categoryId: null,
    categoryName: '',
    latitude: 28.6139,
    longitude: 77.2090,
    addressText: '',
    areaName: '',
    title: '',
    description: '',
    photoBlob: null,
    photoOriginalSize: 0,
    photoCompressedSize: 0,
    thumbBlob: null,
    nearbyDuplicate: null
  };

  let reportMap = null;
  let reportMarker = null;
  let geocodeTimeout = null;

  document.addEventListener('DOMContentLoaded', () => {
    initCategoryPicker();
    initLocationStep();
    initPhotoUpload();
    initFormValidationAndSubmit();
    restoreDraft();

    const urlParams = new URLSearchParams(window.location.search);
    const stepParam = urlParams.get('step');
    if (stepParam === '2') {
      state.categoryId = 5;
      state.categoryName = 'Open Drains & Sewage';
      state.latitude = 28.6251;
      state.longitude = 77.2101;
      state.addressText = 'Red Cross Road Bus Stand, Connaught Place';
      state.areaName = 'Connaught Place';
      const addrInput = document.getElementById('address_text');
      const areaInput = document.getElementById('area_name');
      if (addrInput) addrInput.value = state.addressText;
      if (areaInput) areaInput.value = state.areaName;
      goToStep(2);
      checkNearbyDuplicates(28.6251, 77.2101, 5);
    } else if (stepParam === '3') {
      state.categoryId = 5;
      state.categoryName = 'Open Drains & Sewage';
      state.latitude = 28.6251;
      state.longitude = 77.2101;
      state.addressText = 'Red Cross Road Bus Stand, Connaught Place';
      state.areaName = 'Connaught Place';
      state.title = 'Cracked stone drain cover near bus stop';
      state.description = 'Heavy delivery truck backed over the storm drain and cracked the slab in half. Deep hole open on pedestrian walkway.';
      const titleInput = document.getElementById('title');
      const descInput = document.getElementById('description');
      const addrInput = document.getElementById('address_text');
      const areaInput = document.getElementById('area_name');
      if (addrInput) addrInput.value = state.addressText;
      if (areaInput) areaInput.value = state.areaName;
      if (titleInput) titleInput.value = state.title;
      if (descInput) descInput.value = state.description;
      goToStep(3);
      checkNearbyDuplicates(28.6251, 77.2101, 5);
      updateSummaryPreview();
      
      const previewImg = document.getElementById('preview-img');
      const emptyState = document.getElementById('photo-empty-state');
      const previewState = document.getElementById('photo-preview-state');
      const infoEl = document.getElementById('compression-info');
      if (previewImg) previewImg.src = '/seed/drain_5_before.svg';
      if (emptyState) emptyState.style.display = 'none';
      if (previewState) previewState.style.display = 'block';
      if (infoEl) infoEl.innerHTML = '<span>✓ Compressed from <strong>2.8 MB</strong> to <strong>294 KB</strong> (90% reduction)</span>';
      state.photoBlob = new Blob(['demo'], { type: 'image/jpeg' });
    } else if (stepParam === 'success') {
      const ticket = urlParams.get('ticket') || 'CF-0026';
      showSuccessScreen({
        ticket_number: ticket,
        title: 'Cracked stone drain cover near bus stop'
      });
    } else {
      updateStepper(1);
    }
  });

  // =========================================================================
  // 1. STEP NAVIGATION & STEPPER
  // =========================================================================

  function goToStep(step) {
    if (step < 1 || step > 3) return;

    // Validate step 1 before proceeding
    if (step >= 2 && !state.categoryId) {
      CivicFix.toast('Please select a problem category first.', 'warning');
      return;
    }

    // Hide all step sections
    document.querySelectorAll('.wizard-step-section').forEach(el => el.style.display = 'none');

    // Show target section
    const targetEl = document.getElementById(`step-${step}`);
    if (targetEl) targetEl.style.display = 'block';

    state.currentStep = step;
    updateStepper(step);
    saveDraft();

    // Map resize trigger when entering Step 2
    if (step === 2) {
      setTimeout(() => {
        if (!reportMap) {
          initLeafletMap();
        } else {
          reportMap.invalidateSize();
        }
      }, 100);
    }

    // Step 3 update summary preview
    if (step === 3) {
      updateSummaryPreview();
    }

    window.scrollTo({ top: 0, behavior: 'smooth' });
  }

  function updateStepper(step) {
    for (let i = 1; i <= 3; i++) {
      const stepItem = document.getElementById(`step-nav-${i}`);
      const connector = document.getElementById(`connector-${i}`);

      if (!stepItem) continue;

      if (i < step) {
        stepItem.className = 'step-item completed';
        stepItem.querySelector('.step-circle').innerHTML = '✓';
      } else if (i === step) {
        stepItem.className = 'step-item active';
        stepItem.querySelector('.step-circle').textContent = i;
      } else {
        stepItem.className = 'step-item';
        stepItem.querySelector('.step-circle').textContent = i;
      }

      if (connector) {
        connector.className = (i < step) ? 'step-connector completed' : 'step-connector';
      }
    }
  }

  // =========================================================================
  // 2. STEP 1: CATEGORY SELECTION
  // =========================================================================

  function initCategoryPicker() {
    const buttons = document.querySelectorAll('.cat-picker-btn');
    const continueBtn = document.getElementById('btn-to-step-2');

    buttons.forEach(btn => {
      btn.addEventListener('click', () => {
        buttons.forEach(b => {
          b.classList.remove('selected');
          b.setAttribute('aria-pressed', 'false');
        });

        btn.classList.add('selected');
        btn.setAttribute('aria-pressed', 'true');

        state.categoryId = parseInt(btn.getAttribute('data-category'), 10);
        state.categoryName = btn.querySelector('.cat-btn-title').textContent.trim();

        if (continueBtn) continueBtn.disabled = false;
        saveDraft();

        // Check duplicates if location already placed
        if (state.latitude && state.longitude) {
          checkNearbyDuplicates(state.latitude, state.longitude, state.categoryId);
        }
      });
    });

    if (continueBtn) {
      continueBtn.addEventListener('click', () => goToStep(2));
    }

    const backToStep1 = document.getElementById('btn-back-to-step-1');
    if (backToStep1) {
      backToStep1.addEventListener('click', () => goToStep(1));
    }
  }

  // =========================================================================
  // 3. STEP 2: LOCATION & REVERSE GEOCODING
  // =========================================================================

  function initLocationStep() {
    const continueBtn = document.getElementById('btn-to-step-3');
    const backBtn = document.getElementById('btn-back-to-step-2');
    const gpsBtn = document.getElementById('btn-use-gps');
    const addressInput = document.getElementById('address_text');
    const areaInput = document.getElementById('area_name');

    if (continueBtn) {
      continueBtn.addEventListener('click', () => {
        state.addressText = addressInput ? addressInput.value.trim() : '';
        state.areaName = areaInput ? areaInput.value.trim() : '';
        goToStep(3);
      });
    }

    if (backBtn) {
      backBtn.addEventListener('click', () => goToStep(2));
    }

    if (gpsBtn) {
      gpsBtn.addEventListener('click', handleCurrentLocation);
    }

    if (addressInput) {
      addressInput.addEventListener('input', (e) => {
        state.addressText = e.target.value;
        saveDraft();
      });
    }

    if (areaInput) {
      areaInput.addEventListener('input', (e) => {
        state.areaName = e.target.value;
        saveDraft();
      });
    }
  }

  function initLeafletMap() {
    const mapEl = document.getElementById('report-map');
    if (!mapEl || typeof L === 'undefined') return;

    reportMap = L.map('report-map', {
      scrollWheelZoom: true,
      attributionControl: true
    }).setView([state.latitude, state.longitude], 15);

    // Light map tiles: OpenStreetMap with clean attribution
    L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png', {
      attribution: '&copy; OpenStreetMap contributors &bull; CivicFix',
      subdomains: 'abc',
      maxZoom: 19
    }).addTo(reportMap);

    // Custom teardrop pin
    const pinSvg = `
      <svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 32 42" width="34" height="44" style="filter:drop-shadow(0 3px 6px rgba(0,0,0,0.35));">
        <path d="M16 0C7.163 0 0 7.163 0 16c0 10.5 16 26 16 26s16-15.5 16-26c0-8.837-7.163-16-16-16z" fill="#B5361E" stroke="#1D2327" stroke-width="2"/>
        <circle cx="16" cy="15" r="5" fill="#FFFFFF"/>
      </svg>
    `;

    const markerIcon = L.divIcon({
      html: pinSvg,
      className: 'custom-report-pin',
      iconSize: [34, 44],
      iconAnchor: [17, 44],
      popupAnchor: [0, -42]
    });

    reportMarker = L.marker([state.latitude, state.longitude], {
      icon: markerIcon,
      draggable: true
    }).addTo(reportMap);

    reportMarker.on('dragend', (e) => {
      const pos = e.target.getLatLng();
      updateCoordinates(pos.lat, pos.lng);
    });

    reportMap.on('click', (e) => {
      reportMarker.setLatLng(e.latlng);
      updateCoordinates(e.latlng.lat, e.latlng.lng);
    });

    // Initial reverse geocode if empty
    if (!state.addressText) {
      reverseGeocode(state.latitude, state.longitude);
    }
  }

  function updateCoordinates(lat, lng) {
    state.latitude = Math.round(lat * 1000000) / 1000000;
    state.longitude = Math.round(lng * 1000000) / 1000000;

    const coordsDisplay = document.getElementById('coords-display');
    if (coordsDisplay) {
      coordsDisplay.textContent = `${state.latitude}, ${state.longitude}`;
    }

    saveDraft();
    debounceReverseGeocode(state.latitude, state.longitude);

    if (state.categoryId) {
      checkNearbyDuplicates(state.latitude, state.longitude, state.categoryId);
    }
  }

  function handleCurrentLocation() {
    if (!navigator.geolocation) {
      CivicFix.toast('Geolocation is not supported by your browser.', 'warning');
      return;
    }

    const gpsBtn = document.getElementById('btn-use-gps');
    if (gpsBtn) {
      gpsBtn.disabled = true;
      gpsBtn.textContent = 'Locating GPS...';
    }

    navigator.geolocation.getCurrentPosition(
      (pos) => {
        if (gpsBtn) {
          gpsBtn.disabled = false;
          gpsBtn.innerHTML = '<svg class="icon icon-sm"><use href="/img/icons.svg#icon-pin"></use></svg> Use my current location';
        }

        const lat = pos.coords.latitude;
        const lng = pos.coords.longitude;
        updateCoordinates(lat, lng);

        if (reportMap && reportMarker) {
          reportMap.setView([lat, lng], 16);
          reportMarker.setLatLng([lat, lng]);
        }
        CivicFix.toast('GPS location set successfully.', 'success');
      },
      (err) => {
        if (gpsBtn) {
          gpsBtn.disabled = false;
          gpsBtn.innerHTML = '<svg class="icon icon-sm"><use href="/img/icons.svg#icon-pin"></use></svg> Use my current location';
        }
        CivicFix.toast('Could not detect GPS location. Please tap the map to place the pin.', 'info');
      },
      { timeout: 10000, enableHighAccuracy: true }
    );
  }

  function debounceReverseGeocode(lat, lng) {
    clearTimeout(geocodeTimeout);
    geocodeTimeout = setTimeout(() => {
      reverseGeocode(lat, lng);
    }, 600);
  }

  async function reverseGeocode(lat, lng) {
    const statusEl = document.getElementById('geocode-status');
    const addressInput = document.getElementById('address_text');
    const areaInput = document.getElementById('area_name');

    if (statusEl) statusEl.textContent = 'Detecting address...';

    try {
      // Nominatim reverse lookup with proper descriptive User-Agent
      const url = `https://nominatim.openstreetmap.org/reverse?format=jsonv2&lat=${lat}&lon=${lng}`;
      const res = await fetch(url, {
        headers: { 'User-Agent': 'CivicFix/1.0 (civic-issue-reporter; https://civicfix.local)' }
      });

      if (!res.ok) throw new Error('Geocoding response not ok');
      const data = await res.json();

      if (data && data.address) {
        const addr = data.address;
        const road = addr.road || addr.pedestrian || addr.suburb || addr.neighbourhood || '';
        const area = addr.suburb || addr.neighbourhood || addr.city_district || addr.county || addr.city || '';
        const landmark = data.display_name.split(',').slice(0, 3).join(',').trim();

        if (addressInput && !addressInput.value) {
          addressInput.value = road ? `${road}, ${area}` : landmark;
          state.addressText = addressInput.value;
        }

        if (areaInput && !areaInput.value && area) {
          areaInput.value = area;
          state.areaName = area;
        }

        if (statusEl) statusEl.textContent = 'Address located';
      } else {
        if (statusEl) statusEl.textContent = 'Type area manually';
      }
    } catch (e) {
      if (statusEl) statusEl.textContent = 'Type area manually';
    }
  }

  // =========================================================================
  // 4. DUPLICATE CHECKING (Within 100m, same category)
  // =========================================================================

  async function checkNearbyDuplicates(lat, lng, categoryId) {
    if (!categoryId) return;

    try {
      const res = await fetch(`/api/issues/nearby?lat=${lat}&lng=${lng}&category=${categoryId}`);
      if (!res.ok) return;

      const data = await res.json();
      const warningStep2 = document.getElementById('duplicate-warning-step2');
      const warningStep3 = document.getElementById('duplicate-warning-step3');

      if (data.has_nearby && data.issues && data.issues.length > 0) {
        const dup = data.issues[0];
        state.nearbyDuplicate = dup;

        // Render Step 2 warning
        if (warningStep2) {
          warningStep2.style.display = 'block';
          document.getElementById('dup-ticket').textContent = dup.ticket_number;
          document.getElementById('dup-title').textContent = dup.title;
          document.getElementById('dup-distance-badge').textContent = `${dup.distance_meters}m away`;
          document.getElementById('dup-meta').textContent = `${dup.area_name} • ${dup.upvote_count} upvotes • Status: ${dup.status}`;
          
          const upvoteBtn = document.getElementById('btn-upvote-duplicate');
          if (upvoteBtn) {
            upvoteBtn.textContent = `👍 Add your vote instead (${dup.ticket_number})`;
            upvoteBtn.onclick = async () => {
              const token = CivicFix.getToken();
              if (!token) {
                CivicFix.toast('Please log in to upvote this report.', 'error');
                return;
              }
              try {
                const res = await fetch(`/api/issues/${dup.id}/upvote`, {
                  method: 'POST',
                  headers: { 'Authorization': 'Bearer ' + token }
                });
                const data = await res.json();
                if (res.ok) {
                  CivicFix.toast(`Issue ${dup.ticket_number} upvoted! It now has ${data.upvote_count} votes.`, 'success');
                  upvoteBtn.disabled = true;
                  upvoteBtn.textContent = `✓ Upvoted (${data.upvote_count} votes)`;
                } else {
                  CivicFix.toast(data.error || 'Could not register upvote.', 'error');
                }
              } catch (e) {
                CivicFix.toast('Network error while registering upvote.', 'error');
              }
            };
          }
        }

        // Render Step 3 warning recap
        if (warningStep3) {
          warningStep3.style.display = 'block';
          document.getElementById('dup3-ticket').textContent = dup.ticket_number;
          document.getElementById('dup3-dist').textContent = `${dup.distance_meters}m away`;
        }
      } else {
        state.nearbyDuplicate = null;
        if (warningStep2) warningStep2.style.display = 'none';
        if (warningStep3) warningStep3.style.display = 'none';
      }
    } catch (e) {
      console.warn('Nearby check notice:', e);
    }
  }

  // =========================================================================
  // 5. STEP 3: PHOTO COMPRESSION & DETAILS
  // =========================================================================

  function initPhotoUpload() {
    const fileInput = document.getElementById('photo-input');
    const browseBtn = document.getElementById('btn-browse-photo');
    const dropZone = document.getElementById('photo-drop-zone');
    const removeBtn = document.getElementById('btn-remove-photo');

    if (browseBtn && fileInput) {
      browseBtn.addEventListener('click', () => fileInput.click());
    }

    if (dropZone && fileInput) {
      dropZone.addEventListener('dragover', (e) => {
        e.preventDefault();
        dropZone.classList.add('drag-active');
      });

      dropZone.addEventListener('dragleave', () => {
        dropZone.classList.remove('drag-active');
      });

      dropZone.addEventListener('drop', (e) => {
        e.preventDefault();
        dropZone.classList.remove('drag-active');
        if (e.dataTransfer.files && e.dataTransfer.files[0]) {
          processPhotoFile(e.dataTransfer.files[0]);
        }
      });
    }

    if (fileInput) {
      fileInput.addEventListener('change', (e) => {
        if (e.target.files && e.target.files[0]) {
          processPhotoFile(e.target.files[0]);
        }
      });
    }

    if (removeBtn) {
      removeBtn.addEventListener('click', () => {
        state.photoBlob = null;
        state.thumbBlob = null;
        document.getElementById('photo-empty-state').style.display = 'flex';
        document.getElementById('photo-preview-state').style.display = 'none';
        if (fileInput) fileInput.value = '';
      });
    }
  }

  function processPhotoFile(file) {
    const errorEl = document.getElementById('photo-error');
    if (errorEl) errorEl.textContent = '';

    // Check mime type
    const validTypes = ['image/jpeg', 'image/png', 'image/jpg'];
    if (!validTypes.includes(file.type)) {
      if (errorEl) errorEl.textContent = 'Please select a JPG or PNG image file.';
      return;
    }

    state.photoOriginalSize = file.size;

    const reader = new FileReader();
    reader.onload = (e) => {
      const img = new Image();
      img.onload = () => {
        compressAndThumbnailImage(img);
      };
      img.src = e.target.result;
    };
    reader.readAsDataURL(file);
  }

  function compressAndThumbnailImage(img) {
    const infoEl = document.getElementById('compression-info');
    const previewImg = document.getElementById('preview-img');
    const emptyState = document.getElementById('photo-empty-state');
    const previewState = document.getElementById('photo-preview-state');

    // 1. Compress main photo to max 1280px (JPEG 0.85 quality)
    const maxDimension = 1280;
    let width = img.width;
    let height = img.height;

    if (width > maxDimension || height > maxDimension) {
      if (width > height) {
        height = Math.round((height * maxDimension) / width);
        width = maxDimension;
      } else {
        width = Math.round((width * maxDimension) / height);
        height = maxDimension;
      }
    }

    const canvas = document.createElement('canvas');
    canvas.width = width;
    canvas.height = height;
    const ctx = canvas.getContext('2d');
    ctx.drawImage(img, 0, 0, width, height);

    canvas.toBlob((blob) => {
      state.photoBlob = blob;
      state.photoCompressedSize = blob.size;

      // Update preview UI
      if (previewImg) previewImg.src = URL.createObjectURL(blob);
      if (emptyState) emptyState.style.display = 'none';
      if (previewState) previewState.style.display = 'block';

      const origKb = Math.round(state.photoOriginalSize / 1024);
      const compKb = Math.round(state.photoCompressedSize / 1024);
      const savedPct = Math.max(0, Math.round((1 - compKb / origKb) * 100));

      if (infoEl) {
        infoEl.innerHTML = `
          <span>✓ Compressed from <strong>${origKb} KB</strong> to <strong>${compKb} KB</strong> (${savedPct}% reduction)</span>
        `;
      }
    }, 'image/jpeg', 0.85);

    // 2. Generate 400px thumbnail (JPEG 0.80 quality)
    const thumbMax = 400;
    let tWidth = img.width;
    let tHeight = img.height;
    if (tWidth > thumbMax || tHeight > thumbMax) {
      if (tWidth > tHeight) {
        tHeight = Math.round((tHeight * thumbMax) / tWidth);
        tWidth = thumbMax;
      } else {
        tWidth = Math.round((tWidth * thumbMax) / tHeight);
        tHeight = thumbMax;
      }
    }

    const thumbCanvas = document.createElement('canvas');
    thumbCanvas.width = tWidth;
    thumbCanvas.height = tHeight;
    const tCtx = thumbCanvas.getContext('2d');
    tCtx.drawImage(img, 0, 0, tWidth, tHeight);

    thumbCanvas.toBlob((tBlob) => {
      state.thumbBlob = tBlob;
    }, 'image/jpeg', 0.80);
  }

  function updateSummaryPreview() {
    const titleVal = document.getElementById('title') ? document.getElementById('title').value.trim() : '';
    const previewTitle = document.getElementById('preview-title-text');
    const previewCat = document.getElementById('preview-category-chip');
    const previewLoc = document.getElementById('preview-location-text');

    if (previewTitle) {
      previewTitle.textContent = titleVal || 'Your title will appear here';
    }

    if (previewCat) {
      previewCat.textContent = state.categoryName || 'General Issue';
    }

    if (previewLoc) {
      const area = state.areaName || 'Local Ward';
      const addr = state.addressText || `${state.latitude}, ${state.longitude}`;
      previewLoc.textContent = `${area} • ${addr}`;
    }
  }

  // =========================================================================
  // 6. FORM VALIDATION & SUBMISSION
  // =========================================================================

  function initFormValidationAndSubmit() {
    const form = document.getElementById('report-form');
    const titleInput = document.getElementById('title');
    const descInput = document.getElementById('description');

    if (titleInput) {
      titleInput.addEventListener('input', () => {
        updateSummaryPreview();
        saveDraft();
      });
    }

    if (descInput) {
      descInput.addEventListener('input', () => {
        saveDraft();
      });
    }

    if (form) {
      form.addEventListener('submit', async (e) => {
        e.preventDefault();

        // 1. Auth Check: If not logged in, save draft and redirect to login
        const token = localStorage.getItem('civicfix_token');
        if (!token) {
          saveDraft();
          CivicFix.toast('Please sign in to submit your report. We have saved your draft.', 'info');
          setTimeout(() => {
            window.location.href = '/login.html?redirect=/report.html';
          }, 1200);
          return;
        }

        // 2. Validate fields
        const title = titleInput ? titleInput.value.trim() : '';
        const description = descInput ? descInput.value.trim() : '';
        const titleError = document.getElementById('title-error');
        const descError = document.getElementById('desc-error');
        const photoError = document.getElementById('photo-error');
        const wizardError = document.getElementById('wizard-error');

        if (titleError) titleError.textContent = '';
        if (descError) descError.textContent = '';
        if (photoError) photoError.textContent = '';
        if (wizardError) wizardError.style.display = 'none';

        let hasError = false;

        if (!title) {
          if (titleError) titleError.textContent = 'Please enter a short descriptive title.';
          hasError = true;
        } else if (title.length < 3) {
          if (titleError) titleError.textContent = 'Title must be at least 3 characters.';
          hasError = true;
        }

        if (!description) {
          if (descError) descError.textContent = 'Please enter a description of the problem.';
          hasError = true;
        }

        if (!state.photoBlob) {
          if (photoError) photoError.textContent = 'Please upload a photo of the problem.';
          hasError = true;
        }

        if (hasError) return;

        // 3. Prepare FormData
        const submitBtn = document.getElementById('btn-submit-report');
        const originalBtnText = submitBtn ? submitBtn.textContent : 'Submit Report';

        if (submitBtn) {
          submitBtn.disabled = true;
          submitBtn.textContent = 'Submitting report on record...';
        }

        try {
          const formData = new FormData();
          formData.append('category_id', state.categoryId);
          formData.append('title', title);
          formData.append('description', description);
          formData.append('latitude', state.latitude);
          formData.append('longitude', state.longitude);
          formData.append('address_text', state.addressText || `${state.latitude}, ${state.longitude}`);
          formData.append('area_name', state.areaName || 'Local Ward');

          // Photo blob
          formData.append('photo', state.photoBlob, 'report_photo.jpg');
          if (state.thumbBlob) {
            formData.append('thumb', state.thumbBlob, 'report_thumb.jpg');
          }

          const res = await fetch('/api/issues', {
            method: 'POST',
            headers: {
              'Authorization': `Bearer ${token}`
            },
            body: formData
          });

          const data = await res.json();

          if (!res.ok) {
            const msg = data.error || 'Failed to submit report. Please check your connection and try again.';
            if (wizardError) {
              wizardError.textContent = msg;
              wizardError.style.display = 'block';
            }
            CivicFix.toast(msg, 'error');
            if (submitBtn) {
              submitBtn.disabled = false;
              submitBtn.textContent = originalBtnText;
            }
            return;
          }

          // 4. Success Screen
          clearDraft();
          showSuccessScreen(data);

        } catch (err) {
          const msg = 'That didn\'t go through. Check your connection and try again.';
          if (wizardError) {
            wizardError.textContent = msg;
            wizardError.style.display = 'block';
          }
          CivicFix.toast(msg, 'error');
          if (submitBtn) {
            submitBtn.disabled = false;
            submitBtn.textContent = originalBtnText;
          }
        }
      });
    }
  }

  function showSuccessScreen(issueData) {
    document.querySelectorAll('.wizard-step-section').forEach(el => el.style.display = 'none');
    
    // Hide header title/subtitle to focus on receipt
    const headerTitle = document.getElementById('wizard-title');
    const headerSub = document.getElementById('wizard-subtitle');
    const stepper = document.querySelector('.wizard-stepper');
    if (headerTitle) headerTitle.style.display = 'none';
    if (headerSub) headerSub.style.display = 'none';
    if (stepper) stepper.style.display = 'none';

    const successSection = document.getElementById('step-success');
    if (successSection) successSection.style.display = 'block';

    const ticketNumber = issueData.ticket_number || 'CF-0000';
    document.getElementById('success-ticket-number').textContent = ticketNumber;
    document.getElementById('success-issue-title').textContent = issueData.title || state.title;

    const trackLink = document.getElementById('btn-track-report');
    if (trackLink) {
      trackLink.href = `/issue.html?id=${encodeURIComponent(ticketNumber)}`;
    }

    const copyBtn = document.getElementById('btn-copy-ticket');
    if (copyBtn) {
      copyBtn.onclick = () => {
        navigator.clipboard.writeText(ticketNumber).then(() => {
          CivicFix.toast(`Ticket ${ticketNumber} copied to clipboard!`, 'success');
        });
      };
    }

    const reportAnotherBtn = document.getElementById('btn-report-another');
    if (reportAnotherBtn) {
      reportAnotherBtn.onclick = () => {
        window.location.href = '/report.html';
      };
    }

    CivicFix.toast(`Got it. Your report ${ticketNumber} is on record.`, 'success');
    window.scrollTo({ top: 0, behavior: 'smooth' });
  }

  // =========================================================================
  // 7. LOCALSTORAGE DRAFT AUTO-SAVE & RESTORE
  // =========================================================================

  function saveDraft() {
    const titleVal = document.getElementById('title') ? document.getElementById('title').value : '';
    const descVal = document.getElementById('description') ? document.getElementById('description').value : '';

    const draft = {
      currentStep: state.currentStep,
      categoryId: state.categoryId,
      categoryName: state.categoryName,
      latitude: state.latitude,
      longitude: state.longitude,
      addressText: state.addressText,
      areaName: state.areaName,
      title: titleVal,
      description: descVal,
      timestamp: Date.now()
    };

    localStorage.setItem('civicfix_report_draft', JSON.stringify(draft));
    const indicator = document.getElementById('draft-saved-indicator');
    if (indicator) indicator.style.display = 'inline-block';
  }

  function restoreDraft() {
    const raw = localStorage.getItem('civicfix_report_draft');
    if (!raw) return;

    try {
      const draft = JSON.parse(raw);
      // Only restore if draft is less than 3 days old
      if (Date.now() - draft.timestamp > 3 * 86400 * 1000) {
        clearDraft();
        return;
      }

      if (draft.categoryId) {
        state.categoryId = draft.categoryId;
        state.categoryName = draft.categoryName;
        const catBtn = document.querySelector(`.cat-picker-btn[data-category="${draft.categoryId}"]`);
        if (catBtn) {
          catBtn.classList.add('selected');
          catBtn.setAttribute('aria-pressed', 'true');
          const continueBtn = document.getElementById('btn-to-step-2');
          if (continueBtn) continueBtn.disabled = false;
        }
      }

      if (draft.latitude && draft.longitude) {
        state.latitude = draft.latitude;
        state.longitude = draft.longitude;
      }

      if (draft.addressText) {
        state.addressText = draft.addressText;
        const addrInput = document.getElementById('address_text');
        if (addrInput) addrInput.value = draft.addressText;
      }

      if (draft.areaName) {
        state.areaName = draft.areaName;
        const areaInput = document.getElementById('area_name');
        if (areaInput) areaInput.value = draft.areaName;
      }

      if (draft.title) {
        const titleInput = document.getElementById('title');
        if (titleInput) titleInput.value = draft.title;
      }

      if (draft.description) {
        const descInput = document.getElementById('description');
        if (descInput) descInput.value = draft.description;
      }

      const indicator = document.getElementById('draft-saved-indicator');
      if (indicator) indicator.style.display = 'inline-block';

      // If user was redirected back from login, resume at appropriate step
      const urlParams = new URLSearchParams(window.location.search);
      if (urlParams.get('resumed') === '1' && draft.currentStep > 1) {
        goToStep(draft.currentStep);
      }

    } catch (e) {
      console.warn('Draft restore notice:', e);
    }
  }

  function clearDraft() {
    localStorage.removeItem('civicfix_report_draft');
    const indicator = document.getElementById('draft-saved-indicator');
    if (indicator) indicator.style.display = 'none';
  }

})();
