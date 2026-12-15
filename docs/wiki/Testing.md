# Testing

| Suite | Count | Command | Needs DB |
|---|---|---|---|
| Unit | 23 | `./scripts/test.sh --unit` or `ctest --test-dir build -L unit` | no |
| Integration | 12 | `./scripts/test.sh --integration` | yes (`./scripts/start.sh`) |

## Unit tests (`tests/unit/`)
- id: valid, zero/negative/text, too large
- name/surname: trimming, Turkish letters, digits/symbols rejected, max 50
- department: upper-casing, invalid formats
- e-mail: lower-casing, invalid formats, max length
- CLI: all fields parsed, `--key=value`, missing/unknown/duplicate options, update needs a field, list filter
- `run()`: help/version exit 0; invalid input exits 2 **without** contacting the database
- config: connection string escaping, password never printed

## Integration tests (`tests/integration/`)
- add + find, list sorting and department filter
- duplicate id / duplicate e-mail → conflict
- update only given fields; update missing → not found
- **rollback**: failed update changes nothing (name + conflicting e-mail); failed add leaves row count unchanged and the connection usable
- delete existing / missing
- schema `CHECK` constraint rejects invalid rows directly
- SQL injection string is stored as plain text, table survives

## CI
`.github/workflows/ci.yml` runs all of the above on every push and pull request.
