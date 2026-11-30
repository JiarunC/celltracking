#pragma once
#include <cmath>
#include <vector>
#include <algorithm>
#include <numeric>
#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/geometry/2d.hpp>
#include "nodes.h"

static constexpr double pi = 3.141592653589793;

using namespace std;
using namespace cv;
class Trellis {
public:
    // will implement phase correlation later
    static void construct_trellis(const vector<Mat>& images,
        vector<vector<TNode*>>& trellis) {
        // rows of frames - columns of detections represented by node pointers
        if (images.empty()) {
            return;
        }

        size_t sum_size = 0;
        size_t num_detections = 0;

        const double image_d1 = images[0].rows;
        const double image_d2 = images[0].cols;

        // A Node
        trellis.emplace_back();
        trellis.back().emplace_back(new ANode());

        for (const auto& image : images) {
            Mat label_image;
            image.convertTo(label_image, CV_32S);

            double max_d = 0, min_d = 0;
            minMaxLoc(label_image, &min_d, &max_d);
            const int num_labels = max(0, static_cast<int>(max_d));
            auto map = vector<vector<pair<int, int>>>(num_labels);

            for (int r = 0; r < label_image.rows; r++) {
                const auto row = label_image.ptr<int>(r);
                for (int c = 0; c < label_image.cols; ++c) {
                    if (const auto val = row[c]; val > 0) {
                        map[val - 1].emplace_back(r, c);
                    }
                }
            }

            // new frame
            trellis.emplace_back();

            for (const auto& detection : map) {
                if (detection.empty()) {
                    continue;
                }
                sum_size += detection.size();
                num_detections++;

                double sum_r = 0;
                double sum_c = 0;
                for (const auto& [fst, snd] : detection) {
                    sum_r += fst;
                    sum_c += snd;
                }
                double cr = sum_r / static_cast<double>(detection.size());
                double cc = sum_c / static_cast<double>(detection.size());

                const auto node = new CNode(trellis.size()-1, trellis.back().size());
                node->centroid = pair(cr, cc);
                node->area = static_cast<unsigned>(detection.size());
                // new detection
                trellis.back().emplace_back(node);
            }

            trellis.back().emplace_back(new YNode());
            trellis.back().emplace_back(new XNode());
        }
        // B Node
        trellis.emplace_back();
        trellis.back().emplace_back(new BNode());

        // remove first XNode
        delete trellis[1].back();
        trellis[1].pop_back();

        // area
        auto average_area = 1.0;
        if (num_detections > 0) {
            average_area = static_cast<double>(sum_size) / static_cast<double>(num_detections);
        }
        // pretend it's a circle
        const auto average_radius = sqrt(average_area / pi);
        const auto average_diameter = 2.0 * average_radius;
        // ROI & linking max radius
        const double radius = 3.5 * average_radius;

        constexpr double count_eps = 0.1;
        constexpr double prob_eps = 1e-6;


        for (auto it = trellis.begin() + 1; it != trellis.end() - 1; ++it) {
            for (const auto& node : *it) {
                if (node->name != 'c') {
                    continue;
                }
                const auto c_node = dynamic_cast<CNode*>(node);

                // probabilities of cell counts
                const auto ratio = c_node->area / average_area;

                const double id0 = 1.0 / (abs(ratio - 0.0) + count_eps);
                const double id1 = 1.0 / (abs(ratio - 1.0) + count_eps);
                const double id2 = 1.0 / (abs(ratio - 2.0) + count_eps);

                const double sum = id0 + id1 + id2;

                c_node->pr_c0 = id0 / sum;
                c_node->pr_c1 = id1 / sum;
                c_node->pr_c2 = id2 / sum;

                c_node->pr_s0 = 0.97;
                c_node->pr_s1 = 0.03;

                const auto min_to_border = min({
                    c_node->centroid.first,
                    c_node->centroid.second,
                    image_d1 - 1.0 - c_node->centroid.first,
                    image_d2 - 1.0 - c_node->centroid.second
                });

                const double raw_pr = max(0.0, 1.0 - (max(0.0, min_to_border) / average_diameter));

                c_node->pr_i1 = clamp(raw_pr, prob_eps, 0.5);
                c_node->pr_i0 = 1.0 - c_node->pr_i1;
            }
        }


        for (auto it = trellis.begin() + 1; it != trellis.end() - 1; ++it) {
            if (it == trellis.end() - 2) {
                for (const auto& node : *it) {
                    if (node->name != 'c') {
                        continue;
                    }
                    const auto c_node = dynamic_cast<CNode*>(node);
                    c_node->links.emplace_back(trellis.back().back());
                    c_node->weights.emplace_back(0.0);
                }
                continue;
            }

            auto nf_it = it + 1;
            constexpr unsigned k = 5;

            for (const auto& node : *it) {
                if (node->name != 'c') {
                    continue;
                }

                const auto c_node = dynamic_cast<CNode*>(node);

                // links by k nearest neighbors
                double neighbors_average_area = 0.0;
                vector<pair<double, CNode*>> neighbors;
                for (const auto& nf_node : *nf_it) {
                    if (nf_node->name != 'c') {
                        continue;
                    }
                    const auto nf_c_node = dynamic_cast<CNode*>(nf_node);
                    const auto dr = c_node->centroid.first - nf_c_node->centroid.first;
                    const auto dc = c_node->centroid.second - nf_c_node->centroid.second;
                    const auto distance = sqrt(dr * dr + dc * dc);
                    if (distance <= radius) {
                        neighbors.emplace_back(distance, nf_c_node);
                        neighbors_average_area += nf_c_node->area;
                    }
                }

                if (!neighbors.empty()) {
                    neighbors_average_area /= static_cast<double>(neighbors.size());
                }

                sort(neighbors.begin(), neighbors.end());
                const auto num_links = min(static_cast<size_t>(k), neighbors.size());
                for (size_t i = 0; i < num_links; i++) {
                    c_node->links.emplace_back(neighbors[i].second);
                    c_node->pr_m.emplace_back(1.0 / (neighbors[i].first + 1.0));
                }
                // initialize migration event variables
                c_node->migrations = vector<unsigned>(c_node->links.size(), 0);

                // initialize migration probabilities (capped at 0.5)
                const auto sum_id = accumulate(c_node->pr_m.begin(), c_node->pr_m.end(), 0.0);
                const auto denom = sum_id + 1.0 / (1.0 + radius);

                for (auto& pr : c_node->pr_m) {
                    pr = clamp(pr / denom, prob_eps, 0.5);
                }

                // arc to next frame XNode
                c_node->links.emplace_back(nf_it->back());
                // reserve size for weights
                c_node->weights = vector<double>(c_node->links.size());

                // vanishing probabilities - capped at 0.5
                const double shrink_pr = max(0.0, c_node->area - neighbors_average_area) / (c_node->area + neighbors_average_area);

                c_node->pr_v1 = std::clamp(max(shrink_pr, c_node->pr_i1), prob_eps, 0.5);
                c_node->pr_v0 = 1.0 - c_node->pr_v1;

                for (size_t i = 0; i < c_node->pr_m.size(); i++) {
                    const auto nf_c_node = dynamic_cast<CNode*>(c_node->links[i]);
                    c_node->weights[i] =
                        log(c_node->pr_m[i])
                        - log(1.0 - c_node->pr_m[i])
                        + log(nf_c_node->pr_c1)
                        - log(nf_c_node->pr_c0);
                }

                c_node->weights.back() = log(c_node->pr_v1) - log(c_node->pr_v0);
            }
        }

        for (auto it = trellis.begin(); it!=trellis.end(); ++it) {
            for (const auto& node : *it) {
                if (node->name == 'a') {
                    auto nf_it = it+1;
                    for (const auto& nf_node : *nf_it) {
                        node->links.emplace_back(nf_node);
                        if (nf_node->name == 'c') {
                            const auto nf_c_node = dynamic_cast<CNode*>(nf_node);
                            auto w = log(nf_c_node->pr_c1) - log(nf_c_node->pr_c0);
                            node->weights.emplace_back(w);
                        } else {
                            node->weights.emplace_back(0.0);
                        }
                    }
                } else if (node->name == 'x') {
                    auto nf_it = it+1;
                    node->links.emplace_back(nf_it->back());
                    node->weights.emplace_back(0.0);
                } else if (node->name == 'y') {
                    const auto y_node = dynamic_cast<YNode*>(node);

                    auto nf_it = it+1;
                    for (const auto& nf_node : *nf_it) {
                        if (nf_node->name == 'c') {
                            const auto nf_c_node = dynamic_cast<CNode*>(nf_node);
                            y_node->links.emplace_back(nf_node);
                            auto w = log(nf_c_node->pr_i1) - log(nf_c_node->pr_i0)
                                   + log(nf_c_node->pr_c1) - log(nf_c_node->pr_c0);
                            y_node->weights.emplace_back(w);
                        } else if (nf_node->name == 'y' || nf_node->name == 'b') {
                            y_node->links.emplace_back(nf_node);
                            y_node->weights.emplace_back(0.0);
                        }
                    }
                    y_node->multi_links = vector<vector<pair<TNode*, double>>>(y_node->links.size()-1);
                } // 'b' has no forward
            }
        }

    }

    static void destroy_trellis(vector<vector<TNode*>>& trellis) {
        for (const auto& frame : trellis) {
            for (const auto& node : frame) {
                delete node;
            }
        }
    }
};
