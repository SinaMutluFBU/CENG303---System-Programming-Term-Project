# Student Information System (SIS) on Docker

[![CI](https://github.com/SinaMutluFBU/CENG303---System-Programming-Term-Project/actions/workflows/ci.yml/badge.svg)](https://github.com/SinaMutluFBU/CENG303---System-Programming-Term-Project/actions/workflows/ci.yml)

A C++ command-line Student Information System that stores student records in
PostgreSQL. It runs as two Docker containers on a private network and is
orchestrated **only with Bash scripts** (no Docker Compose).

System Programming term project (individual).

**Docker Hub image:** <https://hub.docker.com/r/sinamutlufbu/sis-project-app>
(`docker pull sinamutlufbu/sis-project-app:v1.0`)

## Quick start

```bash
cp .env.example .env          # then set POSTGRES_PASSWORD (and DOCKERHUB_USER)
./scripts/start.sh            # network + volume + PostgreSQL + app
./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
./sis list
./sis update --id 1001 --email ali.yilmaz@school.edu
./sis delete --id 1001
./scripts/stop.sh
```

Only Docker is needed on the host. Full instructions: [INSTALL.md](INSTALL.md).
All commands and options: [MANUAL.md](MANUAL.md).

## Features

- **CRUD**: `add`, `get`, `list [--dept]`, `update` (partial), `delete`
- **Transactions**: every write runs in a `pqxx::work`; errors roll back automatically.
  `import --file` stores a whole CSV file in **one** transaction — all rows or none.
- **Validation**: ID range, names (Unicode letters), department code, e-mail format;
  duplicates are reported as clear conflicts.
- **Security**: parameterised SQL only (no SQL injection), password only in `.env`
  (git-ignored), non-root read-only app container with all capabilities dropped,
  database not published to the host, internal network without internet access.
- **Logging**: operations and errors are written to `/var/log/sis/sis.log`
  in a named volume (`sis-app-logs`).
- **Meaningful exit codes**: 0 ok, 2 invalid input, 3 not found, 4 duplicate, 5 database.
- **Tests**: 27 unit + 12 integration tests (GoogleTest), runnable in Docker with `./scripts/test.sh`.
- **CI**: shellcheck, build + tests against PostgreSQL, full Docker end-to-end run,
  multi-arch image publish on `v*` tags.

## Architecture

```
                     sis-net  (user-defined bridge network, --internal)
            ┌───────────────────────────────────────────────────────────────┐
  host      │                                                               │
  ./sis ────┼─ docker exec ─▶  sis-app                    sis-db            │
            │                 (C++ CLI, our image) ─TCP─▶ (postgres:latest)  │
            │                  │ uid 10001, read-only      │ 5432 (not       │
            │                  │                           │ published)      │
            └──────────────────┼───────────────────────────┼─────────────────┘
                               ▼                           ▼
                        sis-app-logs (volume)       sis-db-data (volume)
```

- `sis-db` uses the official `postgres:latest` image; data lives in the named
  volume `sis-db-data`, so it survives `stop.sh` / `start.sh`.
- `sis-app` is built from this repository's multi-stage [Dockerfile](Dockerfile)
  (builder → test → runtime). It idles, and the host wrapper `./sis` forwards each
  command with `docker exec`. The container reaches the database by its name `sis-db`
  through Docker's embedded DNS.
- `start.sh` waits with `pg_isready` (over TCP) until PostgreSQL really accepts
  connections before starting the app.

### Code structure

```
include/sis/          headers
  student.hpp         Student and StudentUpdate types
  validator.hpp       input validation / normalisation
  repository.hpp      StudentRepository interface
  pg_repository.hpp   PostgreSQL implementation (libpqxx)
  cli.hpp             argument parser, CSV reader, App (command execution)
  config.hpp          connection settings from environment variables
  logger.hpp          file logger
  errors.hpp          error types and exit codes
src/                  implementations + main.cpp
tests/unit/           validator, CLI (with an in-memory repository), config
tests/integration/    repository against a real PostgreSQL (isolated schema sis_test)
scripts/              start, stop, reset, status, push, test (+ shared lib.sh)
sis                   host wrapper around docker exec
```

The CLI depends only on the `StudentRepository` interface, so the same `App`
code runs against PostgreSQL in production and against an in-memory fake in
unit tests.

## Scripts

| Script | Purpose |
|---|---|
| `scripts/start.sh [--pull]` | Create network/volumes, start DB, wait with `pg_isready`, build (or pull) and run the app. Idempotent. |
| `scripts/stop.sh` | Stop and remove containers and network. Keeps data. Idempotent. |
| `scripts/reset.sh [--yes] [--images]` | Remove containers, network **and volumes** (all data). |
| `scripts/status.sh` | Containers, health, network, volumes, readiness, row count. |
| `scripts/push.sh [vX.Y] [--single-arch]` | Push `sinamutlufbu/sis-project-app:<version>` and `:latest` (amd64 + arm64). |
| `scripts/test.sh` | Run all unit and integration tests inside Docker. |

All scripts use `set -euo pipefail`, a `trap` for error reporting/cleanup,
read `.env` without executing it, and pass `shellcheck`.

## Development workflow

- Branches: `main` (releases), `develop` (integration), `feature/*`
- Every change goes through a Pull Request with a self-review checklist;
  direct pushes to `main`/`develop` are blocked by branch rules.
- Tasks: GitHub Issues + Projects board; decisions: issues labelled `decision`.
- Weekly progress notes: [Wiki](https://github.com/SinaMutluFBU/CENG303---System-Programming-Term-Project/wiki)

## References

- libpqxx documentation — <https://libpqxx.readthedocs.io/>
- PostgreSQL Docker image — <https://hub.docker.com/_/postgres>
- PostgreSQL `pg_isready` — <https://www.postgresql.org/docs/current/app-pg-isready.html>
- GoogleTest — <https://github.com/google/googletest>
- Docker multi-platform builds — <https://docs.docker.com/build/building/multi-platform/>
- ShellCheck — <https://www.shellcheck.net/>

## Acknowledgements

Parts of this project were prepared with the help of an AI assistant
(Claude, Anthropic). All code was reviewed, tested and is understood by the author.

## License

MIT — see [LICENSE](LICENSE).
