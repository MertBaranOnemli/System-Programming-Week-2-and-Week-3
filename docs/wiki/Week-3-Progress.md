# Week 3 – C++ Application, Testing, Documentation, Submission

## Done
- CRUD commands: `add`, `list [--dept]`, `get`, `update` (partial), `delete`, plus `ping`
- Transactions with `pqxx::work`: commit only on success, automatic rollback otherwise; `SELECT … FOR UPDATE` row lock in `update`
- Input validation module (id, names incl. Turkish letters, department, e-mail) **before** any DB access
- Error handling: typed exceptions (`ValidationError`, `NotFoundError`, `ConflictError`, …) mapped to exit codes 1/2/4/5
- Logging to `/var/log/sis/sis.log` on named volume `sis-logs`; connection retry (`DB_CONNECT_RETRIES`)
- Tests: 23 unit + 12 integration (own mini test framework, each case registered in CTest)
- Dockerfile: unit tests run during the image build; separate `test` stage; `scripts/test.sh`
- GitHub Actions CI: lint → build + unit tests → start.sh ×2, integration tests, CLI smoke test, persistence check, reset
- `reset.sh` / `push.sh` finalised (log volume, test image)
- README, INSTALL.md, MANUAL.md final; release `v1.0`; image `v1.0` + `latest` on Docker Hub

## Decisions
- Validation in C++ **and** constraints in SQL (defence in depth)
- Parameterised queries only → no SQL injection (there is a test for it)
- Integration tests use a private schema `sis_test` (`CREATE TABLE … LIKE public.students INCLUDING ALL`) so real data is never touched
- Own small test framework instead of GoogleTest: no extra dependency, every test visible in `ctest`

## Problems / notes
- (write your own)

## Result
All 35 tests green locally and in CI; `start.sh` idempotent; shellcheck clean.
