#!/usr/bin/env bash
# Скачивает SDL2 и SDL2_ttf и раскладывает их в структуру Android-проекта.
# Запускается автоматически из GitHub Actions, можно запускать и локально.
set -euo pipefail

SDL_VERSION="${SDL_VERSION:-2.30.9}"
SDL_TTF_VERSION="${SDL_TTF_VERSION:-2.22.0}"

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
JNI="$ROOT/app/src/main/jni"
JAVA="$ROOT/app/src/main/java/org/libsdl/app"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

echo ">> SDL2 $SDL_VERSION"
curl -fsSL --retry 3 -o "$TMP/sdl.tgz" \
  "https://github.com/libsdl-org/SDL/releases/download/release-${SDL_VERSION}/SDL2-${SDL_VERSION}.tar.gz"
rm -rf "$JNI/SDL" && mkdir -p "$JNI/SDL"
tar -xzf "$TMP/sdl.tgz" --strip-components=1 -C "$JNI/SDL"

echo ">> SDL2_ttf $SDL_TTF_VERSION"
curl -fsSL --retry 3 -o "$TMP/ttf.tgz" \
  "https://github.com/libsdl-org/SDL_ttf/releases/download/release-${SDL_TTF_VERSION}/SDL2_ttf-${SDL_TTF_VERSION}.tar.gz"
rm -rf "$JNI/SDL2_ttf" && mkdir -p "$JNI/SDL2_ttf"
tar -xzf "$TMP/ttf.tgz" --strip-components=1 -C "$JNI/SDL2_ttf"

# freetype/harfbuzz нужны SDL2_ttf; в релизном архиве они обычно уже есть, иначе докачиваем
if [ ! -d "$JNI/SDL2_ttf/external/freetype/src" ] && [ -f "$JNI/SDL2_ttf/external/download.sh" ]; then
  echo ">> докачиваю freetype/harfbuzz"
  (cd "$JNI/SDL2_ttf/external" && bash ./download.sh)
fi

echo ">> Java-часть SDL (SDLActivity и др.)"
rm -rf "$JAVA" && mkdir -p "$JAVA"
cp "$JNI/SDL/android-project/app/src/main/java/org/libsdl/app/"*.java "$JAVA/"

echo ">> готово"
