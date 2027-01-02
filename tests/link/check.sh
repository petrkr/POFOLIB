#!/bin/sh
# Helper for the Makefile checks. Usage: check.sh CMD args...
# Env: BCC LD86 NM86 INC LDLIBDIR.
export LC_ALL=C
CC=${BCC:-bcc}
LD=${LD86:-ld86}
NM=${NM86:-nm86}
LIBDIR=${LDLIBDIR:-/usr/lib/bcc}

die() { echo "FAIL: $*" >&2; exit 1; }

# warn OUTDIR FLAGS FILE...: every file must compile with empty stderr.
cmd_warn() {
    out=$1; fl=$2; shift 2
    mkdir -p "$out"
    bad=0
    for f in "$@"; do
        $CC $fl -I"$INC" -c -o "$out/w.o" "$f" 2> "$out/w.err" || bad=1
        if [ -s "$out/w.err" ]; then
            echo "FAIL: output compiling $f ($fl):" >&2
            cat "$out/w.err" >&2
            bad=1
        fi
    done
    [ $bad = 0 ] || exit 1
}

# link OUTDIR FLAGS OBJ LIB OUT: link like bcc would, stderr must be empty.
cmd_link() {
    $CC $2 -o "$5" "$3" "$4" 2> "$5.err" || { cat "$5.err" >&2; die "link $5"; }
    if [ -s "$5.err" ]; then cat "$5.err" >&2; die "link output $5"; fi
}

