#!/bin/sh
set -eu

# shellcheck disable=SC1091
. /lib/functions.sh

CRONTAB="/etc/crontabs/root"
MARKER="semana-cron"
BIN="/usr/bin/semana-cron"
SEED_ARG=""
DO_RELOAD=1

for arg in "$@"; do
	case "$arg" in
	--crontab=*)
		CRONTAB="${arg#--crontab=}"
		;;
	--seed=*)
		SEED_ARG="$arg"
		;;
	--no-reload)
		DO_RELOAD=0
		;;
	*)
		echo "Uso: $0 [--crontab=<ruta>] [--seed=<uint32>] [--no-reload]" >&2
		exit 1
		;;
	esac
done

TMP_DIR="$(mktemp -d /tmp/semana-cron.XXXXXX)"
trap 'rm -rf "$TMP_DIR"' EXIT INT TERM

TMP_SCHEDULE="$TMP_DIR/shared.tsv"
TMP_BLOCK="$TMP_DIR/block.cron"
TMP_NEW="$TMP_DIR/crontab.new"

run_generator() {
	if [ -n "$SEED_ARG" ]; then
		"$BIN" "$SEED_ARG" --format=tsv
	else
		"$BIN" --format=tsv
	fi
}

run_generator >"$TMP_SCHEDULE"

ROTATE_CRON="$(uci -q get semana-cron.global.rotate_cron || echo '5 0 * * 0')"

emit_job() {
	local cfg="$1"
	local enabled mode cmd_start cmd_stop sched_file
	local min hour dom mon dow day seg event

	config_get_bool enabled "$cfg" enabled 0
	[ "$enabled" -eq 1 ] || return 0

	config_get mode "$cfg" mode shared
	config_get cmd_start "$cfg" cmd_start ""
	config_get cmd_stop "$cfg" cmd_stop ""

	if [ "$mode" = "independent" ]; then
		sched_file="$TMP_DIR/job.$cfg.tsv"
		"$BIN" --format=tsv >"$sched_file"
	else
		sched_file="$TMP_SCHEDULE"
	fi

	echo "# job: $cfg ($mode)"
	while IFS="$(printf '\t')" read -r min hour dom mon dow day seg event; do
		case "$min" in
		\#* | "")
			continue
			;;
		esac
		if [ "$event" = "start" ] && [ -n "$cmd_start" ]; then
			echo "$min $hour $dom $mon $dow $cmd_start"
		elif [ "$event" = "stop" ] && [ -n "$cmd_stop" ]; then
			echo "$min $hour $dom $mon $dow $cmd_stop"
		elif [ "$event" = "tick" ] && [ -n "$cmd_start" ]; then
			echo "$min $hour $dom $mon $dow $cmd_start"
		fi
	done <"$sched_file"
}

{
	echo "# BEGIN $MARKER"
	echo "$ROTATE_CRON /usr/sbin/semana-cron-rotate"
	config_load semana-cron
	config_foreach emit_job job
	echo "# END $MARKER"
} >"$TMP_BLOCK"

mkdir -p "$(dirname "$CRONTAB")"
touch "$CRONTAB"

awk -v b="# BEGIN $MARKER" -v e="# END $MARKER" '
	$0 == b { skip=1; next }
	$0 == e { skip=0; next }
	!skip { print }
' "$CRONTAB" >"$TMP_NEW"

cat "$TMP_BLOCK" >>"$TMP_NEW"
mv "$TMP_NEW" "$CRONTAB"
chmod 600 "$CRONTAB"

if [ "$DO_RELOAD" -eq 1 ] && [ -x /etc/init.d/cron ]; then
	/etc/init.d/cron reload
fi
