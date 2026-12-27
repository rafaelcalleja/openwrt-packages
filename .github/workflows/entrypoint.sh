#!/bin/sh

# not enabling `errtrace` and `pipefail` since those are bash specific
set -o errexit # failing commands causes script to fail
set -o nounset # undefined variables causes script to fail

mkdir -p /var/lock/

[ -n "${CI_HELPER:=''}" ] || CI_HELPER="/ci/.github/workflows/ci_helpers.sh"

run_pkg_test() {
	PKG_NAME="$1"
	PKG_VERSION="$2"
	PKG_SOURCE="$3"

	export PKG_NAME PKG_VERSION CI_HELPER

	TEST_SCRIPT=$(find /ci/ -name "$PKG_SOURCE" -type d | head -n 1)/test.sh

	if [ -f "$TEST_SCRIPT" ]; then
		echo "Use package specific test.sh"
		if sh "$TEST_SCRIPT" "$PKG_NAME" "$PKG_VERSION"; then
			echo "Test successful"
		else
			echo "Test failed"
			exit 1
		fi
	else
		echo "No test.sh script available"
	fi
}

if command -v opkg >/dev/null 2>&1; then
	opkg update || true

	for PKG in /ci/*.ipk; do
		[ -f "$PKG" ] || continue
		tar -xzOf "$PKG" ./control.tar.gz | tar xzf - ./control
		PKG_NAME=$(sed -ne 's#^Package: \(.*\)$#\1#p' ./control)
		PKG_VERSION=$(sed -ne 's#^Version: \(.*\)-[0-9]*$#\1#p' ./control)
		PKG_SOURCE=$(sed -ne 's#^Source: .*/\(.*\)$#\1#p' ./control)

		echo "Testing package $PKG_NAME in version $PKG_VERSION from $PKG_SOURCE"

		opkg install "$PKG"
		run_pkg_test "$PKG_NAME" "$PKG_VERSION" "$PKG_SOURCE"
		opkg remove "$PKG_NAME" --force-removal-of-dependent-packages --force-remove
	done
elif command -v apk >/dev/null 2>&1; then
	for PKG in /ci/*.apk; do
		[ -f "$PKG" ] || continue
		BASE=$(basename "$PKG" .apk)
		PKG_NAME=$(echo "$BASE" | sed -e 's#-[0-9].*$##')
		PKG_VERSION=$(echo "$BASE" | sed -e "s#^${PKG_NAME}-##" -e 's#-r[0-9]*$##')
		PKG_SOURCE="$PKG_NAME"

		echo "Testing apk package $PKG_NAME in version $PKG_VERSION from $PKG_SOURCE"

		apk add --no-network --allow-untrusted "$PKG"
		run_pkg_test "$PKG_NAME" "$PKG_VERSION" "$PKG_SOURCE"
		apk del --no-network "$PKG_NAME"
	done
else
	echo "Neither opkg nor apk found in container"
	exit 1
fi
