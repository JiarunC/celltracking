#pragma once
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
class trellis {
public:
    // will implement phase correlation later
    static void construct(const vector<Mat>& images,
        vector<vector<TNode*>>& trellis) {
        // rows of frames - columns of detections represented by node pointers

        unsigned sum_size = 0;
        unsigned num_detections = 0;

        auto shape = images[1].shape();
        double image_d1 = shape[0];
        double image_d2 = shape[1];

        // A Node
        trellis.emplace_back();
        trellis.back().emplace_back(new ANode());

        for (const auto& image : images) {
            double max_d, min_d;
            minMaxLoc(image, &min_d, &max_d);
            auto map = vector<vector<pair<unsigned, unsigned>>>(max_d);

            for (int r = 0; r < image.rows; r++) {
                const auto row = image.ptr<uchar>(r);
                for (int c = 0; c < image.cols; ++c) {
                    if (const auto val = row[c]; val > 0) {
                        map[val - 1].emplace_back(r, c);
                    }
                }
            }

            // new frame
            trellis.emplace_back();

            for (const auto& detection: map) {
                sum_size += detection.size();
                num_detections++;

                unsigned sum_r = 0;
                unsigned sum_c = 0;
                for (const auto&[fst, snd] : detection) {
                    sum_r += fst;
                    sum_c += snd;
                }
                double cr = static_cast<double>(sum_r) / detection.size();
                double cc = static_cast<double>(sum_c) / detection.size();

                const auto node = new CNode();
                node->centroid = pair(cr, cc);
                node->area = detection.size();
                // new detection
                trellis.back().emplace_back(node);
            }

            trellis.back().emplace_back(new YNode);
            trellis.back().emplace_back(new XNode);
        }
        // B Node
        trellis.emplace_back();
        trellis.back().emplace_back(new BNode());

        // remove first XNode
        destroy_at(trellis[1].back());
        trellis[1].pop_back();

        // area
        const auto average_area = static_cast<double>(sum_size) / num_detections;
        // pretend it's a circle
        const auto average_radius = sqrt(average_area / pi);
        // ROI half-length & linking max radius
        int radius = 3.5 * average_radius;

        // fill in CNodes excluding last row
        for (auto it = trellis.begin()+1; it!=trellis.end()-2; ++it) {
            for (const auto& node : *it) {
                if (node->name != 'c') {
                    continue;
                }

                const auto c_node = dynamic_cast<CNode*>(node);

                // probabilities of cell counts
                const auto ratio = c_node->area / average_area;
                double eps = 0.1;

                const double id0 = 1.0 / (abs(ratio - 0.0) + eps);
                const double id1 = 1.0 / (abs(ratio - 1.0) + eps);
                const double id2 = 1.0 / (abs(ratio - 2.0) + eps);

                const double sum = id0 + id1 + id2;

                c_node->pr_c0 = id0 / sum;
                c_node->pr_c1 = id1 / sum;
                c_node->pr_c2 = id2 / sum;

                // links by k nearest neighbors
                auto nf_it = it+1;
                constexpr unsigned k = 5;
                double neighbors_average_area = 0;
                vector<pair<double, CNode*>> neighbors;
                for (const auto& nf_node : *nf_it) {
                    if (node->name != 'c') {
                        continue;
                    }
                    const auto nf_c_node = dynamic_cast<CNode*>(nf_node);
                    auto distance = sqrt(
                        (c_node->centroid.first - nf_c_node->centroid.first) *
                        (c_node->centroid.first - nf_c_node->centroid.first) +
                        (c_node->centroid.second - nf_c_node->centroid.second) *
                        (c_node->centroid.second - nf_c_node->centroid.second)
                    );
                    if (distance <= radius) {
                        neighbors.emplace_back(distance, nf_c_node);
                        neighbors_average_area += nf_c_node->area;
                    }
                }

                neighbors_average_area /= neighbors.size();

                sort(neighbors.begin(), neighbors.end());
                for (int i=0; i<min(static_cast<unsigned>(neighbors.size()), k); i++) {
                    c_node->links.emplace_back(neighbors[i].second);
                    c_node->pr_m.emplace_back(1.0/(neighbors[i].first + 1));
                }
                // initialize migration event variables
                c_node->migrations = vector<unsigned>(c_node->links.size(), 0);

                // initialize migration probabilities
                const auto sum_id = accumulate(c_node->pr_m.begin(), c_node->pr_m.end(), 0.0);

                // keep <.5
                const auto denom = sum_id + 1.0 / (1+radius);

                for (auto& pr : c_node->pr_m) {
                    pr /= denom;
                }

                // arc to next frame XNode
                c_node->links.emplace_back(nf_it->back());
                // reserve size for weights
                c_node->weights = vector<double>(c_node->links.size());

                c_node->pr_s0 = .97;
                c_node->pr_s1 = .03;

                // average area shrinks - probability vanished
                c_node->pr_v1 = max(0.0, c_node->area - neighbors_average_area) / (c_node->area + neighbors_average_area);
                c_node->pr_v0 = 1 - c_node->pr_v1;

                auto min_to_border = min({
                    c_node->centroid.first,
                    c_node->centroid.second,
                    c_node->centroid.first - (image_d1),
                    c_node->centroid.second - (image_d2)
                });

                auto average_diameter = 2 * average_radius;
                eps = 1e-6;
                double raw_pr = std::max(0.0, 1.0 - (min_to_border / average_diameter));

                c_node->pr_i1 = std::clamp(raw_pr, eps, 0.5);
                c_node->pr_i0 = 1 - c_node->pr_i1;

                for (int i=0;i<c_node->pr_m.size();i++) {
                    c_node->weights[i] =
                        log(c_node->pr_m[i])
                        - log(1 - c_node->pr_m[i])
                        + log(c_node->pr_c1)
                        - log(c_node->pr_c0);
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

                } // 'b' has no forward
            }
        }

    }














};
