#!/usr/bin/env bash
# Removes EVERYTHING the system created: containers, network, data volume and
# log volume. All student records are deleted permanently.
#
# Usage: ./scripts/reset.sh [-y|--yes] [--images]
#   -y, --yes   do not ask for confirmation (required when not interactive)
#   --images    also remove the locally built application images
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=scripts/lib.sh
source "$SCRIPT_DIR/lib.sh"

on_exit() {
  local status=$?
  if [ "$status" -ne 0 ]; then
    log_error "reset.sh failed (exit code $status)."
  fi
}
trap on_exit EXIT

usage() { sed -n '2,8p' "$0" | sed 's/^# \{0,1\}//'; }

confirm() {
  if [ "$ASSUME_YES" = true ]; then
    return 0
  fi
  if [ ! -t 0 ]; then
    die "Refusing to delete data without confirmation. Re-run with --yes."
  fi
  local answer
  printf 'This permanently deletes all SIS data (volume %s). Continue? [y/N] ' "$VOLUME_NAME"
  read -r answer
  case "$answer" in
    y|Y|yes|YES) return 0 ;;
    *) log_info "Aborted, nothing was removed."; exit 0 ;;
  esac
}

remove_volume() {
  if volume_exists "$1"; then
    docker volume rm "$1" >/dev/null
    log_ok "Removed volume $1"
  else
    log_info "Volume $1 does not exist (nothing to do)"
  fi
}

remove_images() {
  local repo ids
  repo="$(image_repo)"
  ids="$(docker images --quiet "$repo" | sort -u)"
  if [ -n "$ids" ]; then
    # shellcheck disable=SC2086 # one image id per word
    docker rmi --force $ids >/dev/null
    log_ok "Removed images $repo:*"
  else
    log_info "No local images for $repo"
  fi
  if docker image inspect "$APP_IMAGE-test:local" >/dev/null 2>&1; then
    docker rmi --force "$APP_IMAGE-test:local" >/dev/null
    log_ok "Removed test image $APP_IMAGE-test:local"
  fi
}

ASSUME_YES=false
REMOVE_IMAGES=false

main() {
  while [ $# -gt 0 ]; do
    case "$1" in
      -y|--yes) ASSUME_YES=true ;;
      --images) REMOVE_IMAGES=true ;;
      -h|--help) usage; exit 0 ;;
      *) die "Unknown option: $1 (see --help)" ;;
    esac
    shift
  done

  require_docker
  load_env
  confirm

  "$SCRIPT_DIR/stop.sh"
  remove_volume "$VOLUME_NAME"
  remove_volume "$LOG_VOLUME_NAME"
  if [ "$REMOVE_IMAGES" = true ]; then
    remove_images
  fi

  log_ok "Reset complete. Run ./scripts/start.sh for a fresh system."
}

main "$@"
