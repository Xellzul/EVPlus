#!/bin/sh
# checks every project source with -D_FORTIFY_SOURCE=3 (syntax only). glibc then
# marks more functions (fread, ...) warn_unused_result, which COMMON_ERRORS (-Werror=unused-result) turns into errors.
# Needs compile_commands.json from the configure step. Usage: sh .github/fortify-check.sh build/linux
dir=${1:?usage: fortify-check.sh <build dir>}
db=$dir/compile_commands.json
[ -f "$db" ] || { echo "no $db"; exit 2; }
# the sources of the project only: the libraries are built inside the build directory
jq -r '.[] | . as $e | select(($e.file | startswith($e.directory)) | not)
       | "cd \($e.directory) && \($e.command | sub(" -o [^ ]+"; "") | sub(" -c "; " ")) -fsyntax-only -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=3"' "$db" > "$dir/fortify-commands.txt" || exit 2
[ -s "$dir/fortify-commands.txt" ] || { echo "no project sources in $db"; exit 2; }
# the build's -Werror options turn the findings into errors; the exit status decides
if tr '\n' '\0' < "$dir/fortify-commands.txt" | xargs -0 -n1 -P "$(nproc 2>/dev/null || echo 4)" sh -c 2> "$dir/fortify-errors.txt"; then
    echo "fortify check: ok ($(wc -l < "$dir/fortify-commands.txt") sources)"
else
    cat "$dir/fortify-errors.txt"
    echo "fortify check: FAILED (compiling with -D_FORTIFY_SOURCE=3 gives errors)"
    exit 1
fi
