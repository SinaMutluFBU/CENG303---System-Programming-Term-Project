# User Manual

All commands are run from the repository root after `./scripts/start.sh`.
`./sis` forwards the command into the running application container.

```
./sis <command> [options]
```

Options can be written as `--key value` or `--key=value`.

## Commands

### add — create a student

```bash
./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
```

All five options are required.

### get — show one student

```bash
./sis get --id 1001
```

### list — show students

```bash
./sis list
./sis list --dept CSE
```

```
ID    NAME    SURNAME  DEPT  EMAIL
----------------------------------------------------
1001  Ali     Yılmaz   CSE   ali.yilmaz@school.edu
1003  Mehmet  Demir    CSE   mehmet.demir@school.edu
2 students
```

### update — change some fields

```bash
./sis update --id 1001 --email ali.yilmaz@school.edu
./sis update --id 1001 --name "Ali Can" --dept EE
```

Only the given fields change. At least one of `--name`, `--surname`, `--dept`,
`--email` is required. The ID itself cannot be changed.

### delete — remove a student

```bash
./sis delete --id 1001
```

### import — add many students atomically

```bash
./sis import --file examples/students.csv
```

CSV format (header line optional, no quoted fields):

```
id,name,surname,department,email
1001,Ali,Yılmaz,CSE,ali.yilmaz@school.edu
```

The whole file is validated first, then inserted in **one transaction**. If any
row fails (for example its ID already exists), the transaction is rolled back and
**no** row is stored:

```bash
./sis import --file examples/students_bad.csv
# error: Import rolled back at record 3 (ID 1001): a student with this ID already exists.
```

### init, help, version

```bash
./sis init      # create the table if it does not exist (start.sh does this)
./sis help
./sis version
```

## Validation rules

| Field | Rule | Normalisation |
|---|---|---|
| `--id` | whole number 1 … 2147483647 | — |
| `--name`, `--surname` | 1–50 characters: letters (incl. ç, ğ, ı, ö, ş, ü …), spaces, `-`, `'` | surrounding spaces trimmed |
| `--dept` | 2–10 ASCII letters | upper case (`cse` → `CSE`) |
| `--email` | `local@domain.tld`, max 254 characters | lower case |

IDs and e-mail addresses are unique.

## Exit codes

| Code | Meaning | Example |
|---|---|---|
| 0 | success | |
| 1 | unexpected error | |
| 2 | invalid command line or input | bad e-mail, unknown option |
| 3 | student not found | `delete --id 42` when 42 does not exist |
| 4 | conflict | duplicate ID or e-mail |
| 5 | database error | database unreachable |

Errors are printed to stderr as `error: <message>`, so scripts can check `$?`.

## Logs

Every operation and error is appended to `/var/log/sis/sis.log` in the
`sis-app-logs` volume:

```bash
docker exec sis-app tail -n 20 /var/log/sis/sis.log
```

```
2026-12-10T14:03:22Z [INFO] add id=1001 dept=CSE
2026-12-10T14:03:40Z [ERROR] command=delete failed: No student with ID 42.
```

Set `SIS_LOG_LEVEL` in `.env` to `DEBUG`, `INFO`, `WARN` or `ERROR`
(takes effect after `./scripts/start.sh`).

## Orchestration scripts

| Command | What it does |
|---|---|
| `./scripts/start.sh` | Start or repair the whole system; safe to run repeatedly. |
| `./scripts/start.sh --pull` | Same, but use the Docker Hub image instead of building. |
| `./scripts/status.sh` | Show containers, health, network, volumes, readiness and number of students. |
| `./scripts/stop.sh` | Stop everything; data is kept. |
| `./scripts/reset.sh` | Stop everything and delete all data (asks first; `--yes` to skip). |
| `./scripts/test.sh` | Run the automated tests in Docker. |
| `./scripts/push.sh v1.0` | Publish the image to Docker Hub. |

## Using the image directly

```bash
docker run --rm sinamutlufbu/sis-project-app:v1.0 help
```

Database commands need the `SIS_DB_HOST`, `SIS_DB_PORT`, `SIS_DB_NAME`,
`SIS_DB_USER` and `SIS_DB_PASSWORD` environment variables and a network on
which the database is reachable. `start.sh` sets all of this up.
