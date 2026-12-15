# =============================================================================
# SIS application image - multi-stage build
#
#   builder : compiler + CMake + libpqxx headers; builds the CLI and the
#             tests and RUNS THE UNIT TESTS (the build fails if one fails)
#   test    : builder + ctest entrypoint; used by scripts/test.sh and CI
#             to run unit and integration tests in a container
#   runtime : only the libpqxx runtime library + the `sis` binary
#             (default target, this is what is pushed to Docker Hub)
#
# Build:  docker build -t <user>/sis-project-app:v1.0 .
# Tests:  docker build --target test -t sis-tests:local .
# =============================================================================

# ---------- Stage 1: build --------------------------------------------------
FROM ubuntu:24.04 AS builder

ARG DEBIAN_FRONTEND=noninteractive
RUN apt-get update \
 && apt-get install -y --no-install-recommends \
        build-essential cmake pkg-config libpqxx-dev \
 && rm -rf /var/lib/apt/lists/*

WORKDIR /src
# Copy only what the build needs (better layer caching, see .dockerignore)
COPY CMakeLists.txt ./
COPY include/ include/
COPY src/ src/
COPY tests/ tests/

RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
 && cmake --build build -j"$(nproc)" \
 && ctest --test-dir build -L unit --output-on-failure \
 && strip build/sis

# ---------- Stage 2: tests (not part of the published image) ---------------
FROM builder AS test
WORKDIR /src/build
ENTRYPOINT ["ctest", "--output-on-failure"]
CMD ["-L", "unit"]

# ---------- Stage 3: runtime (final image) ----------------------------------
FROM ubuntu:24.04 AS runtime

LABEL org.opencontainers.image.title="sis-project-app" \
      org.opencontainers.image.description="Student Information System - C++ CLI for PostgreSQL" \
      org.opencontainers.image.version="1.0.0"

ARG DEBIAN_FRONTEND=noninteractive
# libpqxx-7.8t64 is the runtime package of libpqxx on Ubuntu 24.04
# (it pulls in libpq5, the PostgreSQL C client library).
RUN apt-get update \
 && apt-get install -y --no-install-recommends libpqxx-7.8t64 \
 && rm -rf /var/lib/apt/lists/*

# Unprivileged user; it owns the log directory (mounted as volume sis-logs)
RUN useradd --system --no-create-home --shell /usr/sbin/nologin sis \
 && mkdir -p /var/log/sis \
 && chown sis:sis /var/log/sis

COPY --from=builder /src/build/sis /usr/local/bin/sis
COPY docker/entrypoint.sh /usr/local/bin/entrypoint.sh
RUN chmod 0755 /usr/local/bin/entrypoint.sh /usr/local/bin/sis

USER sis

# Defaults; start.sh overrides them with the values from .env
ENV DB_HOST=sis-db \
    DB_PORT=5432 \
    DB_NAME=sis_db \
    DB_USER=sis_user \
    SIS_LOG_LEVEL=INFO \
    SIS_LOG_FILE=/var/log/sis/sis.log

ENTRYPOINT ["/usr/local/bin/entrypoint.sh"]
# "idle" keeps the container running so commands can be sent with
# `docker exec sis-app sis <command>`. Any other argument runs `sis <args>`.
CMD ["idle"]
