#!/bin/bash
# Headless demo for depth_clustering (replication helper).
# 1) runs the upstream gtest suite (ctest)
# 2) fetches Frank Moosmann's Velodyne SLAM "scenario1" (HDL-64 depth PNGs, ~150 MB)
#    into /data unless already present (mount a host dir at /data to cache it)
# 3) runs the headless benchmark (same pipeline/params as show_objects_moosmann)
#    and prints per-scan segmentation time and number of segments.
# Env: MAX_SCANS (default 0 = all), ANGLE (default 10 deg), KITTI_DIR (optional
#      folder with KITTI velodyne *.bin to also benchmark)
set -o pipefail
BUILD=/ws/build
DATA=${DATA:-/data}
MAX_SCANS=${MAX_SCANS:-0}
ANGLE=${ANGLE:-10}
status=0

echo "[demo] === 1/3 unit tests (ctest) ==="
(cd $BUILD && ctest --output-on-failure 2>&1 | tail -n 15) || status=1
T=$(find $BUILD /ws/src/depth_clustering/bin -name depth_clustering_test -type f 2>/dev/null | head -1); $T 2>/dev/null | grep -E "^\[  (PASSED|FAILED)|tests ran" || true

echo "[demo] === 2/3 data ==="
if [ ! -f "$DATA/scenario1/img.cfg" ]; then
  mkdir -p "$DATA" && cd "$DATA" || exit 1
  wget -q https://www.mrt.kit.edu/z/publ/download/velodyneslam/data/scenario1.zip -O moosmann.zip \
    && unzip -q moosmann.zip && rm -f moosmann.zip || { echo "[demo] RESULT: FAIL (data download)"; exit 1; }
fi
echo "[demo] scenario1: $(ls $DATA/scenario1/*.png | wc -l) depth images"

echo "[demo] === 3/3 segmentation benchmark (Moosmann scenario1, HDL-64) ==="
echo "[demo] host load: $(cut -d' ' -f1-3 /proc/loadavg), nproc=$(nproc)"
/ws/bench/dc_benchmark --path "$DATA/scenario1/" --format moosmann --angle $ANGLE \
   --max_scans $MAX_SCANS 2>/dev/null | tee /tmp/bench.txt | grep -E "scan (1|2|3|100|500):|SUMMARY|format"
grep -q SUMMARY /tmp/bench.txt || status=1
if [ -n "$KITTI_DIR" ]; then
  echo "[demo] === extra: KITTI $KITTI_DIR ==="
  /ws/bench/dc_benchmark --path "$KITTI_DIR/" --format kitti --angle $ANGLE \
     --max_scans $MAX_SCANS 2>/dev/null | grep -E "scan (1|2|3|100):|SUMMARY|format"
fi
echo "[demo] host load after: $(cut -d' ' -f1-3 /proc/loadavg)"
if [ $status -eq 0 ]; then echo "[demo] RESULT: PASS"; else echo "[demo] RESULT: FAIL"; fi
exit $status
