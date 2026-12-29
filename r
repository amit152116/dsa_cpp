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
  -n   create a module: ./r -n Graph/MyAlgorithm
       An empty planned module gets the layout too: ./r -n KMP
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
create=false

while getopts ":twfsnh" option; do
    case $option in
        t) check=true ;;
        w) watch=true ;;
        n) create=true ;;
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
    if $check && [[ -n $name ]] && ! find "$root/modules" "$root/tests" -name "$name.cpp" \
        -exec grep -qE '^#include ["<]utils/check\.hpp' {} \; -print | grep -q .; then
        echo "r: $name has no self-check: it does not include utils/check.hpp" >&2
        return 1
    fi
    build_target "${name:-all}" || return 1
    if ! $check; then
        "$build/bin/$name" "$@"
    elif [[ -n $name ]]; then
        ctest --test-dir "$build" -R "^$name(\.|\$)" --output-on-failure --no-tests=error
    else
        ctest --test-dir "$build" -j4 --output-on-failure
    fi
}

# Prints the layout that every module has
template() {
    cat <<'EOF'
// TODO: what it does.
// Idea: TODO
// Time: O(TODO), space: O(TODO)

#include "utils/check.hpp"
#include "utils/logger.hpp"

#include <bits/stdc++.h>
using namespace std;

// TODO: the algorithm. Returns the result and prints nothing.
auto solve(const vector<int>& /*arr*/) -> int { return 0; }

void self_check() {
    // TODO: compare with a brute-force version on random inputs
    check_equal(solve({1, 2, 3}), 6, "TODO: replace this example");
}

void demo() { print(solve({1, 2, 3})); }

auto main(int argc, char* argv[]) -> int {
    return run_module(argc, argv, demo, self_check);
}
EOF
}

# True if the file contains nothing but an empty main()
is_empty_module() {
    local code
    code=$(grep -vE '^[[:space:]]*(#include.*|using namespace std;)?[[:space:]]*$' "$1")
    [[ $code =~ ^auto\ main\([^\)]*\)\ -\>\ int\ \{[[:space:]]*(return\ 0\;)?[[:space:]]*\}$ ]]
}

# Creates the module $1, given as Topic/Name. Fills an empty one instead if
# there is one with this name.
create_module() {
    local path=${1%.cpp}
    path=${path#modules/}
    local new_name=${path##*/} topic='' existing file part match
    [[ $path == */* ]] && topic=${path%/*}

    [[ $new_name =~ ^[A-Z][A-Za-z0-9]*$ ]] ||
        die "the name must be PascalCase, letters and digits only: '$new_name'"

    existing=$(find "$root/modules" -iname "$new_name.cpp" -print -quit)
    if [[ -n $existing ]]; then
        is_empty_module "$existing" || die "${existing#"$root"/} already exists"
        file=$existing
    else
        [[ -n $topic ]] || die "add the topic, for example: ./r -n Graph/$new_name"
        [[ $topic =~ ^[A-Za-z0-9]+(/[A-Za-z0-9]+)*$ ]] ||
            die "the topic must contain letters and digits only: '$topic'"
        # Use existing folders even if upper and lower case differ
        file=$root/modules
        while IFS= read -r part; do
            match=$(find "$file" -maxdepth 1 -type d -iname "$part" -print -quit 2>/dev/null)
            file=${match:-$file/$part}
        done <<<"${topic//\//$'\n'}"
        mkdir -p "$file" || exit 1
        file=$file/$new_name.cpp
    fi

    template >"$file" || exit 1
    new_name=$(basename "$file" .cpp)
    mkdir -p "$root/build" && echo "$new_name" >"$last_file"
    echo "Created ${file#"$root"/}"
    echo "Run its check on every save: ./r -wt $new_name"
}

if $create; then
    (($# == 1)) || die "usage: ./r -n Topic/Name"
    create_module "$1"
    exit
fi

# The library tests are only offered with -t
folders=("$root/modules")
$check && folders+=("$root/tests")
mapfile -t programs < <(find "${folders[@]}" -name '*.cpp' -not -path '*/compile_errors/*' -printf '%f\n' | sed 's/\.cpp$//' | sort)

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
    until [[ -n $(find "$root/modules" "$root/lib" "$root/tests" -type f -newer "$stamp" -print -quit) ]]; do
        sleep 0.3
    done
done
