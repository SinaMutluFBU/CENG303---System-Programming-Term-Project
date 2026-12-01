#!/usr/bin/env bash
# Stops and removes the SIS containers and network. Data in the volume is kept.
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

remove_container() { log_warn "remove_container $1: not implemented yet"; }
remove_network()   { log_warn "remove_network: not implemented yet"; }

main() {
  require_docker
  load_env

  remove_container "$APP_CONTAINER"
  remove_container "$DB_CONTAINER"
  remove_network

  log_ok "SIS stopped (skeleton)."
}

main "$@"
