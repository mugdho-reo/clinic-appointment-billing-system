# Clinic Appointment & Billing System

A C++17 **Clinic Appointment & Billing System** built with CMake, GoogleTest/GoogleMock, SQLite, and `cpp-httplib`, featuring a REST API (OpenAPI 3.0 + Swagger UI at `/docs`) and an HTML/JS frontend.

## Architecture & Design Patterns

All architecture details are modeled in [`docs/uml/classes.puml`](docs/uml/classes.puml).

| Pattern | Component(s) | Purpose |
| --- | --- | --- |
| **Singleton** | `Config`, `Logger` | Global configuration and structured logging |
| **Factory Method** | `NotificationFactory` | Creates `Email`, `SMS`, or `Console` `INotificationSender` |
| **Adapter** | `PaymentGatewayAdapter` | Adapts external card processor to `IPaymentGateway` |
| **Facade** | `ClinicFacade` | Unified service facade consumed by the REST API layer |
| **Strategy** | `IDiscountStrategy` | `None`, `Senior`, `Insurance`, and `Loyalty` billing discounts |
| **Observer** | `AppointmentEvents` | Notifies `NotificationService` and `AuditLogger` on booking events |

## Project Structure

```text
├── api/openapi.yaml          # OpenAPI 3.0.3 REST specification
├── docs/uml/classes.puml     # PlantUML class diagram
├── include/clinic/           # Public headers by module
├── src/                      # C++17 implementations
├── tests/
│   ├── unit/                 # GoogleTest + GoogleMock unit tests
│   ├── integration/          # In-memory SQLite & API integration tests
│   └── e2e/                  # Selenium (pytest, headless Chrome) tests
├── web/                      # HTML/JS UI (Sprint 4)
├── .clang-format             # Code formatting rules (Google style, C++17)
└── CMakeLists.txt            # Build & test configuration
```

## Build & Test

### Configure & Build
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_SERVER=ON
cmake --build build -j
```

*(On Windows with MinGW-w64, pass `-G "MinGW Makefiles"` if needed.)*

### Run Unit & Integration Tests
```bash
ctest --test-dir build --output-on-failure
```

### Run Code Formatting Check
```bash
clang-format --dry-run --Werror include/**/*.hpp src/**/*.cpp tests/**/*.cpp
```

### Coverage (Linux / CI)
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Debug -DENABLE_COVERAGE=ON
cmake --build build -j
ctest --test-dir build --output-on-failure
lcov --capture --directory build --output-file build/coverage_raw.info
lcov --remove build/coverage_raw.info '/usr/*' '*/_deps/*' '*/tests/*' --output-file build/coverage.info
lcov --summary build/coverage.info
```

## API Documentation

- Specification: [`api/openapi.yaml`](api/openapi.yaml)
- Interactive Swagger UI: `http://localhost:8080/docs` (served when the server is running)

## Development Workflow (TDD & Git)

- Strict TDD per feature: `test:` (failing test) -> `feat:` (implementation) -> `refactor:` (cleanup).
- Branch naming: `feature/<module>-<desc>` with Conventional Commits and PRs linked to GitHub issues.
- Sprints:
  - **Sprint 0**: Foundation (CMake, OpenAPI, UML, CI, `clang-format`, Core utilities)
  - **Sprint 1**: Auth/Users, Patients, Doctors & Schedules
  - **Sprint 2**: Appointments (conflict detection) & Notifications (Factory + Observer)
  - **Sprint 3**: Billing & Payments (Strategy + Adapter), Reports, ClinicFacade
  - **Sprint 4**: REST API (`cpp-httplib` + Swagger UI), HTML/JS UI, Selenium E2E tests
