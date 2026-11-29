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
    std::filesystem::path dir = hela_dir + "/01";
    constexpr char ow[] = "Original Images";
    constexpr char nw[] = "New Images";
    vector<string> image_paths;
    vector<Mat> original_images;
    vector<Mat> working_images;

    for (auto const& dir_entry : filesystem::directory_iterator(dir)) {
        image_paths.push_back(dir_entry.path().string());
    }
    sort(image_paths.begin(), image_paths.end());
    for (auto const& image_path : image_paths) {
        Mat image;
        imread(image_path, image, IMREAD_UNCHANGED);
        normalize(image, image, 0, 255, NORM_MINMAX, CV_8U);

        original_images.push_back(image);
        working_images.push_back(image.clone());
    }
    vector<vector<TNode*>> trellis;
    vector<pair<TNode*, deque<TNode*>>> paths;
    Trellis::construct(working_images, trellis);
    Viterbi::run_viterbi(trellis, paths);
    return 0;
}