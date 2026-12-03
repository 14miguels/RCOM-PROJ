#!/usr/bin/env bash
# RCOM Lab 1 - REPRODUCTION of the efficiency measurements of the report.
#
# Differences to tests/efficiency.sh (which is left untouched, as are its results):
#   * first runs a validation trial (no delay, no errors) and ABORTS unless the
#     received file is byte-identical to the original (cmp + SHA-256);
#   * writes to its own CSV (tests/results/efficiency_repro.csv), every row tagged
#     series=reproduction, with the parameters, the real file size D, the time T
#     and S = 8D/(C*T);
#   * keeps the Tx/Rx output of every run in tests/results/repro_logs/<run_id>/.
#
# Same method as efficiency.sh: OFFICIAL virtual cable (bin/cable + socat), commands
# fed through a FIFO ("baud", "ber", "prop"), one driver binary per block size
# (-DAPP_CHUNK_SIZE = file bytes per DATA packet).
#
# T = "Elapsed time" printed by the Tx link layer (src/link_layer.c: printStats):
#     starts in linkStart() (llOpenTx, before the SET) and ends in llCloseTx()
#     after the last UA is written. It therefore includes SET/UA, START, DATA, END
#     and DISC/DISC/UA, and excludes process start-up and the Rx wait.
# tx_wall_s is an independent wall-clock check of the whole Tx process.
# prop_us is PER DIRECTION (cable.c has one delay line for Tx->Rx and one for Rx->Tx);
# prop_actual_us is that value rounded to a whole number of byte times, as cable.c does.
#
#   ./tests/benchmark_repro.sh [file]                       (from anywhere; default penguin.gif)
#   CHUNKS="100 250 500 997" BERS="0 0.00001" PROPS="0 50000" BAUD=9600 REPS=1 \
#   OUT=tests/results/efficiency_repro.csv ./tests/benchmark_repro.sh
#
# ~15-25 s per run at 9600 baud: the default grid (16 runs + validation) takes ~7 min.

cd "$(dirname "$0")/.." || exit 1
ROOT=$PWD
FILE=${1:-$ROOT/penguin.gif}
CHUNKS=${CHUNKS:-"100 250 500 997"}
BERS=${BERS:-"0 0.00001"}
PROPS=${PROPS:-"0 50000"}   # microseconds, per direction
BAUD=${BAUD:-9600}
REPS=${REPS:-1}
RETX=${RETX:-3}
TIMEOUT=${TIMEOUT:-4}
OUT=${OUT:-tests/results/efficiency_repro.csv}
SERIES=reproduction

[ -f "$FILE" ] || { echo "file not found: $FILE"; exit 1; }
which socat >/dev/null || { echo "socat not found"; exit 1; }
if [ -e /tmp/ttyS10 ] || [ -e /tmp/ttyS11 ]; then
    echo "/tmp/ttyS10 or /tmp/ttyS11 already exists: another cable is running? Stop it first."; exit 1
fi
[ -x bin/cable ] || make -B cable >/dev/null || exit 1

sha() { if command -v sha256sum >/dev/null; then sha256sum "$1"; else shasum -a 256 "$1"; fi | cut -d' ' -f1; }
now() { perl -MTime::HiRes=time -e 'printf "%.3f", time'; }

W=$(mktemp -d "${TMPDIR:-/tmp}/rcom-repro.XXXXXX") || exit 1
mkdir -p tests/results tests/build "$(dirname "$OUT")"
cleanup() {
    pkill -P $$ 2>/dev/null
    pkill -f "socat -dd PTY,link=/tmp/ttyS1[01]" 2>/dev/null
    pkill -f "bin/cable" 2>/dev/null
    rm -rf "${W:?}"
}
trap cleanup EXIT

mkfifo "$W/cmd"
( tail -f "$W/cmd" | ./bin/cable > "$W/cable.log" 2>&1 ) &
sleep 4
[ -e /tmp/ttyS10 ] && [ -e /tmp/ttyS11 ] || { echo "cable did not create /tmp/ttyS10 /tmp/ttyS11"; exit 1; }
cable() { echo "$*" > "$W/cmd"; sleep 1; }
cable "baud $BAUD"

D=$(wc -c < "$FILE" | tr -d ' ')
FILE_SHA=$(sha "$FILE")
COMMIT=$(git rev-parse --short HEAD 2>/dev/null)$(git diff --quiet HEAD 2>/dev/null || echo "-dirty")
STAMP=$(date -u +%Y%m%dT%H%M%SZ)
LOGDIR=tests/results/repro_logs/$STAMP
mkdir -p "$LOGDIR"

