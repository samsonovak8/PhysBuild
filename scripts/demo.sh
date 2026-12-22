#!/usr/bin/env bash

set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
app="$(cd "${1:-$root/build}" && pwd)/physbuild"
data="$(mktemp -d)"
trap 'rm -rf "$data"' EXIT
cd "$root"

run() {
    local options=()
    while [[ "$1" != "--" ]]; do options+=("$1"); shift; done
    shift
    printf '%s\n' "$@" | "$app" --data "$data" "${options[@]}"
    echo
}

echo "Сценарий 1: студенты сдают работы по одному заданию"
run -- 1 "Student 1" lab1 samples/no_readme.zip \
       1 "Student 1" lab1 samples/good.zip \
       1 "Student 2" lab1 samples/no_build.zip \
       1 "Student 3" lab1 samples/empty.zip 0

echo "Сценарий 2: преподаватель смотрит сводку"
run -- 2 lab1 0

echo "Отказ: сервис анализа недоступен"
run --fail analyze -- 1 "Student 4" lab1 samples/solution.py 2 lab1 0

echo "После восстановления анализа непроверенная сдача видна в сводке"
run -- 2 lab1 0

echo "Отказ: сервис хранения недоступен"
run --fail store -- 1 "Student 4" lab1 samples/solution.py 2 lab1 0

echo "Ошибка ввода: файла нет"
run -- 1 "Student 1" lab1 samples/missing.zip 0
