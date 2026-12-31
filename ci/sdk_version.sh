#!/usr/bin/env bash
# The SDK version these examples are written against, for CI: VERSION=<v> and TAG=v<v> lines
# (append them to $GITHUB_ENV). A version given by hand (the VERSION variable, from
# workflow_dispatch) wins; otherwise it is the pin of python/requirements.txt, and every other
# place that names the version must agree with it (requirements.txt, csharp/Directory.Build.props,
# unity/Packages/manifest.json, web/package.json, rust/Cargo.toml): a pin bumped in one place only fails here.
set -euo pipefail
here="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
pin=$(sed -n 's/^depz-camera-sdk\[[^]]*\]==\([0-9][0-9a-z.]*\).*/\1/p' "$here/python/requirements.txt")
[ -n "$pin" ] || { echo "sdk_version: no depz-camera-sdk==<version> pin in python/requirements.txt" >&2; exit 1; }
bad=0
check() {  # check FILE TEXT: FILE must name TEXT
  grep -qF -- "$2" "$here/$1" || { echo "sdk_version: $1 does not name $2 (python/requirements.txt pins $pin)" >&2; bad=1; }
}
check requirements.txt "==$pin"
check csharp/Directory.Build.props ">$pin</DepzSdkVersion>"
check unity/Packages/manifest.json "com.depz.camera-sdk-$pin.tgz"
check web/package.json "\"@depz/camera-sdk-web\": \"$pin\""
check rust/Cargo.toml "depz-camera-sdk = \"=$pin\""
check rust/Cargo.toml "depz-camera-sdk-slam = \"=$pin\""
[ "$bad" = 0 ] || exit 1
v="${VERSION:-$pin}"
echo "VERSION=$v"
echo "TAG=v$v"
