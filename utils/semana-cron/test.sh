#!/bin/sh
set -eu

# 1. Verify binary runs cleanly and produces exact verified TSV output for seed=42
TSV_OUT="$(/usr/bin/semana-cron --seed=42 --format=tsv)"
echo "$TSV_OUT" | head -n 1 | grep -q '^# seed=42 verified=ok$'

ROW_COUNT="$(echo "$TSV_OUT" | grep -vc '^#')"
[ "$ROW_COUNT" -eq 20 ]

# 2. Verify exact parity on Monday first block for seed=42
/usr/bin/semana-cron --seed=42 --format=cron | grep -q '^13 4 \* \* 1'

# 3. Verify JSON output contains verified flag
/usr/bin/semana-cron --seed=42 --format=json | grep -q '"verified": true'

# 4. Verify entropy mode without explicit --seed
/usr/bin/semana-cron --format=tsv | head -n 1 | grep -q '^# seed=[0-9][0-9]* verified=ok$'

# 5. Verify crontab rotator script syntax
sh -n /usr/sbin/semana-cron-rotate
