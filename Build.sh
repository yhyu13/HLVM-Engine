#!/bin/bash
# Root build script — delegates to Engine/Source/{Runtime,Common}/Build.sh

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
Module="Runtime"

# Check explicit --Module= flag
for arg in "$@"; do
    if [[ $arg == --Module=* ]]; then
        Module=${arg#*=}
    fi
done

# Auto-detect Common targets by name
for arg in "$@"; do
    if [[ $arg == --Target=* ]]; then
        Target=${arg#*=}
        case "$Target" in
            Test3rdParty|TestCVar|TestException|TestFileSystem|TestLogger|TestLuajit|TestMallocator|TestMiMalloc|TestMiMallocator2|TestParallel|TestSerialization|TestSol2|TestString|TestTaskFlow|TestUtility)
                Module="Common"
                ;;
        esac
    fi
done

echo_color() {
    local color_code=$1
    local message=$2
    echo -e "\e[${color_code}m${message}\e[0m"
}

# P0-03: validate the module name so a misspelling fails fast with a clear
# message instead of a confusing "no such file" from the delegation line below.
case "$Module" in
    Runtime|Common) ;;
    *)
        echo_color 31 "ERROR: unknown --Module='$Module' (expected Runtime or Common)"
        exit 1
        ;;
esac

# P0-106: validate --Target against the module's known targets (Test/*.cpp
# basenames + the module library itself). Without this, a misspelled target
# produced a silent green no-op (see P0-113 for the sub-script side).
if [ -n "${Target}" ]; then
    KnownTargets=("${Module}")
    while IFS= read -r cpp; do
        [ -n "$cpp" ] && KnownTargets+=("$(basename "$cpp" .cpp)")
    done < <(ls "${SCRIPT_DIR}/Engine/Source/${Module}/Test/"*.cpp 2>/dev/null)
    Found=0
    for Known in "${KnownTargets[@]}"; do
        if [ "$Known" = "$Target" ]; then
            Found=1
            break
        fi
    done
    if [ "$Found" -eq 0 ]; then
        echo_color 31 "ERROR: unknown --Target='${Target}' for module ${Module}. Known targets: ${KnownTargets[*]}"
        exit 1
    fi
fi

echo_color 34 "Delegating to ${Module} build..."
"${SCRIPT_DIR}/Engine/Source/${Module}/Build.sh" "$@"
