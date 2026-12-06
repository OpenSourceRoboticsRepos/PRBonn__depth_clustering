// Headless benchmark for depth_clustering (replication helper, not upstream).
// Same pipeline and parameters as examples/simple_nodes/show_objects_{moosmann,kitti}.cpp
// (DepthGroundRemover -> ImageBasedClusterer<LinearImageLabeler<>>, ANGLES diff),
// but the Qt viewer is replaced by a client that counts segments, and the
// per-scan time of ground removal + segmentation is measured.
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <numeric>
#include <string>
#include <unordered_map>
#include <vector>

#include "clusterers/image_based_clusterer.h"
#include "communication/abstract_client.h"
#include "ground_removal/depth_ground_remover.h"
#include "image_labelers/diff_helpers/diff_factory.h"
#include "projections/projection_params.h"
#include "utils/cloud.h"
#include "utils/folder_reader.h"
#include "utils/radians.h"
#include "utils/velodyne_utils.h"
#include "tclap/CmdLine.h"

using namespace depth_clustering;
using Clock = std::chrono::steady_clock;

class SegmentCounter : public AbstractClient<std::unordered_map<uint16_t, Cloud>> {
 public:
  void OnNewObjectReceived(const std::unordered_map<uint16_t, Cloud>& clusters,
                           int) override {
    last_count = clusters.size();
    last_points = 0;
    for (const auto& kv : clusters) last_points += kv.second.size();
  }
  size_t last_count = 0;
  size_t last_points = 0;
};

static double pct(std::vector<double> v, double p) {
  std::sort(v.begin(), v.end());
  size_t i = std::min(v.size() - 1, static_cast<size_t>(p * (v.size() - 1) + 0.5));
  return v[i];
}

int main(int argc, char* argv[]) {
  TCLAP::CmdLine cmd("Headless depth_clustering benchmark", ' ', "1.0");
  TCLAP::ValueArg<std::string> path_arg("", "path", "data folder", true, "", "string");
  TCLAP::ValueArg<std::string> fmt_arg("", "format", "moosmann|kitti", false, "moosmann", "string");
  TCLAP::ValueArg<int> angle_arg("", "angle", "separation threshold [deg]", false, 10, "int");
  TCLAP::ValueArg<int> n_arg("", "max_scans", "max scans (0 = all)", false, 0, "int");
  cmd.add(path_arg); cmd.add(fmt_arg); cmd.add(angle_arg); cmd.add(n_arg);
  cmd.parse(argc, argv);
  const bool kitti = fmt_arg.getValue() == "kitti";
  const std::string path = path_arg.getValue();

  // parameters exactly as in the upstream examples
  int min_cluster_size = 20;
  int max_cluster_size = 100000;
  int smooth_window_size = kitti ? 9 : 5;
  Radians ground_remove_angle = kitti ? 7_deg : 9_deg;

  std::unique_ptr<ProjectionParams> proj;
  std::vector<std::string> files;
  if (kitti) {
    proj = ProjectionParams::HDL_64();
    files = FolderReader(path, ".bin", FolderReader::Order::SORTED).GetAllFilePaths();
  } else {
    auto cfg = FolderReader(path, "img.cfg");
    proj = ProjectionParams::FromConfigFile(cfg.GetNextFilePath());
    files = FolderReader(path, ".png", FolderReader::Order::SORTED).GetAllFilePaths();
  }
  if (n_arg.getValue() > 0 && files.size() > static_cast<size_t>(n_arg.getValue()))
    files.resize(n_arg.getValue());
  printf("[bench] format=%s scans=%zu angle=%d deg rows=%zu cols=%zu\n",
         fmt_arg.getValue().c_str(), files.size(), angle_arg.getValue(),
         proj->rows(), proj->cols());

  DepthGroundRemover ground(*proj, ground_remove_angle, smooth_window_size);
  ImageBasedClusterer<LinearImageLabeler<>> clusterer(
      Radians::FromDegrees(angle_arg.getValue()), min_cluster_size, max_cluster_size);
  clusterer.SetDiffType(DiffFactory::DiffType::ANGLES);
  SegmentCounter counter;
  ground.AddClient(&clusterer);
  clusterer.AddClient(&counter);

  std::vector<double> t_load, t_proc, n_seg, n_pts;
  for (const auto& f : files) {
    auto t0 = Clock::now();
    Cloud::Ptr cloud;
    if (kitti) {
      cloud = ReadKittiCloud(f);
      cloud->InitProjection(*proj);
    } else {
      cloud = Cloud::FromImage(MatFromDepthPng(f), *proj);
    }
    auto t1 = Clock::now();
    ground.OnNewObjectReceived(*cloud, 0);  // ground removal + segmentation
    auto t2 = Clock::now();
    t_load.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
    t_proc.push_back(std::chrono::duration<double, std::milli>(t2 - t1).count());
    n_seg.push_back(counter.last_count);
    n_pts.push_back(counter.last_points);
    printf("[bench] scan %zu: points=%zu segments=%zu proc=%.2f ms (load+project %.2f ms)\n",
           t_proc.size(), cloud->size(), counter.last_count, t_proc.back(), t_load.back());
  }
  if (files.empty()) { printf("[bench] RESULT: FAIL (no scans)\n"); return 1; }
  auto mean = [](const std::vector<double>& v) {
    return std::accumulate(v.begin(), v.end(), 0.0) / v.size(); };
  printf("[bench] SUMMARY scans=%zu proc_ms mean=%.2f median=%.2f p95=%.2f max=%.2f | "
         "load+project_ms mean=%.2f | segments mean=%.1f min=%.0f max=%.0f | "
         "segmented points mean=%.0f\n",
         files.size(), mean(t_proc), pct(t_proc, 0.5), pct(t_proc, 0.95),
         *std::max_element(t_proc.begin(), t_proc.end()), mean(t_load), mean(n_seg),
         *std::min_element(n_seg.begin(), n_seg.end()),
         *std::max_element(n_seg.begin(), n_seg.end()), mean(n_pts));
  return 0;
}
