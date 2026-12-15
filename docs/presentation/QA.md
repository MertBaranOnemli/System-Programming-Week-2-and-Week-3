# Q&A Preparation

### Docker & orchestration
**Why a user-defined network instead of the default bridge?**
Built-in DNS (the app reaches the DB as `sis-db`), isolation from other containers.

**What does the named volume do? What happens on `stop.sh` / `reset.sh`?**
`sis-pgdata` holds the PostgreSQL data outside the container. `stop.sh` removes containers and network but keeps volumes; `reset.sh` also deletes the volumes.

**Why is the database port not published?**
Only the app needs it; not exposing it reduces the attack surface.

**Why `pg_isready` and not `sleep`?**
Startup time varies. I poll with a timeout. `-h localhost` makes sure the temporary init server (Unix socket only) is not reported as ready.

**What does idempotent mean, how did you achieve it?**
Same result no matter how often it runs: network/volumes are created only if missing, the DB is started only if not running, the app container is always recreated from the fresh image.

**Explain `set -Eeuo pipefail` and `trap`.**
`-e` stop on error, `-u` unset variable is an error, `pipefail` errors inside pipes count, `-E` ERR trap also in functions. The EXIT trap in `start.sh` removes a half-started app container on failure.

**Why a multi-stage Dockerfile?**
Compiler and headers stay in the builder stage; the runtime image only has the binary and libpqxx → smaller, safer. Unit tests run in the builder, so a broken build can't be published.

**Why does the app container keep running?**
It is a CLI: the container waits in idle mode and commands are sent with `docker exec`. `--init` makes `docker stop` immediate.

**Why not Docker Compose?**
Course rule. Bash gives the same control explicitly: network, volumes, readiness, build, run.

**PostgreSQL 18 volume path?**
From 18 the image stores data in `/var/lib/postgresql/18/docker`, so the volume is mounted at `/var/lib/postgresql`.

### C++ / database
**How are transactions handled?**
Each write uses one `pqxx::work`. `commit()` is called only at the end. If an exception is thrown earlier, the `pqxx::work` destructor rolls back (RAII). Update also locks the row with `SELECT … FOR UPDATE`.

**Show that rollback works.**
Integration test `db_failed_update_rolls_back_every_field`: name + conflicting e-mail in one update → conflict → name is unchanged.

**How do you prevent SQL injection?**
Values are always sent as parameters (`exec_params`, `$1 … $5`), never concatenated. Test `db_sql_injection_is_stored_as_plain_text`.

**Why validate in C++ if the DB has constraints?**
Clear messages and no wasted DB round-trip; the constraints are the safety net (defence in depth).

**How do you distinguish errors?**
Typed exceptions → exit codes: 2 invalid input, 4 not found, 5 conflict, 1 database error.

**Where are logs?**
`/var/log/sis/sis.log` in the app container, on volume `sis-logs`; `status.sh` shows the last lines.

**What happens if the DB is down?**
The app retries the connection (`DB_CONNECT_RETRIES`, 1 s apart), then prints a clear error and exits with 1.

**Why C++17?**
libpqxx 7 requires C++17; I use `std::optional` for partial updates.

### Testing & CI
**How many tests, what kind?**
35: 23 unit (validation, CLI parsing, exit codes) + 12 integration (CRUD, conflicts, rollback, constraints, injection) against real PostgreSQL.

**How do integration tests avoid destroying data?**
They create a private schema `sis_test` with `LIKE public.students INCLUDING ALL` and drop it afterwards.

**What does CI do?**
Lint (shellcheck, no compose) → build + unit tests → start.sh twice, integration tests, CLI CRUD smoke test, persistence check, reset.

### Git workflow
**Branch strategy?**
`feature/*` → PR → `develop` → release PR → `main` + tag `v1.0`. Direct pushes are blocked by branch protection; every PR has a self-review checklist.
