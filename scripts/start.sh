#!/usr/bin/env bash
# =============================================================================
# start.sh - bring up the Student Information System stack
#
#   1. create private bridge network      (skipped if it exists)
#   2. create named volumes for DB data and app logs (skipped if they exist)
#   3. start PostgreSQL container         (skipped if already running)
#   4. wait until PostgreSQL is ready     (pg_isready)
#   5. build the C++ application image
#   6. (re)create the application container on the same network
#   7. verify app -> DB connectivity      (sis ping)
#
# Idempotent: running it several times always ends in the same state.
# Usage: ./scripts/start.sh
# =============================================================================
set -Eeuo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=SCRIPTDIR/common.sh
source "${SCRIPT_DIR}/common.sh"

APP_CREATED_THIS_RUN=false

# shellcheck disable=SC2317,SC2329  # invoked indirectly via trap
on_exit() {
    local rc=$?
    if (( rc != 0 )); then
        warn "start.sh failed (exit code ${rc})."
        # Do not leave a half-started application container behind.
        # The database container and the volume are kept: data is never lost.
        if [[ "$APP_CREATED_THIS_RUN" == true ]]; then
            docker rm -f "${APP_CONTAINER:-sis-app}" >/dev/null 2>&1 || true
            warn "removed partially started container '${APP_CONTAINER:-sis-app}'"
        fi
        warn "Check: ./scripts/status.sh  or  docker logs ${DB_CONTAINER:-sis-db}"
    fi
}
trap on_exit EXIT
trap 'warn "command failed on line ${LINENO}: ${BASH_COMMAND}"' ERR

create_network() {
    if network_exists "$NETWORK_NAME"; then
        ok "network '${NETWORK_NAME}' already exists"
    else
        docker network create --driver bridge "$NETWORK_NAME" >/dev/null
        ok "created bridge network '${NETWORK_NAME}'"
    fi
}

create_volume() {
    local volume
    for volume in "$VOLUME_NAME" "$LOG_VOLUME"; do
        if volume_exists "$volume"; then
            ok "volume '${volume}' already exists (data is preserved)"
        else
            docker volume create "$volume" >/dev/null
            ok "created volume '${volume}'"
        fi
    done
}

start_database() {
    if container_running "$DB_CONTAINER"; then
        ok "PostgreSQL container '${DB_CONTAINER}' already running"
        return 0
    fi

    # A stopped/broken container is recreated. This is safe because the data
    # lives in the named volume, not in the container.
    if container_exists "$DB_CONTAINER"; then
        warn "container '${DB_CONTAINER}' exists but is not running - recreating it"
        docker rm -f "$DB_CONTAINER" >/dev/null
    fi

    docker run -d \
        --name "$DB_CONTAINER" \
        --network "$NETWORK_NAME" \
        --restart unless-stopped \
        -e "POSTGRES_USER=${POSTGRES_USER}" \
        -e "POSTGRES_PASSWORD=${POSTGRES_PASSWORD}" \
        -e "POSTGRES_DB=${POSTGRES_DB}" \
        -v "${VOLUME_NAME}:${PG_DATA_MOUNT}" \
        -v "${PROJECT_ROOT}/sql:/docker-entrypoint-initdb.d:ro" \
        "$POSTGRES_IMAGE" >/dev/null
    ok "started PostgreSQL container '${DB_CONTAINER}' (${POSTGRES_IMAGE})"
}

wait_for_database() {
    local waited=0
    printf '  waiting for PostgreSQL '
    until db_is_ready; do
        if (( waited >= DB_READY_TIMEOUT )); then
            printf '\n'
            docker logs --tail 20 "$DB_CONTAINER" >&2 || true
            die "PostgreSQL was not ready after ${DB_READY_TIMEOUT}s"
        fi
        printf '.'
        sleep 1
        waited=$(( waited + 1 ))
    done
    printf '\n'
    ok "PostgreSQL is accepting connections (after ~${waited}s)"
}

build_app_image() {
    docker build \
        -t "${APP_IMAGE}:${APP_IMAGE_TAG}" \
        -t "${APP_IMAGE}:latest" \
        "$PROJECT_ROOT"
    ok "built image ${APP_IMAGE}:${APP_IMAGE_TAG}"
}

start_app() {
    # Always recreate the app container so it runs the freshly built image.
    if container_exists "$APP_CONTAINER"; then
        docker rm -f "$APP_CONTAINER" >/dev/null
    fi

    APP_CREATED_THIS_RUN=true
    docker run -d --init \
        --name "$APP_CONTAINER" \
        --network "$NETWORK_NAME" \
        -e "DB_HOST=${DB_CONTAINER}" \
        -e "DB_PORT=5432" \
        -e "DB_NAME=${POSTGRES_DB}" \
        -e "DB_USER=${POSTGRES_USER}" \
        -e "DB_PASSWORD=${POSTGRES_PASSWORD}" \
        -e "SIS_LOG_LEVEL=${SIS_LOG_LEVEL}" \
        -e "DB_CONNECT_RETRIES=${DB_CONNECT_RETRIES}" \
        -v "${LOG_VOLUME}:/var/log/sis" \
        "${APP_IMAGE}:${APP_IMAGE_TAG}" >/dev/null
    ok "started application container '${APP_CONTAINER}'"
}

verify_connectivity() {
    docker exec "$APP_CONTAINER" sis ping
    ok "application container reached PostgreSQL over network '${NETWORK_NAME}'"
}

main() {
    require_docker
    load_env

    log "1/7 Docker network";        create_network
    log "2/7 Docker volumes";        create_volume
    log "3/7 PostgreSQL container";  start_database
    log "4/7 Database readiness";    wait_for_database
    log "5/7 Build application";     build_app_image
    log "6/7 Application container"; start_app
    log "7/7 Connectivity check";    verify_connectivity

    printf '\n'
    ok "SIS is up. Try:  ./sis help   |   ./sis list   |   ./scripts/status.sh   |   ./scripts/test.sh"
}

main "$@"
