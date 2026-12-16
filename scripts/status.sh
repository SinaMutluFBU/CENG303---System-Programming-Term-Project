#!/usr/bin/env bash
# Shows the state of the SIS containers, network, volumes and database.
# Read-only: never changes anything.
set -euo pipefail

# shellcheck source=scripts/lib.sh
source "$(dirname "${BASH_SOURCE[0]}")/lib.sh"

trap 'log_error "status.sh failed (exit code $?)."' ERR

row() { printf '  %-14s %s\n' "$1" "$2"; }

show_container() {
  local name="$1"
  if ! container_exists "$name"; then
    row "$name" "not created"
    return
  fi
  local state health image
  state="$(docker container inspect -f '{{.State.Status}}' "$name")"
  health="$(docker container inspect -f '{{if .State.Health}}{{.State.Health.Status}}{{else}}-{{end}}' "$name")"
  image="$(docker container inspect -f '{{.Config.Image}}' "$name")"
  row "$name" "$state (health: $health) image: $image"
}

show_network() {
  if ! network_exists "$NETWORK_NAME"; then
    row "$NETWORK_NAME" "not created"
    return
  fi
  local driver internal members
  driver="$(docker network inspect -f '{{.Driver}}' "$NETWORK_NAME")"
  internal="$(docker network inspect -f '{{.Internal}}' "$NETWORK_NAME")"
  members="$(docker network inspect -f '{{range .Containers}}{{.Name}} {{end}}' "$NETWORK_NAME")"
  row "$NETWORK_NAME" "driver=$driver internal=$internal containers: ${members:-none}"
}

show_volume() {
  if volume_exists "$1"; then
    row "$1" "present (driver: $(docker volume inspect -f '{{.Driver}}' "$1"))"
  else
    row "$1" "not created"
  fi
}

show_database() {
  if ! container_running "$DB_CONTAINER"; then
    row "readiness" "database container is not running"
    return
  fi
  if ! db_ready; then
    row "readiness" "not accepting connections yet"
    return
  fi
  local count
  count="$(docker exec "$DB_CONTAINER" psql -U "$POSTGRES_USER" -d "$POSTGRES_DB" -tAc \
            "SELECT count(*) FROM students" 2>/dev/null || echo "table not created yet")"
  row "readiness" "accepting connections"
  row "students" "$count"
}

main() {
  require_docker
  load_env

  echo "Containers:"; show_container "$DB_CONTAINER"; show_container "$APP_CONTAINER"
  echo "Network:";    show_network
  echo "Volumes:";    show_volume "$VOLUME_NAME"; show_volume "$LOG_VOLUME_NAME"
  echo "Database:";   show_database
}

main "$@"
