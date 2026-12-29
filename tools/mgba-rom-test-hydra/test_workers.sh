#!/usr/bin/env bash
# Run with bash test_workers.sh NEW_DIRECTORY. Keep the fixtures and logs there.
# Only the mock workers receive signals. No emulator, game ELF or cross tools needed.
set -eu
src=$(cd "$(dirname "$0")" && pwd)
mkdir -- "${1:?supply a new directory for the host tests}"
cd -- "$1"
unset MAKE_TERMOUT
mkdir -p tools/patchelf
printf 'stub' >input

# Hydra passes gTestRunnerI as the last patch value. Use it to select the
# requested outcome by worker index, independent of scheduler timing.
cat >tools/patchelf/patchelf <<'EOF'
#!/bin/sh
printf '%s\n' "$5" >"$1"
EOF
cat >worker <<'EOF'
#!/bin/sh
IFS= read -r index <"$4" || exit 99
case "$index" in
    '\x00') action=$FIRST ;;
    '\x01') action=$SECOND ;;
    *) exit 99 ;;
esac
case "$action" in
    pass) printf 'GBA Debug: :Nfixture\nGBA Debug: :PPASS\n' ;;
    TERM|KILL) kill -"$action" "$$" ;;
    *) exit "$action" ;;
esac
EOF
chmod +x tools/patchelf/patchelf worker

# Inject a single interruption before the real wait, or simulate a child
# already reaped elsewhere. Child helper waits are unaffected.
cat >inject.c <<'EOF'
#include <errno.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>
static pid_t parent;
static pid_t test_wait(pid_t pid, int *status, int options)
{
    static int calls;
    if (getpid() == parent && calls++ == 0)
    {
        if (getenv("WAIT_ERROR"))
        {
            if (waitpid(pid, status, options) != pid)
                abort();
            errno = ECHILD;
        }
        else
            errno = EINTR;
        return -1;
    }
    return waitpid(pid, status, options);
}
#define waitpid test_wait
#define main hydra_main
#include "main.c"
#undef main
int main(int argc, char **argv)
{
    parent = getpid();
    return hydra_main(argc, argv);
}
EOF
"${CC:-cc}" "$src/main.c" -lm -o hydra
"${CC:-cc}" -I"$src" inject.c -lm -o injected

failed=0
check() {
    local name=$1 expected=$2 first=$3 second=${4:-} message=${5:-}
    local jobs=1 status=0
    if [[ -n $second ]]; then jobs=2; fi
    MAKEFLAGS=-j$jobs FIRST=$first SECOND=$second "./$binary" ./worker true input >"$name.log" 2>&1 || status=$?
    echo "$name: status $status (expected $expected)"
    if [[ $status != "$expected" ]] || ! grep -Eq "$message" "$name.log"; then
        cat "$name.log"
        failed=1
    fi
}

binary=hydra
check success 0 pass '' 'fixture: PASS'
check empty 0 0 '' 'No tests found'
check nonzero 7 7
check term 2 TERM '' 'worker 0 .*signal 15$'
check kill 2 KILL '' 'worker 0 .*signal 9$'
check failure_first 7 7 pass 'fixture: PASS'
check failure_last 7 pass 7 'fixture: PASS'
check signal_first 2 TERM pass 'worker 0 .*signal 15$'
check signal_last 2 pass TERM 'worker 1 .*signal 15$'
check maximum 7 7 TERM 'worker 1 .*signal 15$'
binary=injected
unset WAIT_ERROR
check interrupted 0 pass '' 'fixture: PASS'
check interrupted_failure 7 7
export WAIT_ERROR=1
check missing 2 0 pass 'worker 0 .*waitpid failed'
check continue_reaping 7 0 7 'worker 0 .*waitpid failed'
exit "$failed"
