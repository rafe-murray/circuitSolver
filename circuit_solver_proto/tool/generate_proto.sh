#!/usr/bin/env bash
# Regenerates Dart protobuf classes from the canonical proto source at
# proto/circuitsolver/v2alpha1/circuit_graph_message.proto.
#
# Prerequisites:
#   - protoc installed (https://grpc.io/docs/protoc-installation/)
#   - Run `dart pub get` in this directory first. The protoc_plugin version
#     pinned in pubspec.lock is used to generate the classes.
#
# Usage (run from the circuit_solver_proto directory):
#   tool/generate_proto.sh

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PACKAGE_DIR="$(dirname "$SCRIPT_DIR")"
PROTO_DIR="$PACKAGE_DIR/../proto"
OUT_DIR="$PACKAGE_DIR/lib/src"

# protoc needs a single executable for the plugin, so wrap `dart run` to use
# the protoc_plugin dev dependency from this package
PLUGIN="$(mktemp)"
trap 'rm -f "$PLUGIN"' EXIT
cat >"$PLUGIN" <<PLUGIN_EOF
#!/usr/bin/env bash
cd "$PACKAGE_DIR" && exec dart run protoc_plugin:protoc_plugin
PLUGIN_EOF
chmod +x "$PLUGIN"

echo "Removing previously generated files..."
rm -rf "$OUT_DIR"

echo "Generating Dart protobuf classes..."
mkdir -p "$OUT_DIR"
protoc \
	--plugin=protoc-gen-dart="$PLUGIN" \
	--dart_out="$OUT_DIR" \
	--proto_path="$PROTO_DIR" \
	"$PROTO_DIR/circuitsolver/v2alpha1/circuit_graph_message.proto"

echo "Formatting generated files..."
dart format "$OUT_DIR"

echo "Done. Generated files in $OUT_DIR/circuitsolver/v2alpha1/"
