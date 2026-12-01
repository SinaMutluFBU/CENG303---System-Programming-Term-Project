#!/usr/bin/env bash
# Starts the SIS system: network, volume, PostgreSQL, application image and container.
# Safe to run multiple times (idempotent).
set -euo pipefail

# shellcheck source=scripts/lib.sh
source "$(dirname "${BASH_SOURCE[0]}")/lib.sh"

on_exit() {
  local status=$?
  if [ "$status" -ne 0 ]; then
    log_error "start.sh failed (exit code $status). Run ./scripts/status.sh to inspect the state."
  fi
}
trap on_exit EXIT

ensure_network()      { log_warn "ensure_network: not implemented yet"; }
ensure_volume()       { log_warn "ensure_volume: not implemented yet"; }
start_database()      { log_warn "start_database: not implemented yet"; }
wait_for_database()   { log_warn "wait_for_database: not implemented yet"; }
build_app_image()     { log_warn "build_app_image: not implemented yet"; }
start_app_container() { log_warn "start_app_container: not implemented yet"; }

main() {
  require_docker
  load_env

  ensure_network
  ensure_volume
  start_database
  wait_for_database
  build_app_image
  start_app_container

  log_ok "SIS is up (skeleton)."
}

main "$@"
