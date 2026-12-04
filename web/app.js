let authToken = localStorage.getItem('clinic_token') || '';
let currentUser = null;

function showAlert(message, type = 'success') {
  const el = document.getElementById('alert-banner');
  el.textContent = message;
  el.className = `alert ${type}`;
}

async function api(path, options = {}) {
  const headers = { 'Content-Type': 'application/json', ...(options.headers || {}) };
  if (authToken) headers['Authorization'] = `Bearer ${authToken}`;
  const res = await fetch(path, { ...options, headers });
  const text = await res.text();
  const data = text ? JSON.parse(text) : null;
  if (!res.ok) {
    throw new Error((data && data.error) || `Request failed (${res.status})`);
  }
  return data;
}

function setLoggedIn(user, token) {
  authToken = token;
  currentUser = user;
  localStorage.setItem('clinic_token', token);
  document.getElementById('auth-section').classList.add('hidden');
  document.getElementById('dashboard-section').classList.remove('hidden');
  document.getElementById('logout-btn').classList.remove('hidden');
  const badge = document.getElementById('user-badge');
  badge.textContent = `${user.fullName} (${user.role})`;
  badge.classList.remove('hidden');
  refreshAll();
}

function logout() {
  authToken = '';
  currentUser = null;
  localStorage.removeItem('clinic_token');
  document.getElementById('auth-section').classList.remove('hidden');
  document.getElementById('dashboard-section').classList.add('hidden');
  document.getElementById('logout-btn').classList.add('hidden');
  document.getElementById('user-badge').classList.add('hidden');
}

async function refreshPatients() {
  const rows = await api('/api/patients');
  document.getElementById('patients-tbody').innerHTML = rows
    .map(p => `<tr><td>${p.id}</td><td>${p.name}</td><td>${p.phone}</td><td>${p.email}</td><td>${p.dateOfBirth}</td><td>${p.insuranceId || '-'}</td></tr>`)
    .join('');
}

async function refreshDoctors() {
  const rows = await api('/api/doctors');
  document.getElementById('doctors-tbody').innerHTML = rows
    .map(d => `<tr><td>${d.id}</td><td>${d.name}</td><td>${d.specialty}</td><td>${d.consultationFee}</td><td>${d.phone}</td><td>${d.email}</td></tr>`)
    .join('');
}

async function refreshAppointments() {
  const rows = await api('/api/appointments');
  document.getElementById('appointments-tbody').innerHTML = rows
    .map(a => `<tr>
      <td>${a.id}</td><td>${a.patientId}</td><td>${a.doctorId}</td>
      <td>${a.date}</td><td>${a.startTime}-${a.endTime}</td><td>${a.status}</td>
      <td>
        ${a.status === 'scheduled' ? `<button class="btn btn-sm btn-primary" onclick="completeAppt(${a.id})">Complete</button>
        <button class="btn btn-sm btn-secondary" onclick="cancelAppt(${a.id})">Cancel</button>` : ''}
      </td>
    </tr>`).join('');
}

async function refreshInvoices() {
  const rows = await api('/api/invoices');
  document.getElementById('invoices-tbody').innerHTML = rows
    .map(i => `<tr>
      <td>${i.id}</td><td>${i.appointmentId}</td><td>${i.subtotal}</td>
      <td>${i.discountAmount}</td><td>${i.totalAmount}</td><td>${i.discountType}</td><td>${i.status}</td>
      <td>${i.status === 'unpaid' ? `<button class="btn btn-sm btn-primary" id="pay-inv-${i.id}" onclick="payInvoice(${i.id})">Pay Card</button>` : 'Paid'}</td>
    </tr>`).join('');
}

async function refreshNotifications() {
  const rows = await api('/api/notifications');
  document.getElementById('notifications-tbody').innerHTML = rows
    .map(n => `<tr><td>${n.id}</td><td>${n.channel}</td><td>${n.recipient}</td><td>${n.subject}</td><td>${n.status}</td><td>${n.sentAt}</td></tr>`)
    .join('');
}

async function refreshReports() {
  const s = await api('/api/reports/summary');
  document.getElementById('rep-patients').textContent = s.patientCount;
  document.getElementById('rep-doctors').textContent = s.doctorCount;
  document.getElementById('rep-appts').textContent = s.appointments.total;
  document.getElementById('rep-billed').textContent = s.revenue.totalBilled.toFixed(2);
  document.getElementById('rep-collected').textContent = s.revenue.totalCollected.toFixed(2);
  document.getElementById('rep-discounts').textContent = s.revenue.totalDiscounts.toFixed(2);
}

async function refreshAll() {
  await Promise.all([
    refreshPatients(), refreshDoctors(), refreshAppointments(),
    refreshInvoices(), refreshNotifications(), refreshReports()
  ]);
}

window.completeAppt = async (id) => {
  await api(`/api/appointments/${id}/complete`, { method: 'PATCH' });
  showAlert(`Appointment #${id} completed`);
  await refreshAll();
};

window.cancelAppt = async (id) => {
  await api(`/api/appointments/${id}/cancel`, { method: 'PATCH', body: JSON.stringify({ reason: 'Cancelled via UI' }) });
  showAlert(`Appointment #${id} cancelled`);
  await refreshAll();
};

window.payInvoice = async (id) => {
  await api(`/api/invoices/${id}/pay`, { method: 'POST', body: JSON.stringify({ method: 'card', cardToken: 'tok_visa' }) });
  showAlert(`Invoice #${id} paid`);
  await refreshAll();
};

