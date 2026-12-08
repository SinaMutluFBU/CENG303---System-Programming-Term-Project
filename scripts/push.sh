#!/usr/bin/env bash
# Builds and pushes the application image to Docker Hub as
#   <DOCKERHUB_USER>/sis-project-app:<version>  and  :latest
#
# By default the image is built for linux/amd64 AND linux/arm64, so it runs on
# Intel/AMD machines as well as Apple Silicon Macs.
#
# Usage: ./scripts/push.sh [version] [--single-arch]
#   version        tag such as v1.0 (default: APP_VERSION from .env)
#   --single-arch  push only the image built for this machine (faster)
#
# Requires: DOCKERHUB_USER in .env and a prior `docker login`.
set -euo pipefail

# shellcheck source=scripts/lib.sh
source "$(dirname "${BASH_SOURCE[0]}")/lib.sh"

on_exit() {
  local status=$?
  if [ "$status" -ne 0 ]; then
    log_error "push.sh failed (exit code $status). Are you logged in? Run: docker login"
  fi
}
trap on_exit EXIT

usage() { sed -n '2,13p' "$0" | sed 's/^# \{0,1\}//'; }

BUILDER_NAME="sis-builder"
PLATFORMS="linux/amd64,linux/arm64"

ensure_builder() {
  if docker buildx inspect "$BUILDER_NAME" >/dev/null 2>&1; then
    log_info "Using buildx builder $BUILDER_NAME"
  else
    docker buildx create --name "$BUILDER_NAME" --driver docker-container >/dev/null
    log_ok "Created buildx builder $BUILDER_NAME"
  fi
}

main() {
  local version="" single=false
  while [ $# -gt 0 ]; do
    case "$1" in
      --single-arch) single=true ;;
      -h|--help) usage; exit 0 ;;
      -*) die "Unknown option: $1 (see --help)" ;;
      *) version="$1" ;;
    esac
    shift
  done

  require_docker
  load_env
  has_dockerhub_user || die "Set DOCKERHUB_USER in .env to your Docker Hub username."
  version="${version:-$APP_VERSION}"
  [[ "$version" =~ ^v[0-9]+(\.[0-9]+){1,2}$ ]] || die "Version must look like v1.0 or v1.0.1, got '$version'."

  local repo
  repo="$(image_repo)"

  if [ "$single" = true ]; then
    log_info "Building $repo:$version for this machine only..."
    docker build --target runtime --tag "$repo:$version" --tag "$repo:latest" "$PROJECT_ROOT"
    docker push "$repo:$version"
    docker push "$repo:latest"
  else
    require_cmd docker
    docker buildx version >/dev/null 2>&1 || die "docker buildx is required for multi-arch builds (use --single-arch)."
    ensure_builder
    log_info "Building and pushing $repo:$version for $PLATFORMS (this can take a few minutes)..."
    docker buildx build --builder "$BUILDER_NAME" --platform "$PLATFORMS" --target runtime \
      --tag "$repo:$version" --tag "$repo:latest" --push "$PROJECT_ROOT"
  fi

  log_ok "Pushed $repo:$version and $repo:latest"
  echo "    https://hub.docker.com/r/$repo"
  echo "    Make sure the repository visibility is Public on Docker Hub."
}

main "$@"
