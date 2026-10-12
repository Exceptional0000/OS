#!/bin/sh
set -eu
python3 -c 'print("1 " * (1024*1024) + "0.001 " * (31*31))' |
    ./lab2 -t 4 1024 1024 31 4 -b &
pid=$!
case "$(uname)" in
    Darwin) flag=-M ;;
    Linux) flag=-T ;;
esac
while kill -0 "$pid" 2>/dev/null; do
    snapshot=$(ps "$flag" -p "$pid") || break
    if [ "$(printf '%s\n' "$snapshot" | wc -l)" -ge 5 ]; then
        printf '%s\n' "$snapshot"
        wait "$pid"
        exit 0
    fi
    sleep 0.1
done
wait "$pid"
echo "Не удалось зафиксировать четыре потока" >&2
exit 1
