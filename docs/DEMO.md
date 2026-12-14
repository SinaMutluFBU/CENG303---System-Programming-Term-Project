# Demo Script (presentation day)

Target length: about 7 minutes. Run from the repository root.

## 0. Before the session

```bash
./scripts/reset.sh --yes          # clean state
docker pull postgres:latest       # avoid download time during the demo
docker pull ubuntu:24.04
./scripts/start.sh && ./scripts/stop.sh   # warm the build cache
```

Open in browser tabs: GitHub repo (Insights → Contributors), latest green Actions run,
Projects board, Wiki, Docker Hub page.

## 1. No Compose, scripts are clean (30 s)

```bash
ls docker-compose* 2>/dev/null || echo "no compose file"
shellcheck -x scripts/*.sh sis && echo "shellcheck clean"
```

## 2. Start the system — twice (1.5 min)

```bash
./scripts/start.sh
./scripts/start.sh        # idempotent: "already exists", no errors
./scripts/status.sh
```

Explain: network `sis-net` (bridge, internal), volume `sis-db-data`,
`pg_isready` wait, multi-stage image, app container idling for `docker exec`.

## 3. CRUD cycle (2 min)

```bash
./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
./sis list
./sis update --id 1001 --email ali.yilmaz@school.edu
./sis get --id 1001
./sis delete --id 1001
./sis list
```

Error handling:

```bash
./sis add --id 1002 --name Ayşe --surname Kaya --dept EE --email not-an-email ; echo "exit $?"
./sis delete --id 9999 ; echo "exit $?"
```

## 4. Transaction rollback (1 min)

```bash
./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
cat examples/students_bad.csv          # rows 2001, 2002 are new, row 3 duplicates 1001
./sis import --file examples/students_bad.csv ; echo "exit $?"
./sis list                             # still only 1001: 2001 and 2002 were rolled back
```

## 5. Persistence (45 s)

```bash
./scripts/stop.sh
./scripts/start.sh
./sis list                             # 1001 is still there (named volume)
```

## 6. Tests and CI (1 min)

```bash
./scripts/test.sh                      # 39 tests: 27 unit + 12 integration
```

Show the latest green GitHub Actions run and the Docker Hub page.

## 7. Clean up

```bash
./scripts/reset.sh                     # asks for confirmation
```
