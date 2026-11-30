# Student Information System (SIS) on Docker

A C++ command-line Student Information System that stores student records in
PostgreSQL. The system runs as two Docker containers on a private network and
is orchestrated with Bash scripts only (no Docker Compose).

> **Status:** 🚧 Work in progress — System Programming term project (individual).

## Planned features

- CRUD on student records: `add`, `list`, `update`, `delete`
- PostgreSQL access through **libpqxx** with transaction management (commit / rollback)
- Input validation and meaningful error messages
- Logging of operations and errors
- Unit and integration tests
- Bash orchestration: `start.sh`, `stop.sh`, `reset.sh`, `status.sh`, `push.sh`
- GitHub Actions CI and a public Docker Hub image

## Architecture (planned)

```
                 ┌──────────────── sis-net (private bridge network) ───────────────┐
  host           │                                                                  │
  ./sis ──exec──▶│  sis-app (C++ CLI, custom image)  ──libpqxx──▶  sis-db (postgres) │
                 │                                                    │             │
                 └────────────────────────────────────────────────────┼─────────────┘
                                                                      ▼
                                                            sis-db-data (named volume)
```

## Repository layout (planned)

```
.
├── include/sis/        # Public headers
├── src/                # C++ sources
├── tests/              # Unit and integration tests
├── scripts/            # Bash orchestration scripts
├── Dockerfile          # Application image
├── CMakeLists.txt
├── .env.example        # Environment variable template
└── .github/workflows/  # CI pipeline
```

## Links

- Docker Hub image: _to be added_
- Documentation: `INSTALL.md`, `MANUAL.md` (to be added)

## Development workflow

- Branches: `main` (releases), `develop` (integration), `feature/*` (work)
- Every change goes through a Pull Request with a self-review checklist
- Tasks are tracked on the GitHub Projects board and in Issues

## License

MIT — see [LICENSE](LICENSE).
