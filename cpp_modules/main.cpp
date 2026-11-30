/*
 * main.cpp
 * For testing only
 */

#include <random>
#include <filesystem>
#include <iostream>
#include <string>
#include "vis.h"
#include "seg.h"
#include "trellis.h"
#include "viterbi.h"

int main() {
    static const std::string hela_dir = "assets/Fluo-N2DL-HeLa";
    static const std::string gowt_dir = "assets/GOWT-Training";
    static const std::string test_dir = "assets/test";
    std::filesystem::path dir = test_dir;
    vector<string> image_paths;
    vector<Mat> original_images;
    vector<Mat> segmented_images;

    for (auto const& dir_entry : filesystem::directory_iterator(dir)) {
        image_paths.push_back(dir_entry.path().string());
    }
    sort(image_paths.begin(), image_paths.end());
    for (auto const& image_path : image_paths) {
        Mat image;
        imread(image_path, image, IMREAD_UNCHANGED);
        normalize(image, image, 0, 255, NORM_MINMAX, CV_8U);

        original_images.push_back(image);
        auto s_image = image.clone();
        Seg::aio(s_image);
        segmented_images.push_back(s_image);
    }
    vector<vector<TNode*>> trellis;
    vector<pair<TNode*, deque<TNode*>>> paths;
    Trellis::construct_trellis(segmented_images, trellis);
    Viterbi::run_viterbi(trellis, paths);
    Vis::visualize(original_images, segmented_images, paths);
    return 0;
}