document.querySelectorAll('.tab').forEach(btn => {
  btn.addEventListener('click', () => {
    document.querySelectorAll('.tab').forEach(b => b.classList.remove('active'));
    document.querySelectorAll('.tab-panel').forEach(p => p.classList.remove('active'));
    btn.classList.add('active');
    document.getElementById(btn.dataset.tab).classList.add('active');
  });
});

document.getElementById('logout-btn').addEventListener('click', logout);

document.getElementById('login-form').addEventListener('submit', async (e) => {
  e.preventDefault();
  try {
    const res = await api('/api/auth/login', {
      method: 'POST',
      body: JSON.stringify({
        username: document.getElementById('login-username').value,
        password: document.getElementById('login-password').value
      })
    });
    setLoggedIn(res.user, res.token);
    showAlert('Signed in successfully');
  } catch (err) { showAlert(err.message, 'error'); }
});

document.getElementById('register-form').addEventListener('submit', async (e) => {
  e.preventDefault();
  try {
    await api('/api/auth/register', {
      method: 'POST',
      body: JSON.stringify({
        username: document.getElementById('reg-username').value,
        password: document.getElementById('reg-password').value,
        fullName: document.getElementById('reg-fullname').value,
        role: document.getElementById('reg-role').value
      })
    });
    showAlert('User registered! You can now sign in.');
  } catch (err) { showAlert(err.message, 'error'); }
});

document.getElementById('patient-form').addEventListener('submit', async (e) => {
  e.preventDefault();
  try {
    await api('/api/patients', {
      method: 'POST',
      body: JSON.stringify({
        name: document.getElementById('pat-name').value,
        phone: document.getElementById('pat-phone').value,
        email: document.getElementById('pat-email').value,
        dateOfBirth: document.getElementById('pat-dob').value,
        insuranceId: document.getElementById('pat-insurance').value
      })
    });
    e.target.reset();
    showAlert('Patient created');
    await refreshAll();
  } catch (err) { showAlert(err.message, 'error'); }
});

document.getElementById('doctor-form').addEventListener('submit', async (e) => {
  e.preventDefault();
  try {
    const doc = await api('/api/doctors', {
      method: 'POST',
      body: JSON.stringify({
        name: document.getElementById('doc-name').value,
        specialty: document.getElementById('doc-specialty').value,
        consultationFee: parseFloat(document.getElementById('doc-fee').value),
        phone: document.getElementById('doc-phone').value,
        email: document.getElementById('doc-email').value
      })
    });
    document.getElementById('sched-doc-id').value = doc.id;
    e.target.reset();
    showAlert(`Doctor #${doc.id} created`);
    await refreshAll();
  } catch (err) { showAlert(err.message, 'error'); }
});

document.getElementById('schedule-form').addEventListener('submit', async (e) => {
  e.preventDefault();
  try {
    const docId = document.getElementById('sched-doc-id').value;
    await api(`/api/doctors/${docId}/schedules`, {
      method: 'POST',
      body: JSON.stringify({
        dayOfWeek: parseInt(document.getElementById('sched-dow').value, 10),
        startTime: document.getElementById('sched-start').value,
        endTime: document.getElementById('sched-end').value,
        slotMinutes: 30
      })
    });
    showAlert(`Schedule added for Doctor #${docId}`);
  } catch (err) { showAlert(err.message, 'error'); }
});

document.getElementById('appointment-form').addEventListener('submit', async (e) => {
  e.preventDefault();
  try {
    await api('/api/appointments', {
      method: 'POST',
      body: JSON.stringify({
        patientId: parseInt(document.getElementById('appt-patient-id').value, 10),
        doctorId: parseInt(document.getElementById('appt-doctor-id').value, 10),
        date: document.getElementById('appt-date').value,
        startTime: document.getElementById('appt-start').value,
        endTime: document.getElementById('appt-end').value,
        notes: document.getElementById('appt-notes').value
      })
    });
    showAlert('Appointment booked');
    await refreshAll();
  } catch (err) { showAlert(err.message, 'error'); }
});

document.getElementById('invoice-form').addEventListener('submit', async (e) => {
  e.preventDefault();
  try {
    await api('/api/invoices', {
      method: 'POST',
      body: JSON.stringify({
        appointmentId: parseInt(document.getElementById('inv-appt-id').value, 10),
        discountType: document.getElementById('inv-discount').value,
        extraCharges: parseFloat(document.getElementById('inv-extra').value || '0')
      })
    });
    showAlert('Invoice generated');
    await refreshAll();
  } catch (err) { showAlert(err.message, 'error'); }
});

document.getElementById('notification-form').addEventListener('submit', async (e) => {
  e.preventDefault();
  try {
    await api('/api/notifications/send', {
      method: 'POST',
      body: JSON.stringify({
        channel: document.getElementById('notif-channel').value,
        recipient: document.getElementById('notif-recipient').value,
        subject: document.getElementById('notif-subject').value,
        message: document.getElementById('notif-message').value
      })
    });
    e.target.reset();
    showAlert('Notification sent');
    await refreshAll();
  } catch (err) { showAlert(err.message, 'error'); }
});

(async () => {
  if (authToken) {
    try {
      const user = await api('/api/auth/me');
      setLoggedIn(user, authToken);
    } catch { logout(); }
  }
})();
