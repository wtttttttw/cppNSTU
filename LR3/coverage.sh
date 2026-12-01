#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"

# Определяем, какой фреймворк тестировать
case "${1:-all}" in
    all) frameworks=(boost google catch) ;;
    boost|google|catch) frameworks=("$1") ;;
    *) echo 'Использование: bash coverage.sh [all|boost|google|catch]'; exit 1 ;;
esac

# Список исходников (без main.cpp и benchmark.cpp — они не тестируются)
sources=(array.cpp linkedList.cpp doublyList.cpp stack.cpp Queue.cpp Rbtree.cpp Chaintable.cpp Cuckootable.cpp)

# Проверяем наличие gcovr
python3 -m gcovr --version >/dev/null 2>&1 || {
    echo "Ошибка: gcovr не установлен. Установите: pip3 install gcovr --break-system-packages"
    exit 1
}

for name in "${frameworks[@]}"; do
    folder="build/$name"
    mkdir -p "$folder"
    rm -f "$folder"/*.gcda "$folder"/*.gcno "$folder"/*.o
    
    objects=()
    
    echo "=== Компиляция исходников с --coverage ($name) ==="
    for source in "${sources[@]}"; do
        object="$folder/${source%.cpp}.o"
        g++ -std=c++17 -O0 -g --coverage -Wall -Wextra -Wpedantic -I. -c "$source" -o "$object"
        objects+=("$object")
    done
    
    # Определяем библиотеки для линковки
    libs=(-pthread)
    if [ "$name" = "google" ]; then
        libs+=(-lgtest_main -lgtest)
    fi
    if [ "$name" = "catch" ] && printf '#include <catch2/catch_all.hpp>\n' | g++ -x c++ -E - >/dev/null 2>&1; then
        libs+=(-lCatch2Main -lCatch2)
    fi
    
    echo "=== Компиляция тестов ($name) ==="
    g++ -std=c++17 -I. -O0 -g -Wall -Wextra -Wpedantic -c "tests/tests_$name.cpp" -o "$folder/tests.o"
    
    echo "=== Линковка ($name) ==="
    g++ --coverage "$folder/tests.o" "${objects[@]}" "${libs[@]}" -o "$folder/test_$name"
    
    echo "=== Запуск тестов ($name) ==="
    "$folder/test_$name" 2>&1 | tee "$folder/tests.txt"
    
    echo "=== Генерация HTML-отчёта ($name) ==="
    python3 -m gcovr --root . "$folder" \
        --filter '^[^/]+\.(cpp|h)$' \
        --exclude 'main\.cpp' \
        --exclude 'benchmark\.cpp' \
        --html-details "$folder/coverage.html" \
        --txt "$folder/coverage.txt" \
        --json-summary "$folder/summary.json" \
        --print-summary \
        --fail-under-line 85
    
    echo ""
    echo "========================================="
    echo "Отчёт готов: $folder/coverage.html"
    echo "Откройте в браузере: xdg-open $folder/coverage.html"
    echo "========================================="
    echo ""
done
