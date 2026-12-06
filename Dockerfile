# depth_clustering (Bogoslavskyi & Stachniss, IROS 2016) - headless replication image.
#
# Base mirrors upstream .travis.yml (ros:melodic-perception, Ubuntu 18.04, Qt5,
# libqglviewer-dev-qt5). The Qt viewer libs are built (CMake requires QGLViewer)
# but never shown; the demo uses a headless benchmark (docker/benchmark).
#
# Build:
#   docker build --progress=plain -t osrr/prbonn__depth_clustering:demo .
# Run (unit tests + Moosmann scenario1 download (~150 MB) + per-scan timing):
#   docker run --rm --name osrr_depthclust -v /path/to/cache:/data \
#       osrr/prbonn__depth_clustering:demo
#   (env: MAX_SCANS=N to limit scans, ANGLE=deg, KITTI_DIR=/data/kitti/velodyne_points/data)
# ROS nodes are also built; if you run them use a private master port, e.g.
#   -e ROS_MASTER_URI=http://localhost:11469
FROM ros:melodic-perception

ARG JOBS=3
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
      libqglviewer-dev-qt5 freeglut3-dev libgtest-dev wget unzip locales \
    && rm -rf /var/lib/apt/lists/* \
    && locale-gen en_US.UTF-8
# ProjectionParams::FromConfigFile() calls std::locale("en_US.UTF-8"): needs the locale
# (the ros base image has none -> 'locale::facet::_S_create_c_locale name not valid')

COPY . /ws/src/depth_clustering
WORKDIR /ws/build
RUN . /opt/ros/melodic/setup.sh \
    && cmake /ws/src/depth_clustering -DCMAKE_BUILD_TYPE=Release \
    && make -j${JOBS}

# headless benchmark (replication helper); catkin puts libs/bins in /ws/build/devel/lib
RUN mkdir -p /ws/bench && cd /ws/bench \
    && cmake /ws/src/depth_clustering/docker/benchmark -DDC_ROOT=/ws/src/depth_clustering \
         -DDC_LIB=/ws/build/devel/lib \
    && make -j${JOBS}
ENV LD_LIBRARY_PATH=/ws/build/devel/lib:/opt/ros/melodic/lib

CMD ["/ws/src/depth_clustering/docker/run_demo.sh"]
