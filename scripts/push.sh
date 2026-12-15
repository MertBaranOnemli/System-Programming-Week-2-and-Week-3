#!/usr/bin/env bash
# =============================================================================
# push.sh - push the application image to Docker Hub.
#
# Pushes  <DOCKERHUB_USER>/sis-project-app:<APP_IMAGE_TAG>  and  :latest
#
# Login: if DOCKERHUB_TOKEN is set (e.g. in CI) it is used non-interactively,
# otherwise run `docker login` once yourself before using this script.
#
# Usage: ./scripts/push.sh            # uses APP_IMAGE_TAG from .env
#        ./scripts/push.sh v1.1       # override the tag
# =============================================================================
set -Eeuo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=SCRIPTDIR/common.sh
source "${SCRIPT_DIR}/common.sh"

trap 'warn "command failed on line ${LINENO}: ${BASH_COMMAND}"' ERR

main() {
    require_docker
    load_env

    local tag="${1:-$APP_IMAGE_TAG}"

    if [[ "$DOCKERHUB_USER" == "your-school-username" || -z "$DOCKERHUB_USER" ]]; then
        die "set DOCKERHUB_USER in .env to your Docker Hub (school e-mail) username"
    fi

    if [[ -n "${DOCKERHUB_TOKEN:-}" ]]; then
        log "Logging in to Docker Hub as ${DOCKERHUB_USER} (token)"
        printf '%s' "$DOCKERHUB_TOKEN" | docker login -u "$DOCKERHUB_USER" --password-stdin >/dev/null
        ok "logged in"
    fi

    log "1/2 Build ${APP_IMAGE}:${tag}"
    docker build -t "${APP_IMAGE}:${tag}" -t "${APP_IMAGE}:latest" "$PROJECT_ROOT"

    log "2/2 Push to Docker Hub"
    if ! docker push "${APP_IMAGE}:${tag}"; then
        die "push failed - run 'docker login' and check that DOCKERHUB_USER is correct"
    fi
    docker push "${APP_IMAGE}:latest"

    printf '\n'
    ok "Pushed: https://hub.docker.com/r/${APP_IMAGE}"
    ok "Pull with: docker pull ${APP_IMAGE}:${tag}"
}

main "$@"
