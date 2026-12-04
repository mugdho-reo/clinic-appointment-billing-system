import os
import socket
import subprocess
import time
from pathlib import Path

import pytest
import requests
from selenium import webdriver
from selenium.webdriver.chrome.options import Options
from selenium.webdriver.common.by import By
from selenium.webdriver.support import expected_conditions as EC
from selenium.webdriver.support.ui import Select, WebDriverWait

ROOT_DIR = Path(__file__).resolve().parents[2]


def find_server_binary() -> Path:
    env_bin = os.environ.get("CLINIC_SERVER_BIN")
    if env_bin and Path(env_bin).is_file():
        return Path(env_bin)
    candidates = [
        ROOT_DIR / "build-coverage" / "clinic_server.exe",
        ROOT_DIR / "build-coverage" / "clinic_server",
        ROOT_DIR / "build" / "clinic_server.exe",
        ROOT_DIR / "build" / "clinic_server",
    ]
    for c in candidates:
        if c.is_file():
            return c
    raise FileNotFoundError("Could not locate clinic_server binary")


def free_port() -> int:
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as s:
        s.bind(("127.0.0.1", 0))
        return s.getsockname()[1]


@pytest.fixture(scope="module")
def clinic_url(tmp_path_factory):
    port = free_port()
    db_file = tmp_path_factory.mktemp("e2e") / "clinic_e2e.db"
    server_bin = find_server_binary()

    proc = subprocess.Popen(
        [
            str(server_bin),
            "--host",
            "127.0.0.1",
            "--port",
            str(port),
            "--db",
            str(db_file),
            "--web-dir",
            str(ROOT_DIR / "web"),
            "--openapi",
            str(ROOT_DIR / "api" / "openapi.yaml"),
        ],
        cwd=str(ROOT_DIR),
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )

    base_url = f"http://127.0.0.1:{port}"
    deadline = time.time() + 15
    while time.time() < deadline:
        try:
            r = requests.get(f"{base_url}/api/health", timeout=1)
            if r.status_code == 200:
                break
        except requests.RequestException:
            pass
        time.sleep(0.2)
    else:
        proc.terminate()
        raise RuntimeError("clinic_server failed to become healthy")

    yield base_url

    proc.terminate()
    try:
        proc.wait(timeout=5)
    except subprocess.TimeoutExpired:
        proc.kill()


@pytest.fixture()
def driver():
    opts = Options()
    opts.add_argument("--headless=new")
    opts.add_argument("--no-sandbox")
    opts.add_argument("--disable-dev-shm-usage")
    opts.add_argument("--window-size=1400,900")
    drv = webdriver.Chrome(options=opts)
    drv.implicitly_wait(5)
    yield drv
    drv.quit()


def test_clinic_end_to_end_workflow(clinic_url, driver):
    wait = WebDriverWait(driver, 10)
    driver.get(clinic_url)

    # 1. Login as default admin
    driver.find_element(By.ID, "login-username").send_keys("admin")
    driver.find_element(By.ID, "login-password").send_keys("admin123")
    driver.find_element(By.ID, "login-submit").click()
    wait.until(EC.visibility_of_element_located((By.ID, "dashboard-section")))

    # 2. Create Patient
    driver.find_element(By.ID, "pat-name").send_keys("E2E Nadia")
    driver.find_element(By.ID, "pat-phone").send_keys("01711998877")
    driver.find_element(By.ID, "pat-email").send_keys("nadia.e2e@mail.com")
    driver.find_element(By.ID, "pat-dob").send_keys("1960-05-01")
    driver.find_element(By.ID, "pat-insurance").send_keys("INS-E2E")
    driver.find_element(By.ID, "pat-submit").click()
    wait.until(lambda d: "E2E Nadia" in d.find_element(By.ID, "patients-tbody").text)

    # 3. Create Doctor & Schedule
    driver.find_element(By.ID, "nav-doctors").click()
    driver.find_element(By.ID, "doc-name").send_keys("Dr. E2E Rahman")
    driver.find_element(By.ID, "doc-specialty").send_keys("Cardiology")
    driver.find_element(By.ID, "doc-fee").send_keys("1000")
    driver.find_element(By.ID, "doc-phone").send_keys("01811000000")
    driver.find_element(By.ID, "doc-email").send_keys("rahman@clinic.com")
    driver.find_element(By.ID, "doc-submit").click()
    wait.until(lambda d: "Dr. E2E Rahman" in d.find_element(By.ID, "doctors-tbody").text)

    driver.find_element(By.ID, "sched-submit").click()
    wait.until(lambda d: "Schedule added" in d.find_element(By.ID, "alert-banner").text)

    # 4. Book Appointment & Verify Conflict Detection
    driver.find_element(By.ID, "nav-appointments").click()
    driver.find_element(By.ID, "appt-patient-id").send_keys("1")
    driver.find_element(By.ID, "appt-doctor-id").send_keys("1")
    driver.find_element(By.ID, "appt-submit").click()
    wait.until(lambda d: "10:00-10:30" in d.find_element(By.ID, "appointments-tbody").text)

    # Overlapping slot should trigger conflict alert
    start_el = driver.find_element(By.ID, "appt-start")
    end_el = driver.find_element(By.ID, "appt-end")
    start_el.clear()
    start_el.send_keys("10:15")
    end_el.clear()
    end_el.send_keys("10:45")
    driver.find_element(By.ID, "appt-submit").click()
    wait.until(lambda d: "conflicts" in d.find_element(By.ID, "alert-banner").text.lower())

    # 5. Generate Invoice with Insurance Discount (30% off 1000 = 700) & Pay
    driver.find_element(By.ID, "nav-billing").click()
    driver.find_element(By.ID, "inv-appt-id").send_keys("1")
    Select(driver.find_element(By.ID, "inv-discount")).select_by_value("insurance")
    driver.find_element(By.ID, "inv-submit").click()
    wait.until(lambda d: "700" in d.find_element(By.ID, "invoices-tbody").text)

    driver.find_element(By.ID, "pay-inv-1").click()
    wait.until(lambda d: "paid" in d.find_element(By.ID, "invoices-tbody").text.lower())

    # 6. Verify Reports Summary
    driver.find_element(By.ID, "nav-reports").click()
    wait.until(lambda d: d.find_element(By.ID, "rep-collected").text == "700.00")

    # 7. Verify Swagger UI /docs loads
    driver.get(f"{clinic_url}/docs")
    assert "Swagger" in driver.title
