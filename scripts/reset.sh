#!/usr/bin/env bash
# =============================================================================
# reset.sh - remove EVERYTHING: containers, network AND the data + log volumes.
# After this, the next ./scripts/start.sh starts with an empty database
# (sql/init.sql runs again because the volume is new).
#
# Usage: ./scripts/reset.sh          # asks for confirmation
#        ./scripts/reset.sh -y       # no question (for scripts / CI)
#        ./scripts/reset.sh --images # also delete local application + test images
# =============================================================================
set -Eeuo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=SCRIPTDIR/common.sh
source "${SCRIPT_DIR}/common.sh"

trap 'warn "command failed on line ${LINENO}: ${BASH_COMMAND}"' ERR

ASSUME_YES=false
REMOVE_IMAGES=false

usage() {
    printf 'Usage: %s [-y|--yes] [--images] [-h|--help]\n' "$(basename "$0")"
}

parse_args() {
    while (( $# > 0 )); do
        case "$1" in
            -y|--yes)  ASSUME_YES=true ;;
            --images)  REMOVE_IMAGES=true ;;
            -h|--help) usage; exit 0 ;;
            *) usage >&2; die "unknown option: $1" ;;
        esac
        shift
    done
}

confirm() {
    [[ "$ASSUME_YES" == true ]] && return 0
    if [[ ! -t 0 ]]; then
        die "refusing to delete data without confirmation; re-run with -y"
    fi
    local answer
    read -r -p "This deletes ALL student data in volume '${VOLUME_NAME}'. Continue? [y/N] " answer
    [[ "$answer" =~ ^[Yy]$ ]] || { log "aborted - nothing was deleted"; exit 0; }
}

remove_volumes() {
    local volume
    for volume in "$VOLUME_NAME" "$LOG_VOLUME"; do
        if volume_exists "$volume"; then
            docker volume rm "$volume" >/dev/null
            ok "removed volume '${volume}'"
        else
            ok "volume '${volume}' not present - nothing to do"
        fi
    done
}

remove_images() {
    local -a ids=()
    mapfile -t ids < <(docker image ls -q "${APP_IMAGE}" | sort -u)
    if (( ${#ids[@]} > 0 )); then
        docker image rm -f "${ids[@]}" >/dev/null
        ok "removed local images of ${APP_IMAGE}"
    else
        ok "no local images of ${APP_IMAGE}"
    fi
    if image_exists "$TEST_IMAGE"; then
        docker image rm -f "$TEST_IMAGE" >/dev/null
        ok "removed test image ${TEST_IMAGE}"
    fi
}

main() {
    parse_args "$@"
    require_docker
    load_env
    confirm

    log "1/3 Stop containers and network"
    bash "${SCRIPT_DIR}/stop.sh"

    log "2/3 Data and log volumes"
    remove_volumes

    log "3/3 Images"
    if [[ "$REMOVE_IMAGES" == true ]]; then
        remove_images
    else
        ok "local images kept (use --images to remove them)"
    fi

    printf '\n'
    ok "Reset complete. Run ./scripts/start.sh for a fresh system."
}

main "$@"
