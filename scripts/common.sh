#!/usr/bin/env bash
# shellcheck disable=SC2034
# (Variables defined here are used by the scripts that source this file.)
#
# common.sh - shared helpers for the SIS orchestration scripts.
# This file is SOURCED by start.sh, stop.sh, status.sh, reset.sh and push.sh;
# it is not meant to be executed directly.

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ENV_FILE="${PROJECT_ROOT}/.env"
ENV_EXAMPLE="${PROJECT_ROOT}/.env.example"

# ----------------------------------------------------------------------------
# Logging (colours only when writing to a terminal)
# ----------------------------------------------------------------------------
if [[ -t 1 ]]; then
    C_BLUE=$'\033[1;34m'; C_GREEN=$'\033[1;32m'; C_YELLOW=$'\033[1;33m'
    C_RED=$'\033[1;31m'; C_RESET=$'\033[0m'
else
    C_BLUE=''; C_GREEN=''; C_YELLOW=''; C_RED=''; C_RESET=''
fi

log()  { printf '%s[%s]%s %s\n' "$C_BLUE" "$(date +%H:%M:%S)" "$C_RESET" "$*"; }
ok()   { printf '%s  [OK]%s %s\n' "$C_GREEN" "$C_RESET" "$*"; }
warn() { printf '%s[WARN]%s %s\n' "$C_YELLOW" "$C_RESET" "$*" >&2; }
die()  { printf '%s[FAIL]%s %s\n' "$C_RED" "$C_RESET" "$*" >&2; exit 1; }

# ----------------------------------------------------------------------------
# Preconditions
# ----------------------------------------------------------------------------
require_docker() {
    command -v docker >/dev/null 2>&1 \
        || die "docker is not installed or not in PATH"
    docker info >/dev/null 2>&1 \
        || die "Docker daemon is not reachable (is it running? is your user in the 'docker' group?)"
}

# ----------------------------------------------------------------------------
# Environment: load .env (create it from .env.example if missing),
# then fill in defaults for anything that is not set.
# ----------------------------------------------------------------------------
load_env() {
    if [[ ! -f "$ENV_FILE" ]]; then
        [[ -f "$ENV_EXAMPLE" ]] || die ".env and .env.example are both missing"
        cp "$ENV_EXAMPLE" "$ENV_FILE"
        warn ".env not found - created it from .env.example (change POSTGRES_PASSWORD!)"
    fi

    set -a
    # shellcheck source=/dev/null
    source "$ENV_FILE"
    set +a

    POSTGRES_IMAGE="${POSTGRES_IMAGE:-postgres:latest}"
    PG_DATA_MOUNT="${PG_DATA_MOUNT:-/var/lib/postgresql}"
    POSTGRES_USER="${POSTGRES_USER:-sis_user}"
    POSTGRES_PASSWORD="${POSTGRES_PASSWORD:?POSTGRES_PASSWORD must be set in .env}"
    POSTGRES_DB="${POSTGRES_DB:-sis_db}"

    NETWORK_NAME="${NETWORK_NAME:-sis-net}"
    VOLUME_NAME="${VOLUME_NAME:-sis-pgdata}"
    LOG_VOLUME="${LOG_VOLUME:-sis-logs}"
    DB_CONTAINER="${DB_CONTAINER:-sis-db}"
    APP_CONTAINER="${APP_CONTAINER:-sis-app}"

    DOCKERHUB_USER="${DOCKERHUB_USER:-your-school-username}"
    APP_IMAGE_NAME="${APP_IMAGE_NAME:-sis-project-app}"
    APP_IMAGE_TAG="${APP_IMAGE_TAG:-latest}"
    APP_IMAGE="${DOCKERHUB_USER}/${APP_IMAGE_NAME}"

    DB_READY_TIMEOUT="${DB_READY_TIMEOUT:-60}"
    SIS_LOG_LEVEL="${SIS_LOG_LEVEL:-INFO}"
    DB_CONNECT_RETRIES="${DB_CONNECT_RETRIES:-3}"
    TEST_IMAGE="sis-tests:local"
}

# ----------------------------------------------------------------------------
# Small Docker query helpers (all silent, return 0/1)
# ----------------------------------------------------------------------------
container_exists()  { docker container inspect "$1" >/dev/null 2>&1; }
container_running() { [[ "$(docker container inspect -f '{{.State.Running}}' "$1" 2>/dev/null)" == "true" ]]; }
network_exists()    { docker network inspect "$1" >/dev/null 2>&1; }
volume_exists()     { docker volume inspect "$1" >/dev/null 2>&1; }
image_exists()      { docker image inspect "$1" >/dev/null 2>&1; }

# Stop (gracefully) and remove a container if it exists.
remove_container() {
    local name="$1"
    if container_exists "$name"; then
        docker stop --time 10 "$name" >/dev/null 2>&1 || true
        docker rm -f "$name" >/dev/null
        ok "removed container '${name}'"
    else
        ok "container '${name}' not present - nothing to do"
    fi
}

# Returns 0 when PostgreSQL inside the DB container accepts TCP connections.
# -h localhost is deliberate: during first-time initialisation the official
# image runs a temporary server that only listens on a Unix socket, so a TCP
# check does not report "ready" too early.
db_is_ready() {
    docker exec "$DB_CONTAINER" \
        pg_isready -h localhost -U "$POSTGRES_USER" -d "$POSTGRES_DB" >/dev/null 2>&1
}
