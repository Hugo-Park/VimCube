#!/usr/bin/env sh
set -eu

OWNER="Hugo-Park"
REPO="VimCube"
BIN_NAME="vimcube"
INSTALL_DIR="${INSTALL_DIR:-$HOME/.local/bin}"

need_cmd() {
  if ! command -v "$1" >/dev/null 2>&1; then
    echo "Error: '$1' is required but not installed." >&2
    exit 1
  fi
}

need_cmd curl
need_cmd tar
need_cmd install

OS="$(uname -s | tr '[:upper:]' '[:lower:]')"
ARCH="$(uname -m)"

case "$OS" in
  darwin) OS_TAG="darwin" ;;
  linux)  OS_TAG="linux" ;;
  *)
    echo "Unsupported OS for install.sh: $OS" >&2
    exit 1
    ;;
esac

case "$ARCH" in
  arm64|aarch64) ARCH_TAG="arm64" ;;
  x86_64|amd64)  ARCH_TAG="amd64" ;;
  *)
    echo "Unsupported architecture: $ARCH" >&2
    exit 1
    ;;
esac

ARCHIVE="${BIN_NAME}-${OS_TAG}-${ARCH_TAG}.tar.gz"
BASE_URL="https://github.com/${OWNER}/${REPO}/releases/latest/download"
ARCHIVE_URL="${BASE_URL}/${ARCHIVE}"
CHECKSUMS_URL="${BASE_URL}/checksums.txt"

TMP_DIR="$(mktemp -d)"
trap 'rm -rf "$TMP_DIR"' EXIT

echo "Downloading ${ARCHIVE}..."
curl -fsSL "$ARCHIVE_URL" -o "$TMP_DIR/$ARCHIVE"

if curl -fsSL "$CHECKSUMS_URL" -o "$TMP_DIR/checksums.txt" 2>/dev/null; then
  EXPECTED="$(awk -v file="$ARCHIVE" '$2 == file || $2 == ("./" file) { print $1; exit }' "$TMP_DIR/checksums.txt")"
  if [ -n "$EXPECTED" ]; then
    if command -v sha256sum >/dev/null 2>&1; then
      ACTUAL="$(sha256sum "$TMP_DIR/$ARCHIVE" | awk '{print $1}')"
    elif command -v shasum >/dev/null 2>&1; then
      ACTUAL="$(shasum -a 256 "$TMP_DIR/$ARCHIVE" | awk '{print $1}')"
    else
      ACTUAL=""
    fi

    if [ -n "$ACTUAL" ]; then
      if [ "$ACTUAL" != "$EXPECTED" ]; then
        echo "Error: SHA-256 checksum mismatch for $ARCHIVE" >&2
        exit 1
      fi
      echo "Checksum verified."
    fi
  fi
fi

tar -xzf "$TMP_DIR/$ARCHIVE" -C "$TMP_DIR"

BIN_PATH=""
if [ -f "$TMP_DIR/$BIN_NAME" ]; then
  BIN_PATH="$TMP_DIR/$BIN_NAME"
else
  BIN_PATH="$(find "$TMP_DIR" -type f -name "$BIN_NAME" | head -n 1 || true)"
fi

if [ -z "$BIN_PATH" ]; then
  echo "Error: binary '$BIN_NAME' not found inside $ARCHIVE" >&2
  exit 1
fi

mkdir -p "$INSTALL_DIR"
install -m 0755 "$BIN_PATH" "$INSTALL_DIR/$BIN_NAME"

echo "Installed $BIN_NAME to $INSTALL_DIR/$BIN_NAME"

case ":$PATH:" in
  *":$INSTALL_DIR:"*) ;;
  *)
    echo "Note: '$INSTALL_DIR' is not in your PATH."
    echo "Add this to your shell profile (~/.zshrc or ~/.bashrc):"
    echo "  export PATH=\"$INSTALL_DIR:\$PATH\""
    ;;
esac
