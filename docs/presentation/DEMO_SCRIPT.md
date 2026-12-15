# Live Demo Script (≈ 7 minutes)

**Before the presentation (at home, the day before):**
```bash
./scripts/reset.sh -y            # clean state
./scripts/start.sh               # downloads/compiles once -> fast on demo day
./scripts/stop.sh
```
Open two terminal tabs in the project folder, font size large.
Have the GitHub repo (Actions tab, green run) and Docker Hub page open in the browser.

---

## 1. Start the system (1.5 min)
```bash
./scripts/start.sh
```
Say: *"The script creates a private bridge network and two named volumes,
starts the official PostgreSQL container, waits until `pg_isready` says the
database accepts connections, builds my C++ image - the unit tests run during
the build - and starts the app container on the same network. The last step
checks that the app can reach the database."*

Show idempotency:
```bash
./scripts/start.sh               # second run: "already exists / already running"
```

## 2. Show the Docker resources (1 min)
```bash
./scripts/status.sh
docker network inspect sis-net --format '{{range .Containers}}{{.Name}} {{end}}'
docker volume ls | grep sis
```
Say: *"The database port is not published to the host - only containers on
sis-net can reach it, by name, through Docker DNS."*

## 3. CRUD cycle (2 min)
```bash
./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
./sis add --id 1002 --name "Ayşe Nur" --surname Demir --dept ee --email Ayse@School.edu
./sis list
./sis update --id 1001 --email ali.yilmaz@school.edu
./sis get --id 1001
./sis delete --id 1002
./sis list
```
Point out: `ee` → `EE`, e-mail lower-cased (normalisation).

## 4. Validation, errors, transactions (1.5 min)
```bash
./sis add --id 1001 --name X --surname Y --dept CSE --email x@school.edu   # duplicate -> exit 5
echo $?
./sis add --id abc --name X --surname Y --dept CSE --email x@school.edu    # invalid -> exit 2
./sis add --id 2000 --name X --surname Y --dept CSE --email not-an-email   # invalid e-mail
./sis delete --id 9999                                                       # not found -> exit 4
docker exec sis-app tail -n 6 /var/log/sis/sis.log
```
Say: *"Every write runs in one transaction. If a check fails, the
transaction is rolled back - the log says 'transaction rolled back'."*

## 5. Persistence (0.5 min)
```bash
./scripts/stop.sh
./scripts/start.sh
./sis list                       # Ali is still there -> volume
```

## 6. Tests and CI (0.5 min)
```bash
./scripts/test.sh                # 23 unit + 12 integration
```
Show the green GitHub Actions run and the Docker Hub page in the browser.

## Fallback if something fails live
- No internet → images must already be pulled (done the day before).
- Port/permission problem → `./scripts/reset.sh -y && ./scripts/start.sh`.
- Keep screenshots of a successful run in the slides as backup.
