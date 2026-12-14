# Installation

## 1. Requirements

| Needed for | Software |
|---|---|
| Running the system | Docker (Docker Desktop on macOS/Windows, Docker Engine on Linux), Bash, Git |
| Building outside Docker (optional) | CMake ≥ 3.20, a C++17 compiler, libpqxx, pkg-config |
| Linting scripts (optional) | shellcheck |

Nothing else is required on the host: the C++ program is compiled inside Docker.

### macOS

```bash
# Docker Desktop: https://www.docker.com/products/docker-desktop/ (install and start it)
brew install git shellcheck            # required / for linting
brew install cmake pkg-config libpqxx  # optional, for local builds
```

macOS ships Bash 3.2; the scripts are written to work with it.

### Ubuntu 24.04

```bash
sudo apt-get update
sudo apt-get install -y git docker.io shellcheck
sudo usermod -aG docker "$USER"   # log out and in again
# optional, for local builds:
sudo apt-get install -y build-essential cmake pkg-config libpqxx-dev
```

## 2. Get the code and configure

```bash
git clone https://github.com/SinaMutluFBU/CENG303---System-Programming-Term-Project.git sis-project
cd sis-project
cp .env.example .env
```

Edit `.env`:

- `POSTGRES_PASSWORD` — choose a password (required).
- `DOCKERHUB_USER` — your Docker Hub username (needed for `push.sh` and `start.sh --pull`).

Everything else has working defaults. `.env` is git-ignored.

## 3. Start

```bash
./scripts/start.sh
```

The first run downloads `postgres:latest` and `ubuntu:24.04` and compiles the
application (a few minutes). Later runs reuse the Docker build cache.

To use the published image instead of building:

```bash
./scripts/start.sh --pull
```

Check everything is up:

```bash
./scripts/status.sh
./sis list
```

## 4. Run the tests

```bash
./scripts/test.sh
```

Builds the `test` stage of the Dockerfile and runs all unit and integration
tests against the running PostgreSQL container, in a separate schema
(`sis_test`) so your data is untouched.

### Local build without Docker (optional)

```bash
cmake -S . -B build -DSIS_BUILD_TESTS=ON
cmake --build build -j
ctest --test-dir build -L unit --output-on-failure
```

Integration tests run when `SIS_TEST_DB_PASSWORD` (and, if needed,
`SIS_TEST_DB_HOST`, `_PORT`, `_NAME`, `_USER`) point to a PostgreSQL server;
otherwise they are skipped.

The C++ standard is chosen automatically to match libpqxx: C++17 for
libpqxx 7.x, C++20 for libpqxx 8.

## 5. Stop / reset

```bash
./scripts/stop.sh            # remove containers and network, keep data
./scripts/reset.sh           # also delete the data volume (asks for confirmation)
./scripts/reset.sh --yes --images   # non-interactive, also delete built images
```

## 6. Publish the image (maintainer)

```bash
docker login                 # Docker Hub account registered with the school e-mail
./scripts/push.sh v1.0       # pushes :v1.0 and :latest for amd64 and arm64
```

Then set the repository to **Public** on Docker Hub.

The CI pipeline also publishes automatically when a `v*` tag is pushed, using the
repository secrets `DOCKERHUB_USERNAME` and `DOCKERHUB_TOKEN`
(Settings → Secrets and variables → Actions).

## Troubleshooting

| Symptom | Cause / fix |
|---|---|
| `Docker daemon is not running` | Start Docker Desktop and wait until it is ready. |
| `Missing .env` | `cp .env.example .env` and set `POSTGRES_PASSWORD`. |
| `PostgreSQL was not ready after 60s` | Check `docker logs sis-db`; raise `DB_WAIT_TIMEOUT` on slow machines. |
| `password authentication failed` after changing `POSTGRES_PASSWORD` | The password is set only when the volume is first created. Run `./scripts/reset.sh` (deletes data) or put the old password back. |
| Database container exits immediately with postgres 17 or older | Set `POSTGRES_DATA_DIR=/var/lib/postgresql/data` in `.env`. Version 18+ uses `/var/lib/postgresql`. |
| `SIS is not running` from `./sis` | Run `./scripts/start.sh` first. |
| Image works on Mac but not on an Intel PC | Push with the default multi-arch mode (`./scripts/push.sh`), not `--single-arch`. |
