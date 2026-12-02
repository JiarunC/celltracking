/*
 * vis.h
 * Contains class vis for visualization
 * Supports display of grayscale image and overlay
 * Contains both member and static visualize functions
 * DC
 */


/*
 * Mat is never a pointer or a reference
 * member vectors are pointers
 * vectors in statics are references
 */

#pragma once
#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/highgui.hpp>
#include <vector>
#include "nodes.h"
#include <deque>
using namespace cv;
using namespace std;


class Vis {
public:
    static void visualize(const vector<Mat>& original_images) {
        constexpr char ow[] = "Original Images";
        for (const auto& image : original_images) {
            Mat display_image;
            normalize(image, display_image, 0, 255, NORM_MINMAX, CV_8U);
            imshow(ow, display_image);
            waitKey(0);
        }
        destroyAllWindows();
    }

    static void visualize(const vector<Mat>& original_images, const vector<Mat>& segmented_images) {
        constexpr char ow[] = "Original Images";
        constexpr char sw[] = "Segmented Images";
        for (size_t i = 0; i<original_images.size(); i++) {
            Mat display_image;
            normalize(original_images.at(i), display_image, 0, 255, NORM_MINMAX, CV_8U);
            imshow(ow, display_image);
            Mat display_s_image;
            normalize(segmented_images.at(i), display_s_image, 0, 255, NORM_MINMAX, CV_8U);
            imshow(sw, display_s_image);
            waitKey(60);
        }
        destroyAllWindows();
    }

    static Scalar pick_color() {
        // persists
        static std::random_device rd;
        static std::mt19937 gen(rd());
        static std::uniform_real_distribution<> dis(0, 179);

        const double hue = dis(gen);
        constexpr auto saturation = 255;
        constexpr auto value = 255;

        // convert color to bgr - this should be a built-in feature
        const Mat hsv_pixel(1, 1, CV_8UC3, Scalar(hue, saturation, value));
        Mat bgr_pixel;
        cvtColor(hsv_pixel, bgr_pixel, COLOR_HSV2BGR);

        return bgr_pixel.at<Vec3b>(0,0);
    }

    static void visualize(
        const vector<Mat>& original_images,
        const vector<Mat>& segmented_images,
        vector<pair<TNode*, deque<TNode*>>>& paths,
        const string& dir) {
        if (original_images.empty() || paths.empty()) {
            return;
        }

        auto node_color_map = unordered_map<TNode*, Scalar>();

        constexpr char sw[] = "Segmented Images";
        constexpr char nw[] = "Masked Images";

        auto masked_images = vector<Mat>(original_images.size());

        // clone images
        for (size_t i=0;i<original_images.size();i++) {
            masked_images.at(i) = original_images.at(i).clone();
            cvtColor(masked_images.at(i), masked_images.at(i), COLOR_GRAY2BGR);
        }

        // mask cells
        // only doing migration for now
        for (const auto& [parent, path] : paths) {
            auto color = pick_color();

            for (const auto& node : path) {
                if (node->name =='a' || node->name =='b' || node->name =='x') {
                    continue;
                }
                if (node->name == 'c') {

                    if (node_color_map.find(node) != node_color_map.end()) {
                        // sharing a detection (keep the old color)
                        continue;
                    }

                    node_color_map.insert(pair(node, color));

                    const auto c_node = dynamic_cast<CNode*>(node);
                    const auto frame = c_node->frame;
                    const auto index = c_node->index;

                    const auto& s_image = segmented_images.at(frame-1);
                    const auto& m_image = masked_images.at(frame-1);

                    constexpr double alpha = 0.5;
                    Mat overlay(m_image.size(), m_image.type(), color);
                    Mat blended;
                    addWeighted(m_image, 1.0 - alpha, overlay, alpha, 0.0, blended);

                    Mat mask = (s_image == index+1);

                    blended.copyTo(m_image, mask);
                    continue;
                }
                if (node->name == 'y') {

                    if (parent) {
                        // mitosis
                        // find the parent's color
                        // paths are in viterbi order
                        // parent should already be added
                        color = node_color_map.at(parent);

                    }

                }
            }
        }

        // display
        for (size_t i=0; i<original_images.size();i++) {
            Mat s_n_image;
            normalize(segmented_images.at(i), s_n_image, 0, 255, NORM_MINMAX, CV_8U);
            imshow(sw, s_n_image);
            imshow(nw, masked_images.at(i));
            moveWindow(sw, 0, 0);
            moveWindow(nw, 1200, 0);
            waitKey(120);
            imwrite(dir + "/" + to_string(i) + ".tif", masked_images.at(i));
        }
        destroyAllWindows();
    }
};
