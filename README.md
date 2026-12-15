# Student Information System (SIS) - Docker + PostgreSQL + C++

[![CI](https://github.com/MertBaranOnemli/System-Programming-Week-2-and-Week-3/actions/workflows/ci.yml/badge.svg)](https://github.com/MertBaranOnemli/System-Programming-Week-2-and-Week-3/actions/workflows/ci.yml)

A command-line **Student Information System** written in modern C++ (C++17).
Student records (ID, name, surname, department, e-mail) are stored in
**PostgreSQL** through **libpqxx**. The application and the database run in
**two Docker containers** on a private bridge network, orchestrated with
plain **Bash scripts** - no Docker Compose.

> System Programming term project (individual) - **v1.0**
>
> **Docker Hub image:** https://hub.docker.com/r/mertbaranonemli/sis-project-app
> `docker pull mertbaranonemli/sis-project-app:v1.0`

| Document | Contents |
|---|---|
| [INSTALL.md](INSTALL.md) | Requirements, installation, first start, troubleshooting |
| [MANUAL.md](MANUAL.md) | Every command, option, exit code, log and test |
| [Wiki](https://github.com/MertBaranOnemli/System-Programming-Week-2-and-Week-3/wiki) | Weekly progress notes and design decisions |

---

## Features

- **CRUD**: `add`, `list` (optionally per department), `get`, `update` (partial), `delete`
- **Transactions**: every write runs in one `pqxx::work`; committed only when all steps succeed, rolled back automatically otherwise
- **Input validation** before any database access (id, names incl. Turkish letters, department code, e-mail) + `CHECK`/`UNIQUE` constraints in the schema
- **Error handling** with clear messages and distinct exit codes (2 invalid input, 4 not found, 5 duplicate, 1 database error)
- **Logging** of every operation and error to `/var/log/sis/sis.log` (named volume `sis-logs`)
- **SQL-injection safe**: all values are sent as query parameters
- **35 automated tests**: 23 unit + 12 integration (incl. rollback tests), run in Docker and in GitHub Actions
- **Bash orchestration**: idempotent `start.sh`, `stop.sh`, `status.sh`, `reset.sh`, `push.sh`, `test.sh` - all `shellcheck` clean

## Architecture

```
           host machine
 ┌──────────────────────────────────────────────────────────────┐
 │  ./scripts/start.sh stop.sh status.sh reset.sh push.sh test.sh│
 │  ./sis <command>  ──(docker exec)──┐                         │
 │                                    ▼                         │
 │   ┌───────── Docker network: sis-net (bridge, private) ────┐ │
 │   │  ┌──────────────────────┐      ┌─────────────────────┐ │ │
 │   │  │ sis-app              │ TCP  │ sis-db              │ │ │
 │   │  │ C++ CLI (libpqxx)    │─────▶│ postgres (official) │ │ │
 │   │  │ own Dockerfile       │ 5432 │                     │ │ │
 │   │  └──────────┬───────────┘      └──────────┬──────────┘ │ │
 │   └─────────────┼─────────────────────────────┼────────────┘ │
 │                 ▼                             ▼              │
 │        volume: sis-logs              volume: sis-pgdata      │
 └──────────────────────────────────────────────────────────────┘
```

* PostgreSQL's port is **not** published to the host - only containers on
  `sis-net` can reach it. The app finds it by name (`DB_HOST=sis-db`)
  through Docker's built-in DNS.
* Student data lives in the named volume `sis-pgdata` and survives
  `stop.sh` / container re-creation. Only `reset.sh` deletes it.
* `sql/init.sql` creates the `students` table on the first start.

### Code structure

```
include/sis/          src/
  cli.hpp               cli.cpp                 parse + validate arguments -> Command
  validation.hpp        validation.cpp          id / name / department / e-mail rules
  commands.hpp          commands.cpp            run(): dispatch, output, exit codes
  student_repository    student_repository.cpp  SQL + transactions (pqxx::work)
  database.hpp          database.cpp            connection with retry
  config.hpp            config.cpp              DB settings from environment
  logger.hpp            logger.cpp              levels, log file
  errors.hpp, student.hpp                       error types, data structures
                        main.cpp                entry point
tests/unit/           validation + CLI tests (no DB)
tests/integration/    repository tests against PostgreSQL (private schema)
```

## Quick start

Requirements: Ubuntu 22.04+/WSL2, Docker Engine, Git. Details: [INSTALL.md](INSTALL.md).

```bash
git clone https://github.com/MertBaranOnemli/System-Programming-Week-2-and-Week-3.git
cd System-Programming-Week-2-and-Week-3
cp .env.example .env              # set POSTGRES_PASSWORD and DOCKERHUB_USER
./scripts/start.sh                # network + volumes + DB + build + app

./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
./sis list
./sis update --id 1001 --email ali.yilmaz@school.edu
./sis get --id 1001
./sis delete --id 1001

./scripts/test.sh                 # unit + integration tests
./scripts/status.sh
./scripts/stop.sh                 # data is kept
```

## Orchestration scripts

| Script | What it does | Idempotent |
|---|---|---|
| `scripts/start.sh` | Creates network & volumes if missing, starts PostgreSQL, waits with `pg_isready`, builds the app image (unit tests run during the build), (re)creates the app container, verifies connectivity | ✔ |
| `scripts/stop.sh` | Stops and removes both containers and the network; keeps volumes | ✔ |
| `scripts/status.sh` | Containers, network members, volumes, image, health checks, student count, last log lines (read-only) | ✔ |
| `scripts/reset.sh` | `stop.sh` + deletes data and log volumes (asks first; `-y` to skip; `--images` also removes images) | ✔ |
| `scripts/push.sh` | Builds and pushes `<user>/sis-project-app:<tag>` and `:latest` to Docker Hub | ✔ |
| `scripts/test.sh` | Builds the test image and runs unit and/or integration tests in containers | ✔ |

All scripts use `set -Eeuo pipefail`, `trap` handlers, read configuration
from `.env` and are `shellcheck` clean.

## Tests and CI

```bash
./scripts/test.sh                  # both suites in Docker
./scripts/test.sh --unit           # no database needed
./scripts/test.sh --integration    # needs ./scripts/start.sh
```

GitHub Actions (`.github/workflows/ci.yml`) runs on every push and pull
request: **lint** (shellcheck, no compose file) → **build + unit tests** →
**Docker orchestration** (`start.sh` twice, integration tests, CLI CRUD
smoke test, data persistence across stop/start, `reset.sh`).

## Docker Hub

```bash
docker pull mertbaranonemli/sis-project-app:v1.0
./scripts/push.sh                 # publish (after `docker login`)
```

Tags: `v1.0` (release) and `latest`.

## Branching & contribution

`main` (releases, tag `v1.0`) ← `develop` (integration) ← `feature/*`.
Direct pushes to `main` / `develop` are blocked; every change goes through a
Pull Request with the self-review checklist.

## License

MIT – see [LICENSE](LICENSE).
