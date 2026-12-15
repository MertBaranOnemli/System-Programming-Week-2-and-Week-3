#!/usr/bin/env bash
# =============================================================================
# status.sh - show the state of every SIS resource:
#   containers, network, volume, images, DB readiness and app -> DB link.
#
# Read-only: never changes anything. Exits 0 even when the system is only
# partly up, so it is safe to run at any time.
# Usage: ./scripts/status.sh
# =============================================================================
set -Eeuo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=SCRIPTDIR/common.sh
source "${SCRIPT_DIR}/common.sh"

container_line() {
    local role="$1" name="$2" state image
    if container_exists "$name"; then
        state="$(docker container inspect -f '{{.State.Status}}' "$name")"
        image="$(docker container inspect -f '{{.Config.Image}}' "$name")"
    else
        state="not created"
        image="-"
    fi
    printf '  %-12s %-12s %-14s %s\n' "$role" "$name" "$state" "$image"
}

show_containers() {
    log "Containers"
    printf '  %-12s %-12s %-14s %s\n' "ROLE" "NAME" "STATE" "IMAGE"
    container_line "database"    "$DB_CONTAINER"
    container_line "application" "$APP_CONTAINER"
}

show_network() {
    log "Network"
    if network_exists "$NETWORK_NAME"; then
        local driver members
        driver="$(docker network inspect -f '{{.Driver}}' "$NETWORK_NAME")"
        members="$(docker network inspect -f '{{range .Containers}}{{.Name}} {{end}}' "$NETWORK_NAME")"
        ok "'${NETWORK_NAME}' (driver: ${driver}) members: ${members:-none}"
    else
        warn "network '${NETWORK_NAME}' does not exist"
    fi
}

show_volume() {
    log "Volumes"
    local volume mount created
    for volume in "$VOLUME_NAME" "$LOG_VOLUME"; do
        if [[ "$volume" == "$VOLUME_NAME" ]]; then mount="$PG_DATA_MOUNT"; else mount="/var/log/sis"; fi
        if volume_exists "$volume"; then
            created="$(docker volume inspect -f '{{.CreatedAt}}' "$volume")"
            ok "'${volume}' exists (created ${created}) mounted at ${mount}"
        else
            warn "volume '${volume}' does not exist yet"
        fi
    done
}

show_images() {
    log "Application image"
    if image_exists "${APP_IMAGE}:${APP_IMAGE_TAG}"; then
        docker image ls "${APP_IMAGE}" \
            --format '  {{.Repository}}:{{.Tag}}  {{.ID}}  {{.Size}}  ({{.CreatedSince}})'
    else
        warn "image ${APP_IMAGE}:${APP_IMAGE_TAG} not built yet"
    fi
}

show_health() {
    log "Health checks"
    if container_running "$DB_CONTAINER" && db_is_ready; then
        ok "PostgreSQL: accepting connections (pg_isready)"
    else
        warn "PostgreSQL: not ready"
    fi

    if container_running "$APP_CONTAINER"; then
        if docker exec "$APP_CONTAINER" sis ping >/dev/null 2>&1; then
            ok "Application -> database: connected"
        else
            warn "Application -> database: connection FAILED (see: docker logs ${APP_CONTAINER})"
        fi
    else
        warn "Application container not running"
    fi

    if container_running "$DB_CONTAINER" && db_is_ready; then
        local count
        count="$(docker exec "$DB_CONTAINER" psql -U "$POSTGRES_USER" -d "$POSTGRES_DB" -tAc \
            'SELECT count(*) FROM students' 2>/dev/null || echo '?')"
        ok "Students stored: ${count}"
    fi
}

show_recent_logs() {
    log "Last application log lines (/var/log/sis/sis.log)"
    if container_running "$APP_CONTAINER"; then
        docker exec "$APP_CONTAINER" tail -n 5 /var/log/sis/sis.log 2>/dev/null \
            | sed 's/^/  /' || warn "no log file yet"
    else
        warn "application container not running"
    fi
}

main() {
    require_docker
    load_env

    show_containers
    show_network
    show_volume
    show_images
    show_health
    show_recent_logs
}

main "$@" || true
