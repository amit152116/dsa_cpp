#!/usr/bin/env bash
# Finds a program by name, builds only that one, and runs it. See usage below.
set -uo pipefail

usage() {
    cat <<'EOF'
Usage: ./r [options] [name] [program arguments]

  ./r kmp       build and run KMP; part of a name is enough
  ./r           choose from a list, the last program comes first

  -t   run the self-check instead (without a name: all self-checks)
  -w   build and run again after every change, stop with Ctrl-C
  -f   optimized build (Release), for timing
  -s   build with ASan and UBSan, to find memory bugs
  -h   show this help

Options go before the name. Everything after the name goes to the program.
EOF
}

die() {
    echo "r: $*" >&2
    exit 1
}

root=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd) || exit 1
build=$root/build
build_type=Debug
flags=()
check=false
watch=false

while getopts ":twfsh" option; do
    case $option in
        t) check=true ;;
        w) watch=true ;;
        f)
            build=$root/build/release
            build_type=Release
            flags=()
            ;;
        s)
            build=$root/build/asan
            build_type=Debug
            flags=("-DCMAKE_CXX_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer")
            ;;
        h)
            usage
            exit 0
            ;;
        *)
            usage >&2
            exit 2
            ;;
    esac
done
shift $((OPTIND - 1))

last_file=$root/build/.r_last
last=$(cat "$last_file" 2>/dev/null)

# Sets $name to one of the given names, chosen by the user
choose() {
    if ! [[ -t 0 && -t 2 ]]; then
        die "choose one of: $*"
    elif command -v fzf >/dev/null; then
        name=$(printf '%s\n' "$@" | fzf --height=40% --reverse --prompt='run> ') || exit 130
    else
        local PS3="Number: "
        select name in "$@"; do
            [[ -n $name ]] && break
        done
        [[ -n $name ]] || exit 130
    fi
}

# Sets $name to the program that matches $1: the exact name, else the start of
# a name, else any part of it. Ignores case.
find_program() {
    local query=${1,,} program
    local exact=() prefix=() part=()
    for program in "${programs[@]}"; do
        case ${program,,} in
            "$query") exact+=("$program") ;;
            "$query"*) prefix+=("$program") ;;
            *"$query"*) part+=("$program") ;;
        esac
    done
    local matches=("${exact[@]}")
    ((${#matches[@]})) || matches=("${prefix[@]}")
    ((${#matches[@]})) || matches=("${part[@]}")
    case ${#matches[@]} in
        0) die "no program matches '$1'" ;;
        1) name=${matches[0]} ;;
        *) choose "${matches[@]}" ;;
    esac
}

# Runs a command and shows its output only if it fails
quiet() {
    local output
    if ! output=$("$@" 2>&1); then
        printf '%s\n' "$output" >&2
        return 1
    fi
}

build_target() {
    local cached
    cached=$(sed -n 's/^CMAKE_BUILD_TYPE:[A-Z]*=//p' "$build/CMakeCache.txt" 2>/dev/null)
    if [[ ! -f $build/build.ninja && ! -f $build/Makefile ]]; then
        local generator=()
        if [[ ! -f $build/CMakeCache.txt ]] && command -v ninja >/dev/null; then
            generator=(-G Ninja)
        fi
        quiet cmake -S "$root" -B "$build" "${generator[@]}" \
            "-DCMAKE_BUILD_TYPE=$build_type" "${flags[@]}" || return 1
    elif [[ $cached != "$build_type" ]]; then
        quiet cmake -S "$root" -B "$build" "-DCMAKE_BUILD_TYPE=$build_type" || return 1
    fi

    [[ -t 2 ]] && printf 'Building %s...' "$1" >&2
    quiet cmake --build "$build" --target "$1" -j8
    local status=$?
    [[ -t 2 ]] && printf '\r\033[K' >&2
    return $status
}

build_and_run() {
    if $check && [[ -n $name ]] && ! find "$root/modules" -name "$name.cpp" \
        -exec grep -qE '^#include ["<]utils/check\.hpp' {} \; -print | grep -q .; then
        echo "r: $name has no self-check: it does not include utils/check.hpp" >&2
        return 1
    fi
    build_target "${name:-all}" || return 1
    if ! $check; then
        "$build/bin/$name" "$@"
    elif [[ -n $name ]]; then
        ctest --test-dir "$build" -R "^$name\$" --output-on-failure --no-tests=error
    else
        ctest --test-dir "$build" -j4 --output-on-failure
    fi
}

mapfile -t programs < <(find "$root/modules" -name '*.cpp' -printf '%f\n' | sed 's/\.cpp$//' | sort)

name=
if (($#)); then
    find_program "$1"
    shift
elif ! $check; then
    # Put the last program first, so that Enter selects it
    list=()
    for program in "${programs[@]}"; do
        if [[ $program == "$last" ]]; then
            list=("$program" "${list[@]}")
        else
            list+=("$program")
        fi
    done
    choose "${list[@]}"
fi

if [[ -n $name ]]; then
    mkdir -p "$root/build" && echo "$name" >"$last_file"
fi

if ! $watch; then
    build_and_run "$@"
    exit
fi

stamp=$(mktemp) || exit 1
trap 'rm -f "$stamp"' EXIT
trap 'exit 130' INT
while true; do
    touch "$stamp"
    [[ -t 1 ]] && clear
    build_and_run "$@"
    echo "--- exit code $?, waiting for changes (Ctrl-C stops)" >&2
    until [[ -n $(find "$root/modules" "$root/lib" -type f -newer "$stamp" -print -quit) ]]; do
        sleep 0.3
    done
done