[ -s "$OUT" ] || echo "series,kind,run_id,timestamp_utc,git_commit,rep,file,file_bytes_D,baud_C,chunk_bytes,frame_payload_bytes,ber,prop_us_per_direction,prop_actual_us,tx_elapsed_s_T,tx_wall_s,rx_elapsed_s,S_8D_over_CT,S_link_reported_by_tx,iframes_sent,retransmissions,timeouts,rej_received,cmp_identical,sha256_identical" > "$OUT"

# run_one <kind> <rep> <chunk> <ber> <prop_us>   -> sets RUN_OK (yes/no)
run_one() {
    local kind=$1 rep=$2 chunk=$3 ber=$4 prop=$5
    local id="${kind}_c${chunk}_ber${ber}_prop${prop}_r${rep}"
    local drv=tests/build/driver_chunk$chunk
    local dir="$LOGDIR/$id"; mkdir -p "$dir"
    cable "ber $ber"
    cable "prop $prop"
    rm -f "$W/rx.out"
    "$drv" /tmp/ttyS11 "$BAUD" rx "$W/rx.out" "$RETX" "$TIMEOUT" > "$dir/rx.log" 2>&1 &
    local rx=$!
    sleep 1
    local t0 t1; t0=$(now)
    "$drv" /tmp/ttyS10 "$BAUD" tx "$FILE" "$RETX" "$TIMEOUT" > "$dir/tx.log" 2>&1
    t1=$(now)
    wait $rx
    local cmpok=no shaok=no
    cmp -s "$FILE" "$W/rx.out" && cmpok=yes
    [ -f "$W/rx.out" ] && [ "$(sha "$W/rx.out")" = "$FILE_SHA" ] && shaok=yes
    RUN_OK=no; [ $cmpok = yes ] && [ $shaok = yes ] && RUN_OK=yes
    st() { grep -E "$2" "$dir/$1.log" | head -1 | sed -E 's/.*: *([0-9.]+).*/\1/'; }
    local T sent rt to rej s rxT wall S act
    T=$(st tx "Elapsed time"); sent=$(st tx "I frames sent"); rt=$(st tx "retransmissions")
    to=$(st tx "^Timeouts"); rej=$(st tx "REJ received"); s=$(st tx "Efficiency S"); rxT=$(st rx "Elapsed time")
    wall=$(awk -v a="$t0" -v b="$t1" 'BEGIN{printf "%.3f", b-a}')
    S=$(awk -v d="$D" -v t="${T:-0}" -v c="$BAUD" 'BEGIN{ if (t>0) printf "%.4f", 8*d/(c*t) }')
    # actual propagation delay as cable.c computes it (byte time = 1e10/baud ns, rounded to whole bytes)
    act=$(awk -v p="$prop" -v c="$BAUD" 'BEGIN{ bt=int(1.0e10/c); n=int(p*1000/bt); if ((p*1000)%bt > bt/2) n++; printf "%d", n*bt/1000 }')
    echo "$SERIES,$kind,$id,$(date -u +%FT%TZ),$COMMIT,$rep,$(basename "$FILE"),$D,$BAUD,$chunk,$((chunk+3)),$ber,$prop,$act,$T,$wall,$rxT,$S,$s,$sent,$rt,$to,$rej,$cmpok,$shaok" | tee -a "$OUT"
}

build() {
    gcc -Wall -Wextra -Wno-strict-prototypes -DAPP_CHUNK_SIZE=$1 -o "tests/build/driver_chunk$1" \
        tests/driver.c src/application_layer.c src/link_layer.c src/serial_port.c || exit 1
}

echo "== validation trial: baud=$BAUD, BER=0, prop=0, chunk=997 ==" >&2
build 997
run_one validation 0 997 0 0
if [ "$RUN_OK" != yes ]; then
    echo "VALIDATION FAILED: received file differs from the original (see $LOGDIR). Aborting." >&2
    exit 1
fi
echo "== validation OK (cmp and SHA-256 identical); starting the grid ==" >&2

for chunk in $CHUNKS; do
    build "$chunk"
    for ber in $BERS; do
        for prop in $PROPS; do
            for rep in $(seq 1 "$REPS"); do
                run_one grid "$rep" "$chunk" "$ber" "$prop"
            done
        done
    done
done
echo "== done: $OUT (logs in $LOGDIR) ==" >&2
