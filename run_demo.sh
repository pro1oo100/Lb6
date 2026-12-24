#!/usr/bin/env bash
set -u
if [ ! -x ./delivery_app ]; then
    echo "Сначала собери проект: make"
    exit 1
fi

case "${1:-all}" in
    1) ./delivery_app --range 1 3 ;;
    2) ./delivery_app --range 4 7 ;;
    3) ./delivery_app --range 8 10 ;;
    4) ./delivery_app --crud ;;
    tables) psql -d delivery_db -c "\dt" -c "\d orders" ;;
    all)
        ./delivery_app --all
        echo ""
        ./delivery_app --crud
        ;;
    *) echo "Использование: $0 [1|2|3|4|tables|all]" ;;
esac
