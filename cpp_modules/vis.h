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
    // Static Overload of visualize
    // Takes an image and a thickness (with default)
    static void visualize(const Mat& image, const int thickness = 2) {
        if (image.empty()) {
            return;
        }

        constexpr char image_window[] = "Image Window";
        imshow(image_window, image);
        waitKey(0);
        moveWindow(image_window, 0, 200);
    }

    // Static Overload of visualize
    // Takes an image, list of vertices, list of polylines, and a thickness (with default)
    static void visualize(const Mat& image, const vector<Point>& vertices, const vector<pair<int,int>>& polylines, const int thickness = 2) {
        if (image.empty()) {
            return;
        }
        // X overwrite image
        auto output = image.clone();

        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dis(0, 255);
        // does not matter the order
        auto c1 = dis(gen);
        auto c2 = dis(gen);
        auto c3 = dis(gen);
        // mirror bell curve on quartiles to make contrasty colors
        for (auto &c: {&c1, &c2, &c3}) {
            if (*c > 255 / 2) {
                *c = 255 - (*c - 255 / 2);
            } else {
                *c = 255 / 2 - *c;
            }
        }
        const auto color = Scalar(c1, c2, c3);

        for (const auto polyline : polylines) {
            line(output,
                vertices.at(polyline.first),
                vertices.at(polyline.second),
                color,
                thickness,
                LINE_AA);
        }

        constexpr char image_window[] = "Image Window";
        imshow(image_window, output);
        waitKey(0);
        moveWindow(image_window, 0, 200);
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

    static void visualize(const vector<Mat>& original_images, const vector<Mat>& segmented_images, vector<pair<TNode*, deque<TNode*>>>& paths) {
        if (original_images.empty() || paths.empty()) {
            return;
        }

        constexpr char ow[] = "Original Images";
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
                    const auto c_node = dynamic_cast<CNode*>(node);
                    const auto frame = c_node->frame;
                    const auto index = c_node->index;

                    const auto& s_image = segmented_images.at(frame-1);
                    const auto& m_image = masked_images.at(frame-1);

                    constexpr double alpha = 0.5;
                    Mat overlay(m_image.size(), m_image.type(), color);
                    Mat blended;
                    addWeighted(m_image, 1.0 - alpha, overlay, alpha, 0.0, blended);

                    cout << index+1 << endl;
                    Mat mask = (s_image == index+1);

                    blended.copyTo(m_image, mask);
                    continue;
                }
                if (node->name == 'y') {
                    continue;
                }
            }
        }

        // display
        for (size_t i=0; i<original_images.size();i++) {
            Mat s_n_image;
            normalize(segmented_images.at(i), s_n_image, 0, 255, NORM_MINMAX, CV_8U);
            imshow("seg", s_n_image);
            imshow(ow, original_images.at(i));
            imshow(nw, masked_images.at(i));
            waitKey(0);
            moveWindow(ow, 0, 0);
            moveWindow(ow, 1200, 0);
        }
    }
};
