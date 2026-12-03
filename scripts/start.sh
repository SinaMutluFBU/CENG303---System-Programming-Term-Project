#!/usr/bin/env bash
# Starts the SIS system:
#   1. private bridge network      4. waits for readiness with pg_isready
#   2. named volume for the data   5. builds (or pulls) the application image
#   3. PostgreSQL container        6. runs the application container
# Idempotent: running it again reuses what already exists and never fails
# because something is "already there".
#
# Usage: ./scripts/start.sh
set -euo pipefail

# shellcheck source=scripts/lib.sh
source "$(dirname "${BASH_SOURCE[0]}")/lib.sh"

APP_CREATED=false

usage() { sed -n '2,9p' "$0" | sed 's/^# \{0,1\}//'; }

# Cleanup on failure: never leave a half-started application container behind.
on_exit() {
  local status=$?
  if [ "$status" -ne 0 ]; then
    if [ "$APP_CREATED" = true ] && container_exists "$APP_CONTAINER"; then
      docker rm --force "$APP_CONTAINER" >/dev/null 2>&1 || true
      log_warn "Removed partially started container $APP_CONTAINER"
    fi
    log_error "start.sh failed (exit code $status). Run ./scripts/status.sh to inspect the state."
  fi
}
trap on_exit EXIT
trap 'log_error "Interrupted"; exit 130' INT TERM

ensure_network() {
  if network_exists "$NETWORK_NAME"; then
    log_info "Network $NETWORK_NAME already exists"
    return
  fi
  local internal_flag=""
  if [ "$NETWORK_INTERNAL" = true ]; then
    internal_flag="--internal"   # containers get no route to the internet
  fi
  # shellcheck disable=SC2086 # internal_flag is intentionally word-split (may be empty)
  docker network create --driver bridge $internal_flag "$NETWORK_NAME" >/dev/null
  log_ok "Created network $NETWORK_NAME (bridge${internal_flag:+, internal})"
}

ensure_volume() {
  local v
  for v in "$VOLUME_NAME" "$LOG_VOLUME_NAME"; do
    if volume_exists "$v"; then
      log_info "Volume $v already exists"
    else
      docker volume create "$v" >/dev/null
      log_ok "Created volume $v"
    fi
  done
}

start_database() {
  if container_running "$DB_CONTAINER"; then
    log_info "Database container $DB_CONTAINER is already running"
    return
  fi
  if container_exists "$DB_CONTAINER"; then
    docker start "$DB_CONTAINER" >/dev/null
    log_ok "Restarted existing database container $DB_CONTAINER"
    return
  fi
  # The password is passed as "-e NAME" (no value): Docker reads it from this
  # script's environment, so it never appears in the process list.
  docker run --detach \
    --name "$DB_CONTAINER" \
    --network "$NETWORK_NAME" \
    --volume "$VOLUME_NAME:$POSTGRES_DATA_DIR" \
    --env POSTGRES_DB \
    --env POSTGRES_USER \
    --env POSTGRES_PASSWORD \
    --health-cmd "pg_isready -q -h 127.0.0.1 -U $POSTGRES_USER -d $POSTGRES_DB" \
    --health-interval 5s --health-timeout 3s --health-retries 10 \
    --restart unless-stopped \
    "$POSTGRES_IMAGE" >/dev/null
  log_ok "Started database container $DB_CONTAINER ($POSTGRES_IMAGE)"
}

wait_for_database() {
  log_info "Waiting for PostgreSQL to accept connections (timeout ${DB_WAIT_TIMEOUT}s)..."
  local deadline=$((SECONDS + DB_WAIT_TIMEOUT))
  until db_ready; do
    if ! container_running "$DB_CONTAINER"; then
      docker logs --tail 20 "$DB_CONTAINER" >&2 || true
      die "Database container stopped unexpectedly (logs above)."
    fi
    if [ "$SECONDS" -ge "$deadline" ]; then
      docker logs --tail 20 "$DB_CONTAINER" >&2 || true
      die "PostgreSQL was not ready after ${DB_WAIT_TIMEOUT}s (logs above)."
    fi
    sleep 1
  done
  log_ok "PostgreSQL is ready"
}

build_app_image() {
  log_warn "build_app_image: implemented together with the Dockerfile (#10)"
}

start_app_container() {
  log_warn "start_app_container: implemented together with the Dockerfile (#10)"
}

main() {
  case "${1:-}" in
    "") ;;
    -h|--help) usage; exit 0 ;;
    *) die "Unknown option: $1 (see --help)" ;;
  esac

  require_docker
  load_env

  ensure_network
  ensure_volume
  start_database
  wait_for_database
  build_app_image
  start_app_container

  log_ok "Database is up. The application container follows in the next step."
}

main "$@"
