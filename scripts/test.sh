#!/usr/bin/env bash
# =============================================================================
# test.sh - run the C++ test suites inside Docker containers.
#
#   unit        : no database needed (validation, CLI parsing, config)
#   integration : real PostgreSQL in the running `sis-db` container; tests
#                 use a private schema `sis_test`, real data is not touched
#
# Usage: ./scripts/test.sh                 # unit + integration
#        ./scripts/test.sh --unit
#        ./scripts/test.sh --integration   # needs ./scripts/start.sh first
# =============================================================================
set -Eeuo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=SCRIPTDIR/common.sh
source "${SCRIPT_DIR}/common.sh"

trap 'warn "command failed on line ${LINENO}: ${BASH_COMMAND}"' ERR

RUN_UNIT=true
RUN_INTEGRATION=true

usage() {
    printf 'Usage: %s [--unit | --integration] [-h|--help]\n' "$(basename "$0")"
}

parse_args() {
    while (( $# > 0 )); do
        case "$1" in
            --unit)        RUN_UNIT=true;  RUN_INTEGRATION=false ;;
            --integration) RUN_UNIT=false; RUN_INTEGRATION=true ;;
            -h|--help)     usage; exit 0 ;;
            *) usage >&2; die "unknown option: $1" ;;
        esac
        shift
    done
}

build_test_image() {
    docker build --target test -t "$TEST_IMAGE" "$PROJECT_ROOT"
    ok "built test image ${TEST_IMAGE}"
}

run_unit() {
    docker run --rm "$TEST_IMAGE" -L unit
    ok "unit tests passed"
}

run_integration() {
    if ! container_running "$DB_CONTAINER" || ! db_is_ready; then
        die "PostgreSQL is not running - start it first with ./scripts/start.sh"
    fi
    docker run --rm \
        --network "$NETWORK_NAME" \
        -e "DB_HOST=${DB_CONTAINER}" \
        -e "DB_PORT=5432" \
        -e "DB_NAME=${POSTGRES_DB}" \
        -e "DB_USER=${POSTGRES_USER}" \
        -e "DB_PASSWORD=${POSTGRES_PASSWORD}" \
        "$TEST_IMAGE" -L integration
    ok "integration tests passed"
}

main() {
    parse_args "$@"
    require_docker
    load_env

    log "1/3 Build test image";  build_test_image
    log "2/3 Unit tests"
    if [[ "$RUN_UNIT" == true ]]; then run_unit; else ok "skipped"; fi
    log "3/3 Integration tests"
    if [[ "$RUN_INTEGRATION" == true ]]; then run_integration; else ok "skipped"; fi

    printf '\n'
    ok "All requested tests passed."
}

main "$@"
