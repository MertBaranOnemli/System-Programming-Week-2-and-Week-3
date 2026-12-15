# User Manual

`sis` is a command-line tool for managing student records. After
`./scripts/start.sh` it runs inside the `sis-app` container; the `./sis`
wrapper in the project root forwards your command there:

```bash
./sis <command> [options]        # = docker exec sis-app sis <command> [options]
```

Options can be written as `--key value` or `--key=value`. Put values with
spaces in quotes: `--name "Ayşe Nur"`.

---

## Commands

### `add` - create a student

```bash
./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
```
```
Student 1001 added.
```
All five options are required. Fails with exit code 5 if the id or the
e-mail is already used.

### `list` - show students

```bash
./sis list
./sis list --dept CSE
```
```
ID        NAME              SURNAME           DEPT    EMAIL
--------------------------------------------------------------------------------
1001      Ali               Yilmaz            CSE     ali@school.edu
1002      Ayşe Nur          Demir             EE      ayse@school.edu
--------------------------------------------------------------------------------
2 student(s)
```
Sorted by id. Prints `No students found.` when empty.

### `get` - show one student

```bash
./sis get --id 1001
```
```
  ID         : 1001
  Name       : Ali
  Surname    : Yilmaz
  Department : CSE
  Email      : ali@school.edu
```

### `update` - change some fields

```bash
./sis update --id 1001 --email ali.yilmaz@school.edu
./sis update --id 1001 --name Mehmet --dept EE
```
Only the given fields change; at least one of `--name`, `--surname`,
`--dept`, `--email` is required. The update is **all or nothing**: if one
part fails (e.g. the new e-mail belongs to someone else), nothing is changed.

### `delete` - remove a student

```bash
./sis delete --id 1001
```
```
Student 1001 deleted.
```

### `ping` - check the database connection

```bash
./sis ping
```
```
OK  connected to sis_user@sis-db:5432/sis_db
    server: PostgreSQL 18.1 ...
    schema: students table present
```

### `help`, `version`

```bash
./sis help
./sis version        # sis 1.0.0
```

---

## Validation rules

Input is checked **before** the database is contacted.

| Field | Rule | Normalisation |
|---|---|---|
| `--id` | whole number 1 – 999 999 999 | surrounding spaces removed |
| `--name`, `--surname` | 1–50 characters; letters (Turkish letters allowed), space, `-`, `'`, `.`; at least one letter | trimmed |
| `--dept` | 2–10 letters/digits, starts with a letter | upper case (`cse` → `CSE`) |
| `--email` | `local@domain.tld`, max 100 characters, no spaces or `..` | lower case |

The database repeats the most important rules as `CHECK`, `NOT NULL`,
`PRIMARY KEY` and `UNIQUE (email)` constraints.

## Exit codes

| Code | Meaning | Example message |
|---|---|---|
| 0 | success | `Student 1001 added.` |
| 1 | database / runtime error | `Error: cannot connect to the database (...)` |
| 2 | wrong usage or invalid input | `Invalid input: email is not a valid address (got 'ali')` |
| 4 | student not found | `Not found: no student with id 9999` |
| 5 | conflict (duplicate id or e-mail) | `Conflict: a student with id 1001 already exists` |

Useful in scripts: `./sis get --id 1001 || echo "missing"`.

## Transactions

| Command | What happens in one transaction |
|---|---|
| `add` | check id → check e-mail → `INSERT` → `COMMIT` |
| `update` | lock row (`SELECT … FOR UPDATE`) → check e-mail → `UPDATE` → `COMMIT` |
| `delete` | `DELETE … RETURNING` → `COMMIT` (or not found) |

If any step throws, the transaction is **rolled back** automatically
(`pqxx::work` destructor) and the log records `transaction rolled back`.

## Logs

Every operation and error is written to `/var/log/sis/sis.log` in the app
container. The directory is the named volume `sis-logs`, so logs survive
container re-creation.

```bash
docker exec sis-app tail -n 20 /var/log/sis/sis.log
./scripts/status.sh             # also shows the last 5 lines
```
```
2026-12-14 22:01:54 [INFO] add: student 1001 committed
2026-12-14 22:01:54 [WARN] add: a student with id 1001 already exists (transaction rolled back)
2026-12-14 22:01:54 [WARN] validation failed for 'add': id must be a whole number ...
```
Level: `SIS_LOG_LEVEL` = `DEBUG` | `INFO` | `WARN` | `ERROR`.

## Configuration

All settings live in `.env` (template: `.env.example`).

| Variable | Default | Purpose |
|---|---|---|
| `POSTGRES_IMAGE` | `postgres:latest` | official PostgreSQL image |
| `PG_DATA_MOUNT` | `/var/lib/postgresql` | data volume mount point (PostgreSQL 18+ layout) |
| `POSTGRES_USER` / `POSTGRES_PASSWORD` / `POSTGRES_DB` | `sis_user` / – / `sis_db` | database credentials |
| `NETWORK_NAME` | `sis-net` | private bridge network |
| `VOLUME_NAME` / `LOG_VOLUME` | `sis-pgdata` / `sis-logs` | data and log volumes |
| `DB_CONTAINER` / `APP_CONTAINER` | `sis-db` / `sis-app` | container names |
| `DOCKERHUB_USER` / `APP_IMAGE_NAME` / `APP_IMAGE_TAG` | – / `sis-project-app` / `v1.0` | image name |
| `DB_READY_TIMEOUT` | `60` | seconds `start.sh` waits for `pg_isready` |
| `SIS_LOG_LEVEL` | `INFO` | log level |
| `DB_CONNECT_RETRIES` | `3` | connection attempts (1 s apart) |

## Scripts

| Command | Purpose |
|---|---|
| `./scripts/start.sh` | start everything (safe to repeat) |
| `./scripts/stop.sh` | stop everything, keep data |
| `./scripts/status.sh` | show the state of all resources |
| `./scripts/reset.sh [-y] [--images]` | delete everything including data |
| `./scripts/test.sh [--unit\|--integration]` | run the tests in Docker |
| `./scripts/push.sh [tag]` | publish the image to Docker Hub |

## Tests

| Suite | Count | Needs DB | What it covers |
|---|---|---|---|
| unit | 23 | no | validation rules, CLI parsing, exit codes, config escaping |
| integration | 12 | yes | CRUD, duplicates, not found, **rollback** of failed add/update, schema constraints, SQL injection |

Integration tests run in a separate schema `sis_test`, so they never change
real student data.
