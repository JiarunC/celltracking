#pragma once
#include <random>
#include <filesystem>
#include <string>
#include <QQmlEngine>
#include <QUrl>
#include "vis.h"
#include "seg.h"
#include "trellis.h"
#include "viterbi.h"

class BackendEntry : public QObject {
    Q_OBJECT
    QML_ELEMENT

public:
signals:
    void statusUpdate(bool fin, QString msg);
public:
    Q_INVOKABLE void start(const QUrl& dir_url) {

        vector<string> image_paths;
        vector<Mat> original_images;
        vector<Mat> segmented_images;

        const auto dir = dir_url.toLocalFile().toStdString();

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
        emit statusUpdate(false, "Iteration Done");
        Vis::visualize(original_images, segmented_images, paths);
        emit statusUpdate(true, "Finished");
    }
};

