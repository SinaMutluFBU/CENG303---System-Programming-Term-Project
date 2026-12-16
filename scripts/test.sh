#!/usr/bin/env bash
# Runs all unit and integration tests inside Docker against the running
# PostgreSQL container. Nothing needs to be installed on the host except Docker.
# Integration tests use a separate schema (sis_test), so real data is not touched.
#
# Usage: ./scripts/test.sh          (start the system first: ./scripts/start.sh)
set -euo pipefail

# shellcheck source=scripts/lib.sh
source "$(dirname "${BASH_SOURCE[0]}")/lib.sh"

on_exit() {
  local status=$?
  if [ "$status" -ne 0 ]; then
    log_error "Tests failed or could not run (exit code $status)."
  fi
}
trap on_exit EXIT

main() {
  require_docker
  load_env
  container_running "$DB_CONTAINER" || die "Database is not running. Start it with ./scripts/start.sh"
  db_ready || die "Database is not ready yet. Check ./scripts/status.sh"

  local image="$APP_IMAGE-test:local"
  log_info "Building test image $image..."
  docker build --quiet --target test --tag "$image" "$PROJECT_ROOT" >/dev/null

  export SIS_TEST_DB_HOST="$DB_CONTAINER" SIS_TEST_DB_PORT=5432 SIS_TEST_DB_NAME="$POSTGRES_DB" \
         SIS_TEST_DB_USER="$POSTGRES_USER" SIS_TEST_DB_PASSWORD="$POSTGRES_PASSWORD" \
         SIS_TEST_DB_SCHEMA=sis_test

  log_info "Running unit and integration tests..."
  docker run --rm --network "$NETWORK_NAME" \
    --env SIS_TEST_DB_HOST --env SIS_TEST_DB_PORT --env SIS_TEST_DB_NAME \
    --env SIS_TEST_DB_USER --env SIS_TEST_DB_PASSWORD --env SIS_TEST_DB_SCHEMA \
    "$image" ctest --output-on-failure
  log_ok "All tests passed"
}

main "$@"
