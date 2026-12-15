# Installation Guide

## 1. Requirements

| Component | Version used | Needed for |
|---|---|---|
| Ubuntu (or WSL2 on Windows) | 22.04 / 24.04 | host OS |
| Docker Engine | 24+ | running everything |
| Git | 2.x | cloning the repository |
| *(optional)* g++, CMake, pkg-config, libpqxx-dev | g++ 13, CMake 3.28, libpqxx 7.8 | building/testing without Docker |
| *(optional)* shellcheck | 0.9+ | linting the scripts |

The C++ compiler and libpqxx are **not** needed on the host for normal use:
the application is compiled inside Docker.

## 2. Install Docker (Ubuntu)

Follow the official guide: https://docs.docker.com/engine/install/ubuntu/ , then:

```bash
sudo usermod -aG docker "$USER"   # use docker without sudo
# log out and log in again
docker run --rm hello-world       # must print "Hello from Docker!"
```

Optional developer tools:

```bash
sudo apt update
sudo apt install -y git build-essential cmake pkg-config libpqxx-dev shellcheck
```

## 3. Get the project

```bash
git clone https://github.com/MertBaranOnemli/System-Programming-Week-2-and-Week-3.git
cd System-Programming-Week-2-and-Week-3
```

## 4. Configure

```bash
cp .env.example .env
nano .env
```

Change at least:

| Variable | Why |
|---|---|
| `POSTGRES_PASSWORD` | database password (never commit `.env`) |
| `DOCKERHUB_USER` | your Docker Hub username (needed for `push.sh` and the image name) |

All variables are described in [MANUAL.md](MANUAL.md#configuration).
If `.env` is missing, `start.sh` creates it from `.env.example`.

## 5. Start

```bash
./scripts/start.sh
```

Expected end of the output:

```
[..] 7/7 Connectivity check
OK  connected to sis_user@sis-db:5432/sis_db
    server: PostgreSQL 18.x ...
    schema: students table present
  [OK] SIS is up. Try:  ./sis help | ./sis list | ./scripts/status.sh | ./scripts/test.sh
```

The first run downloads `postgres` and `ubuntu:24.04` and compiles the
application (a few minutes). Later runs take seconds. Running `start.sh`
again is always safe.

## 6. Verify

```bash
./sis ping
./scripts/test.sh          # 23 unit + 12 integration tests
./scripts/status.sh
```

## 7. Run the published image directly (optional)

The image on Docker Hub can be used without cloning the code, e.g. against
the database started by `start.sh`:

```bash
docker pull mertbaranonemli/sis-project-app:v1.0
docker run --rm --network sis-net \
  -e DB_HOST=sis-db -e DB_USER=sis_user -e DB_PASSWORD=<password> -e DB_NAME=sis_db \
  mertbaranonemli/sis-project-app:v1.0 list
```

## 8. Build and test without Docker (developers)

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
ctest --test-dir build -L unit --output-on-failure
# integration tests need a reachable PostgreSQL with sql/init.sql applied:
DB_HOST=localhost DB_PORT=5432 DB_USER=sis_user DB_PASSWORD=... DB_NAME=sis_db \
  ctest --test-dir build -L integration --output-on-failure
```

## 9. Stop / uninstall

```bash
./scripts/stop.sh              # stop, keep data
./scripts/reset.sh             # delete containers, network, data and logs (asks first)
./scripts/reset.sh -y --images # ... and the images, without asking
```

## 10. Troubleshooting

| Symptom | Fix |
|---|---|
| `permission denied ... /var/run/docker.sock` | `sudo usermod -aG docker $USER`, then log out/in |
| `PostgreSQL was not ready after 60s` | `docker logs sis-db`; raise `DB_READY_TIMEOUT` in `.env` |
| `students table MISSING` | the volume is older than `sql/init.sql` → `./scripts/reset.sh -y && ./scripts/start.sh` |
| Data disappears after restart with `postgres:17` or older | set `PG_DATA_MOUNT=/var/lib/postgresql/data` in `.env` |
| `push.sh`: denied / unauthorized | `docker login`; check `DOCKERHUB_USER` |
| `bad interpreter: /usr/bin/env: 'bash\r'` | Windows line endings: `sed -i 's/\r$//' scripts/*.sh sis docker/entrypoint.sh` |
| `sis: container 'sis-app' is not running` | run `./scripts/start.sh` first |