# headers TMPDIR: each header alone, and included twice.
cmd_headers() {
    mkdir -p "$1"
    n=0
    for h in "$INC"/*.h; do
        b=$(basename "$h")
        printf '#include "%s"\nint hdr_dummy;\n' "$b" > "$1/h1.c"
        printf '#include "%s"\n#include "%s"\nint hdr_dummy;\n' "$b" "$b" > "$1/h2.c"
        for fl in "-0 -Md" "-0 -Md -O -C-c -C-f"; do
            for c in h1 h2; do
                $CC $fl -I"$INC" -c -o "$1/h.o" "$1/$c.c" 2> "$1/h.err" || \
                    { cat "$1/h.err" >&2; die "header $b ($c, $fl)"; }
                [ ! -s "$1/h.err" ] || { cat "$1/h.err" >&2; die "header $b output ($c)"; }
            done
        done
        n=$((n + 1))
    done
    echo "headers: $n OK"
}

# docs INCDIR: every function declared in a header has a comment right
# above it: the nearest preceding line (#define lines skipped) ends with
# "*/" or is itself a documented declaration (contiguous group). A blank
# line ends the group.
cmd_docs() {
    bad=$(for h in "$1"/*.h; do
        awk -v f="$(basename "$h")" '
            /^[ \t]*$/ { ok = 0; next }
            /^#/ { if ($0 ~ /\*\/[ \t]*$/) ok = 1; next }
            /\*\/[ \t]*$/ { ok = 1; next }
            /^[A-Za-z_].*[A-Za-z0-9_]\(\);/ { if (!ok) print f ":" NR ": " $0; next }
            { ok = 0 }' "$h"
    done)
    [ -z "$bad" ] || { echo "$bad" >&2; die "declarations without a doc comment"; }
    n=$(cat "$1"/*.h | grep -c '^[A-Za-z_].*[A-Za-z0-9_]();')
    echo "docs: $n declarations documented OK"
}

objs() { find "$1" -mindepth 2 -maxdepth 2 -name "*.o" | sort; }

# globals OBJ: "type name" of every defined global symbol.
globals() {
    $NM "$1" | awk '{ if (NF == 3) { t = $2; n = $3 } else { t = $1; n = $2 }
        if (t ~ /^[A-TV-Z]$/) print t, n }'
}

# structure OBJDIR
cmd_structure() {
    n=0
    : > "$1/names.tmp"
    for o in $(objs "$1"); do
        b=$(basename "$o" .o)
        g=$(globals "$o")
        case $b in
        *__*)
            echo "$g" | grep -q " _$b\$" || die "$o does not export _$b"
            bad=$(echo "$g" | awk '$1 == "T" && $2 !~ /__/')
            [ -z "$bad" ] || die "$o: internal object exports public code: $bad"
            bad=$(echo "$g" | awk '$1 !~ /^[TDBC]$/')
            [ -z "$bad" ] || die "$o: unexpected exports: $bad"
            ;;
        *)
            # Internal register entries ("__" in the name) may share the object.
            pub=$(echo "$g" | awk '$2 !~ /__/')
            case $pub in
            "T _$b"|"D _$b") ;;
            *) die "$o exports [$pub], expected only: T _$b or D _$b (plus __ internals)" ;;
            esac
            ;;
        esac
        echo "$b.o" | cut -c1-14 >> "$1/names.tmp"
        n=$((n + 1))
    done
    d=$(sort "$1/names.tmp" | uniq -d)
    [ -z "$d" ] || die "member names not unique at 14 chars: $d"
    echo "structure: $n objects OK"
}

# depgen OBJDIR: "module/name.o: imported symbols" sorted.
depgen() {
    for o in $(objs "$1"); do
        rel=${o#"$1"/}
        printf '%s:' "$rel"
        $NM "$o" | awk 'NF == 2 && $1 == "U" { sub(/^_/, "", $2); print $2 }' \
            | sort -u | tr '\n' ' ' | sed 's/ $//' | sed 's/^\(.\)/ \1/'
        echo
    done
}

# deps DEPSFILE OBJDIR...: committed list must match every instance.
cmd_deps() {
    f=$1; shift
    for d in "$@"; do
        depgen "$d" > "$d/deps.new"
        diff -u "$f" "$d/deps.new" > "$d/deps.diff" || \
            { cat "$d/deps.diff" >&2; die "deps.txt differs from $d (make deps-update)"; }
    done
    echo "deps: $# instances match $(wc -l < "$f") objects OK"
}

# deps_update DEPSFILE OBJDIR
cmd_deps_update() { depgen "$2" > "$1"; echo "wrote $1"; }

# gran DEPSFILE FLAGS OBJDIR...: each public function links exactly its
# member plus the transitive closure of deps.txt.
cmd_gran() {
    deps=$1; fl=$2; shift 2
    total=0
    for d in "$@"; do
        g=$d-g; mkdir -p "$g"
        : > "$g/syms"; : > "$g/funcs"; : > "$g/libmods"
        for o in $(objs "$d"); do
            b=$(basename "$o" .o)
            echo "$b" >> "$g/libmods"
            globals "$o" | awk -v m="$b" '{ s = $2; sub(/^_/, "", s); print s, m }' >> "$g/syms"
            globals "$o" | awk -v m="$b" '$1 == "T" && $2 !~ /__/ { s = $2; sub(/^_/, "", s); print s, m }' >> "$g/funcs"
        done
        awk 'FILENAME == ARGV[1] { sym2mod[$1] = $2; next }
             FILENAME == ARGV[2] { m = $1; sub(/:$/, "", m); sub(/^.*\//, "", m); sub(/\.o$/, "", m)
                 s = ""; for (i = 2; i <= NF; i++) if ($i in sym2mod) s = s " " sym2mod[$i]
                 deps[m] = s; next }
             { delete seen; n = 1; q[1] = $2; seen[$2] = 1
               for (i = 1; i <= n; i++) { k = split(deps[q[i]], a, " ")
                   for (j = 1; j <= k; j++) if (!(a[j] in seen)) { seen[a[j]] = 1; q[++n] = a[j] } }
               printf "%s", $1; for (m in seen) printf " %s", m; printf "\n" }' \
            "$g/syms" "$deps" "$g/funcs" > "$g/expect"
        while read -r fn mods; do
            printf 'int main()\n{\n    extern int %s();\n    %s();\n    return 0;\n}\n' "$fn" "$fn" > "$g/p.c"
            $CC $fl -I"$INC" -c -o "$g/p.o" "$g/p.c" 2> "$g/p.err" || { cat "$g/p.err" >&2; die "compile $fn"; }
            $LD -M -o "$g/p.bin" -d -T100 -i -L"$LIBDIR" -0 -C0 "$g/p.o" "$d/libpofo.a" -ldos \
                > "$g/p.map" 2>&1 || { cat "$g/p.map" >&2; die "link $fn ($d)"; }
            awk 'NR == FNR { lib[$1] = 1; next } $1 in lib { print $1 }' "$g/libmods" "$g/p.map" \
                | sort -u > "$g/got"
            echo $mods | tr ' ' '\n' | sort -u > "$g/want"
            diff "$g/want" "$g/got" > "$g/diff" || \
                { echo "--- want/got for $fn ($d)" >&2; cat "$g/diff" >&2; die "granularity $fn ($d)"; }
            total=$((total + 1))
        done < "$g/expect"
    done
    echo "granularity: $total links OK"
}

c=$1; shift
"cmd_$c" "$@"
