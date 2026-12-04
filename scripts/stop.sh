#!/usr/bin/env bash
# Stops and removes the SIS containers and the network.
# The data volume is kept, so students are still there after ./scripts/start.sh.
# Idempotent: safe to run when nothing is running.
set -euo pipefail

# shellcheck source=scripts/lib.sh
source "$(dirname "${BASH_SOURCE[0]}")/lib.sh"

on_exit() {
  local status=$?
  if [ "$status" -ne 0 ]; then
    log_error "stop.sh failed (exit code $status)."
  fi
}
trap on_exit EXIT

remove_network() {
  if network_exists "$NETWORK_NAME"; then
    docker network rm "$NETWORK_NAME" >/dev/null
    log_ok "Removed network $NETWORK_NAME"
  else
    log_info "Network $NETWORK_NAME does not exist (nothing to do)"
  fi
}

main() {
  require_docker
  load_env

  # App first: it depends on the database.
  remove_container "$APP_CONTAINER"
  remove_container "$DB_CONTAINER"
  remove_network

  log_ok "SIS stopped. Data volume $VOLUME_NAME is kept."
}

main "$@"
