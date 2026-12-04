#pragma once
#include <random>
#include <filesystem>
#include <string>
#include <QQmlEngine>
#include <QtConcurrentRun>
#include <QFutureWatcher>
#include <QFuture>
#include <QUrl>
#include <QDir>
#include "vis.h"
#include "seg.h"
#include "trellis.h"
#include "viterbi.h"

class BackendEntry : public QObject {
    Q_OBJECT
    QML_ELEMENT

private:
    QFutureWatcher<void> watcher;
    QUrl m_dir_url;
    vector<vector<TNode *>> m_trellis = vector<vector<TNode *>>();
    vector<pair<TNode *, deque<TNode *>>> paths = vector<pair<TNode *, deque<TNode *>>>();

    vector<Mat> original_images = vector<Mat>();
    vector<Mat> segmented_images = vector<Mat>();

public:
signals:
    void statusUpdate(unsigned activity, QString msg);
public:

    explicit BackendEntry() {
        connect(&watcher, &QFutureWatcher<void>::finished, this, &BackendEntry::finished);
    }

    void finished() {
        visualize_and_write();
        emit statusUpdate(2, "Tracking Finished.\n Results written to parent folder (/res)");
    }

    Q_INVOKABLE void try_segment(const QUrl& dir_url) {
        m_dir_url = dir_url;
        vector<string> image_paths;
        original_images.clear();
        segmented_images.clear();

        const auto dir = m_dir_url.toLocalFile().toStdString();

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
        emit statusUpdate(1, "Segmentation Completed!");

        Vis::visualize(original_images, segmented_images);
    }

    Q_INVOKABLE void start_tracking() {
        const QFuture<void> future = QtConcurrent::run(&BackendEntry::segment_and_track, this);
        watcher.setFuture(future);
    }

    void segment_and_track() {
        m_trellis.clear();
        paths.clear();
        Trellis::construct_trellis(segmented_images, m_trellis);
        Viterbi::run_viterbi(m_trellis, paths);
    }

    void visualize_and_write() {
        auto tmp_url = m_dir_url.adjusted(QUrl::StripTrailingSlash);
        tmp_url = tmp_url.resolved(QUrl(".."));
        const QDir tmp_dir = tmp_url.toLocalFile();
        if (!tmp_dir.mkpath("res")) {
            Trellis::destroy_trellis(m_trellis);
            return;
        }
        tmp_url = tmp_url.resolved(QUrl("res"));
        tmp_url = tmp_url.adjusted(QUrl::StripTrailingSlash);
        Vis::visualize(original_images, segmented_images, paths, tmp_url.toLocalFile().toStdString());
        Trellis::destroy_trellis(m_trellis);
    }
};

