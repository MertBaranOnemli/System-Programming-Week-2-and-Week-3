# Changelog

## [v1.0] - 2026-12
### Added
- CRUD commands `add`, `list [--dept]`, `get`, `update`, `delete`
- Transaction management with `pqxx::work` (commit / automatic rollback), row lock on update
- Input validation module and typed errors with exit codes 1/2/4/5
- File logging to `/var/log/sis/sis.log` on volume `sis-logs`; connection retry
- 23 unit + 12 integration tests, `scripts/test.sh`, Dockerfile `test` stage
- GitHub Actions CI (lint, build, unit, orchestration + integration)
- INSTALL.md, MANUAL.md, presentation demo script and Q&A notes

### Changed
- `reset.sh` also removes the log volume (and test image with `--images`)
- `status.sh` shows log volume, student count and last log lines

## [v0.2.0] - 2026-12
### Added
- PostgreSQL container, named volume, private network, `pg_isready` wait
- Multi-stage Dockerfile, `sis ping`
- `start.sh`, `stop.sh`, `status.sh`, `reset.sh`, `push.sh`, `./sis` wrapper

## [v0.1.0] - 2026-11
### Added
- Repository structure, README, LICENSE, .gitignore, PR/issue templates
- Skeletons of `start.sh`, `stop.sh`, Dockerfile and C++ entry point
