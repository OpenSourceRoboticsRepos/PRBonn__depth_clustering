---
venue: IROS
year: 2016
repo: PRBonn__depth_clustering
url: https://github.com/PRBonn/depth_clustering
commit: 2a824e7
paper: Fast range image-based segmentation of sparse 3D laser scans for online operation
languages: C++
ros: ROS 1 Melodic (optional; used for catkin, ROS nodes built but not run)
upstream_docker: none
replication_files: CLAUDE.md, Dockerfile, .dockerignore, docker/run_demo.sh, docker/benchmark/CMakeLists.txt, docker/benchmark/dc_benchmark.cpp
base_image: ros:melodic-perception
gpu_required: "no"
data: downloaded Moosmann Velodyne SLAM scenario1 (HDL-64 depth PNGs, 146 MB zip, 2513 scans)
demo: ctest (gtest suite) + headless benchmark running the paper's pipeline (depth ground removal + range-image angle-based labeling, params of show_objects_moosmann) on all 2513 scans, printing per-scan time and segment count
run_command: docker build --progress=plain -t osrr/prbonn__depth_clustering:demo . && docker run --rm --name osrr_depthclust -v <cache>:/data osrr/prbonn__depth_clustering:demo
result: success
result_detail: "gtest 89/89 passed; Moosmann scenario1 2513 HDL-64 scans: ground removal + segmentation mean 6.74 ms/scan (median 6.44, p95 9.61; labeling alone 2.54 ms, ground removal 1.16 ms), 105.5 segments/scan (12-166), host load ~7 on 16 cores, CPU only"
fixes: QGLViewer/Qt5 libs required by CMake even headless (installed libqglviewer-dev-qt5); catkin_package() unconditional -> build on ros:melodic-perception like upstream travis; libs land in build/devel/lib (catkin) not lib/; en_US.UTF-8 locale missing in base image (std::runtime_error in ProjectionParams::FromConfigFile) -> locale-gen; examples are Qt viewer only -> added headless benchmark client
image_size: 2.36 GB
build_minutes: 2
work_minutes: 25
date: "2026-12-06"
---

## Summary
Depth Clustering builds cleanly on Ubuntu 18.04 / ROS Melodic (the CI environment the authors used), its gtest suite passes (89 tests), and the paper's pipeline (ground removal on the depth image followed by angle-based range-image labeling, threshold 10 deg) segments all 2513 HDL-64 scans of Moosmann's scenario1 (the dataset named in the readme) at a mean of 6.7 ms per scan for ground removal + segmentation + cluster extraction, of which the range-image labeling itself (the paper's core contribution) takes 2.5 ms on average. This is CPU-only, single-threaded, on a shared host (load ~7 on 16 cores). It confirms the paper's claim of segmentation in a few milliseconds, far faster than the 10 Hz sensor rate.

## Repository
- C++11 catkin-compatible CMake project; libraries for projections, ground removal, image labelers, clusterers; Qt5/QGLViewer viewer and GUI; optional PCL and ROS nodes; gtest unit tests.
- Examples (`show_objects_moosmann`, `show_objects_kitti`) need a Qt viewer window; no headless entry point upstream.
- No upstream Dockerfile; `.travis.yml` used `ros:melodic-perception` + `libqglviewer-dev-qt5`.

## Steps
1. Read readme, CMakeLists, CI files. CMake has `find_package(QGLViewer REQUIRED)` and calls `catkin_package()` unconditionally, so the easiest faithful environment is the authors' CI one: `ros:melodic-perception` + `libqglviewer-dev-qt5 freeglut3-dev libgtest-dev` (gtest sources in /usr/src/gtest are picked up by the CMake).
2. Wrote `docker/benchmark/dc_benchmark.cpp`: identical pipeline and parameters as `show_objects_moosmann.cpp` (min cluster 20, smoothing window 5, ground angle 9 deg, separation angle 10 deg, `LinearImageLabeler`, ANGLES diff; KITTI mode uses the kitti example's parameters), but the `ObjectPainter`/viewer is replaced by a client that counts segments; times `DepthGroundRemover::OnNewObjectReceived` (ground removal + labeling + 3D cluster extraction) per scan.
3. First build: the benchmark could not find libs in `<src>/lib` because, with catkin found, outputs go to `build/devel/lib` -> added `DC_LIB` cache var.
4. First demo run: benchmark aborted with `terminate ... std::runtime_error what(): locale::facet::_S_create_c_locale name not valid` (`ProjectionParams::FromConfigFile` does `std::locale::global(std::locale("en_US.UTF-8"))`). Fixed by installing `locales` and `locale-gen en_US.UTF-8` in the Dockerfile.
5. Second run: PASS. An extra run parsed the library's own stderr timing lines for per-stage times.
Build: ~10 s apt + ~53 s compile (make -j3) + 5 s benchmark.

## Result
```
[  PASSED  ] 89 tests.
[demo] scenario1: 2513 depth images
[demo] host load: 7.46 6.97 16.64, nproc=16
[bench] format=moosmann scans=2513 angle=10 deg rows=64 cols=870
[bench] scan 1: points=49625 segments=137 proc=6.74 ms (load+project 5.99 ms)
[bench] scan 100: points=50054 segments=126 proc=5.33 ms (load+project 3.76 ms)
[bench] scan 500: points=46811 segments=126 proc=6.68 ms (load+project 3.72 ms)
[bench] SUMMARY scans=2513 proc_ms mean=6.74 median=6.44 p95=9.61 max=13.18 | load+project_ms mean=4.11 | segments mean=105.5 min=12 max=166 | segmented points mean=28539
[demo] RESULT: PASS
```
Per stage (library's own timers, all 2513 scans, host load ~6.7): ground removal mean 1.16 ms, range-image labeling mean 2.54 ms; the remaining ~3 ms is building the per-label 3D clusters and size filtering.

Comparison with the paper: the paper's key claim is segmentation of 64-beam scans in a few milliseconds on a single CPU core (well above the 10 Hz sensor rate); the measured 2.5 ms labeling / 6.7 ms full pipeline per HDL-64 scan on a loaded shared CPU is consistent with this. The paper does not report a per-scan segment count for scenario1 to compare against (its evaluation is on manually labeled objects); we observe ~105 segments of >= 20 points per scan (12-166), with ~28.5k of ~49k points assigned to segments after ground removal.

## How to reproduce
```
git clone -b osrr-replication https://github.com/OpenSourceRoboticsRepos/PRBonn__depth_clustering.git
cd PRBonn__depth_clustering
docker build --progress=plain -t osrr/prbonn__depth_clustering:demo .
docker run --rm --name osrr_depthclust -v /data/ecervera/replication_scratch/PRBonn__depth_clustering/data:/data osrr/prbonn__depth_clustering:demo
```
The data (146 MB) is downloaded to /data if missing. Env: `MAX_SCANS`, `ANGLE`, `KITTI_DIR` (folder with KITTI velodyne .bin files for an extra run).

## Limitations / notes
- Qt viewer / GUI (`qt_gui_app`, `show_objects_*`) are built but not run (headless); ROS nodes are built but not run (no ROS master started, so no port needed; use 11469 if one is).
- Timings are on a shared host with other replications running (load ~7 on 16 cores); the code is single-threaded.
- KITTI mode of the benchmark was not exercised (no KITTI raw download); the Moosmann HDL-64 data named in the readme was used.
- Upstream `ImageBasedClusterer` takes `uint16_t max_cluster_size`, so the examples' `100000` silently becomes 34464; kept as upstream.
