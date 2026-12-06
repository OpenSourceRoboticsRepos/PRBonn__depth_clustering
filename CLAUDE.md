# CLAUDE.md

## What this is
`depth_clustering` (Bogoslavskyi & Stachniss, IROS 2016, "Fast range image-based
segmentation of sparse 3D laser scans for online operation"). C++11 library +
examples that segment Velodyne (16/32/64-beam) scans into objects directly on the
range image: ground removal on the depth image (`src/ground_removal`), then
breadth-first labeling of neighbouring range-image pixels whose "angle beta" is
above a threshold (`src/image_labelers`, `src/clusterers/image_based_clusterer.h`).

## Build
Catkin-compatible CMake project (Ubuntu 14.04/16.04/18.04 era). Needs OpenCV, Eigen,
Boost, Qt4/5 + QGLViewer (REQUIRED by CMake even if no GUI is used), FreeGLUT,
optional PCL and ROS (roscpp etc.). `catkin_package()` is called unconditionally, so
catkin must be findable (source ROS setup).
```
. /opt/ros/melodic/setup.sh; mkdir build && cd build; cmake .. && make -j3; ctest -VV
```
Libraries go to `lib/`, binaries to `bin/` in the SOURCE tree.

## Run
- `bin/show_objects_moosmann --path data/scenario1/` (Qt viewer, Moosmann depth PNGs)
- `bin/show_objects_kitti --path <velodyne bin dir>` (Qt viewer)
- `bin/qt_gui_app` (GUI), ROS nodes in `examples/ros_nodes`.
- `bin/depth_clustering_test` (gtest unit tests).

## Architecture
Sender/client pipeline (`src/communication`): Cloud -> `DepthGroundRemover`
-> `ImageBasedClusterer<LinearImageLabeler<>>` -> clients (viewer, saver...).
Projections (`src/projections`) build the range image from params (HDL-64, -32,
VLP-16, or `img.cfg` for Moosmann data). Utils: `Cloud`, `FolderReader`,
`velodyne_utils` (KITTI .bin / depth PNG readers).

## Docker (replication)
- `Dockerfile` (ros:melodic-perception, as in upstream .travis.yml) builds everything.
- `docker/benchmark/` headless benchmark: same pipeline/params as
  `show_objects_moosmann` / `show_objects_kitti` with the viewer replaced by a
  segment-counting client; prints per-scan time and segment count.
- `docker/run_demo.sh` (default CMD): ctest, downloads Moosmann scenario1 (~150 MB)
  into /data if missing, runs the benchmark, prints `[demo] RESULT: PASS|FAIL`.
```
docker build --progress=plain -t osrr/prbonn__depth_clustering:demo .
docker run --rm --name osrr_depthclust -v $PWD/data:/data osrr/prbonn__depth_clustering:demo
```

<!-- osrr-prebuilt-image -->
- Prebuilt image (instead of building): the fork's GitHub Actions workflow (`.github/workflows/osrr-docker.yml`)
  builds this Dockerfile on every push to `osrr-replication` and publishes it as a public package (linux/amd64):
  `docker pull ghcr.io/opensourceroboticsrepos/prbonn__depth_clustering:demo`
  `docker tag ghcr.io/opensourceroboticsrepos/prbonn__depth_clustering:demo osrr/prbonn__depth_clustering:demo`
  then use the same `docker run` command as above. The demo itself still runs locally (data/GPU as noted above).
