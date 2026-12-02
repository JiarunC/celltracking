#pragma once
#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/geometry/2d.hpp>
#include <opencv2/highgui.hpp>
#include <vector>
using namespace cv;
using namespace std;

class Seg {
public:
    static void apply_blur(Mat& src, const int distance = 11, const double sigma_color = 15, const double sigma_space = 15) {
        src.convertTo(src, CV_32F);
        const Mat dst = src.clone();
        bilateralFilter(dst, src, distance, sigma_color, sigma_space);
    }

    static void apply_threshold(Mat& src, const double rel = 0.8) {
        src.convertTo(src, CV_8U);
        auto th = threshold(src, src, 0, 255, THRESH_BINARY + THRESH_TRIANGLE + THRESH_DRYRUN);
        threshold(src, src, th * rel, 255, THRESH_BINARY);
    }

    static void apply_morph(Mat& src, const int width = 5) {
        // needs to be dynamic
        auto kernel_close = getStructuringElement(MORPH_ELLIPSE, Size(width,width+1));
        auto kernel_open = getStructuringElement(MORPH_ELLIPSE, Size(width,width+1));
        morphologyEx(src, src, MORPH_OPEN, kernel_open, Point(-1,-1), 1);
        morphologyEx(src, src, MORPH_CLOSE, kernel_close, Point(-1,-1), 3);
        morphologyEx(src, src, MORPH_OPEN, kernel_open, Point(-1,-1), 3);
    }

    static void prepare_segmentation(Mat& src, Mat& sure_bg, Mat& sure_fg, Mat& tbd) {
        // L1 is |x1-x2| + |y1-y2|
        sure_bg= src.clone();
        sure_fg= src.clone();
        auto kernel = getStructuringElement(MORPH_ELLIPSE, Size(5,5));
        morphologyEx(src, sure_bg, MORPH_DILATE, kernel);
        // bitwise_not(sure_bg, sure_bg);
        distanceTransform(src, sure_fg, DIST_L1, 3, CV_8UC1);

        double max_d, min_d;
        minMaxLoc(sure_fg, &min_d, &max_d);
        threshold(sure_fg, sure_fg, .35 * max_d, 255, THRESH_BINARY);
        assert(sure_fg.type() == sure_bg.type());
        subtract(sure_bg, sure_fg, tbd);
    }
    static void segment(Mat &src, Mat &sure_fg, Mat &tbd, bool display = false) {
        Mat markers;
        auto labels = connectedComponents(sure_fg, markers, 8, CV_32S);

        markers = markers + 1;
        tbd.convertTo(tbd, CV_32S);

        assert(markers.type() == tbd.type());
        subtract(markers, tbd, markers);

        cvtColor(src, src, cv::COLOR_GRAY2BGR);
        assert(src.type() == CV_8UC3);
        watershed(src, markers);
        markers -= 1;
        markers.convertTo(src, CV_16U);
    }

    /*  Seg::aio
        Applies morphological operations on src
        And segments src with watershed

        Input/Output: src
        src will be overwritten with the background being 0
        and the different detected regions each being a different unsigned int
        Input/Output Format: CV_16UC1
    */
    static void aio(Mat& src, const double rel = 0.8, const int width = 5) {
        apply_blur(src);
        apply_threshold(src, rel);
        apply_morph(src, width);
        Mat sure_bg, sure_fg, tbd;
        prepare_segmentation(src, sure_bg, sure_fg, tbd);
        segment(src, sure_fg, tbd);
    }
};