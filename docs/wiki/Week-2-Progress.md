# Week 2 – Docker Containers and Bash Orchestration

## Done
- `.env.example` + shared `scripts/common.sh` (env loading, logging, Docker helpers)
- PostgreSQL container from the official image, data in named volume `sis-pgdata`
- `sql/init.sql` mounted into `/docker-entrypoint-initdb.d` → `students` table on first start
- Multi-stage `Dockerfile` (builder: compiler + libpqxx-dev, runtime: libpqxx only, non-root user)
- C++ CLI skeleton with `sis ping` (libpqxx connection, server version, schema check)
- Private bridge network `sis-net`; app reaches DB by name `sis-db`; DB port not published
- `start.sh` (idempotent, pg_isready wait, build, run, connectivity check, trap cleanup)
- `stop.sh`, `status.sh`, plus early `reset.sh` and `push.sh`
- First image pushed: `mertbaranonemli/sis-project-app:v0.2.0`

## Decisions
- App container runs in "idle" mode and commands are sent with `docker exec` (fast, reuses network/env); `--init` so `docker stop` is instant
- `pg_isready -h localhost` so the temporary init server is not reported as ready
- PostgreSQL 18+ volume path `/var/lib/postgresql` (configurable via `PG_DATA_MOUNT`)

## Problems / notes
- (write your own)

## Next week
- CRUD + transactions, validation, logging, unit/integration tests, GitHub Actions CI, MANUAL/INSTALL, v1.0
