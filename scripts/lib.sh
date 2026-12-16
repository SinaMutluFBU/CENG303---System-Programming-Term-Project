#!/usr/bin/env bash
# Shared helpers for the SIS orchestration scripts.
# This file is sourced, never executed directly. Compatible with bash 3.2 (macOS).

# Absolute path of the repository root (parent of scripts/).
PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
export PROJECT_ROOT

# ---------- logging ----------
if [ -t 1 ]; then
  C_RESET=$'\033[0m'; C_BLUE=$'\033[34m'; C_GREEN=$'\033[32m'; C_YELLOW=$'\033[33m'; C_RED=$'\033[31m'
else
  C_RESET=""; C_BLUE=""; C_GREEN=""; C_YELLOW=""; C_RED=""
fi

log_info()  { printf '%s[INFO]%s  %s\n' "$C_BLUE"   "$C_RESET" "$*"; }
log_ok()    { printf '%s[OK]%s    %s\n' "$C_GREEN"  "$C_RESET" "$*"; }
log_warn()  { printf '%s[WARN]%s  %s\n' "$C_YELLOW" "$C_RESET" "$*" >&2; }
log_error() { printf '%s[ERROR]%s %s\n' "$C_RED"    "$C_RESET" "$*" >&2; }
die()       { log_error "$*"; exit 1; }

# ---------- prerequisites ----------
require_cmd() {
  command -v "$1" >/dev/null 2>&1 || die "Required command '$1' not found. See INSTALL.md."
}

require_docker() {
  require_cmd docker
  docker info >/dev/null 2>&1 || die "Docker daemon is not running. Start Docker Desktop and retry."
}

# ---------- environment ----------
# Loads KEY=VALUE pairs from .env without executing the file as code.
# Lines that are empty or start with '#' are ignored. Values may be quoted.
# Set SIS_ENV_FILE to use a different file (e.g. in CI).
load_env() {
  local env_file="${SIS_ENV_FILE:-$PROJECT_ROOT/.env}"
  if [ ! -f "$env_file" ]; then
    die "Missing $env_file. Create it with: cp .env.example .env"
  fi

  local line key value
  while IFS= read -r line || [ -n "$line" ]; do
    line="${line%$'\r'}"                                  # tolerate CRLF files
    case "$line" in ''|'#'*) continue ;; esac
    key="${line%%=*}"
    value="${line#*=}"
    if ! [[ "$key" =~ ^[A-Za-z_][A-Za-z0-9_]*$ ]]; then
      die "Invalid line in $env_file: $line"
    fi
    # Strip one layer of matching surrounding quotes.
    case "$value" in
      \"*\") value="${value#\"}"; value="${value%\"}" ;;
      \'*\') value="${value#\'}"; value="${value%\'}" ;;
    esac
    export "$key=$value"
  done < "$env_file"

  # Defaults for anything not set in .env.
  : "${POSTGRES_IMAGE:=postgres:latest}"
  : "${POSTGRES_DATA_DIR:=/var/lib/postgresql}"
  : "${POSTGRES_DB:=sis}"
  : "${POSTGRES_USER:=sis_user}"
  : "${DB_CONTAINER:=sis-db}"
  : "${APP_CONTAINER:=sis-app}"
  : "${NETWORK_NAME:=sis-net}"
  : "${NETWORK_INTERNAL:=true}"
  : "${VOLUME_NAME:=sis-db-data}"
  : "${LOG_VOLUME_NAME:=sis-app-logs}"
  : "${DOCKERHUB_USER:=}"
  : "${APP_IMAGE:=sis-project-app}"
  : "${APP_VERSION:=v1.0}"
  : "${DB_WAIT_TIMEOUT:=60}"
  : "${SIS_LOG_LEVEL:=INFO}"
  export POSTGRES_IMAGE POSTGRES_DATA_DIR POSTGRES_DB POSTGRES_USER DB_CONTAINER APP_CONTAINER \
         NETWORK_NAME NETWORK_INTERNAL VOLUME_NAME LOG_VOLUME_NAME DOCKERHUB_USER APP_IMAGE \
         APP_VERSION DB_WAIT_TIMEOUT SIS_LOG_LEVEL

  [ -n "${POSTGRES_PASSWORD:-}" ] || die "POSTGRES_PASSWORD must be set in $env_file"
  [[ "$DB_WAIT_TIMEOUT" =~ ^[0-9]+$ ]] || die "DB_WAIT_TIMEOUT must be a number of seconds"
}

# True when DOCKERHUB_USER is a real account name (not empty / not the template value).
has_dockerhub_user() {
  [ -n "$DOCKERHUB_USER" ] && [ "$DOCKERHUB_USER" != "your-dockerhub-username" ]
}

# Repository part of the application image: <user>/sis-project-app, or local/sis-project-app.
image_repo() {
  if has_dockerhub_user; then
    printf '%s/%s' "$DOCKERHUB_USER" "$APP_IMAGE"
  else
    printf 'local/%s' "$APP_IMAGE"
  fi
}

# ---------- docker state queries ----------
network_exists()    { docker network inspect "$1" >/dev/null 2>&1; }
volume_exists()     { docker volume inspect "$1"  >/dev/null 2>&1; }
container_exists()  { docker container inspect "$1" >/dev/null 2>&1; }
container_running() {
  [ "$(docker container inspect -f '{{.State.Running}}' "$1" 2>/dev/null || echo false)" = "true" ]
}

# pg_isready over TCP inside the DB container. TCP (127.0.0.1) instead of the
# Unix socket matters: during first initialisation the image runs a temporary
# server that only listens on the socket, which would report "ready" too early.
db_ready() {
  docker exec "$DB_CONTAINER" pg_isready -q -h 127.0.0.1 -p 5432 -U "$POSTGRES_USER" -d "$POSTGRES_DB" >/dev/null 2>&1
}

# Removes a container if it exists (stops it first). Idempotent.
remove_container() {
  local name="$1"
  if container_exists "$name"; then
    docker stop --time 10 "$name" >/dev/null 2>&1 || true
    docker rm --force "$name" >/dev/null
    log_ok "Removed container $name"
  else
    log_info "Container $name does not exist (nothing to do)"
  fi
}
