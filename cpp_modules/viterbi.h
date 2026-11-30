#pragma once

#include <deque>
#include <iostream>
#include <vector>
#include "nodes.h"

using namespace std;
class Viterbi {
public:
    // This function runs viterbi iteratively until the scoring function cannot be further improved
    // The first argument is a state space diagram
    // The second argument is a vector of paths
    // Each path is presented by a pair of TNode and vector
    // Where the vector is the path of TNodes
    // And the TNode is the parent of the path, if not nullptr
    static void run_viterbi(vector<vector<TNode*>>& trellis, vector<pair<TNode*, deque<TNode*>>>& paths) {
        double forest_score = 0;

        while (true) {
            // Set ANode's starting score to current forest score
            trellis.front().front()->partial_sum = forest_score;

            // Find the optimal utilities of paths from A to other states
            // and keep track of the second to last state in each path
            for (auto& frame : trellis) {
                for (auto& node : frame) {
                    if (node->name == 'y') {
                        const auto y_node = dynamic_cast<YNode*>(node);

                        // Y to D - Multi arc
                        for (size_t i = 0; i < y_node->multi_links.size(); i++) {
                            double max_w = node->weights.at(i);
                            y_node->max_mitosis_parent = nullptr;

                            for (const auto& [fst, snd] : y_node->multi_links.at(i)) {
                                if (snd > max_w) {
                                    max_w = snd;
                                    y_node->max_mitosis_parent = fst;
                                }
                            }

                            if (node->partial_sum + max_w > node->links.at(i)->partial_sum) {
                                node->links.at(i)->partial_sum = node->partial_sum + max_w;
                                node->links.at(i)->backward_pointer = node;
                            }
                        }

                        // Y to Y/B - Single arc
                        if (node->partial_sum + node->weights.back() > node->links.back()->partial_sum) {
                            node->links.back()->partial_sum = node->partial_sum + node->weights.back();
                            node->links.back()->backward_pointer = node;
                        }

                        node->clear_backward();
                        continue;
                    }

                    // Have destination's partial sum updated and backward pointer pointing back
                    // if this node/path contributes more
                    for (size_t i = 0; i < node->links.size(); i++) {
                        if (node->partial_sum + node->weights.at(i) > node->links.at(i)->partial_sum) {
                            node->links.at(i)->partial_sum = node->partial_sum + node->weights.at(i);
                            node->links.at(i)->backward_pointer = node;
                        }
                    }

                    if (node->name!='b') {
                        node->clear_backward();
                    }
                }
            }

            cout << trellis.back().back()->partial_sum << endl;
            if (trellis.back().back()->partial_sum <= forest_score) {
                cout << "out" << endl;
                break;
            }
            forest_score = trellis.back().back()->partial_sum;
            trellis.back().back()->clear_backward();

            // new path
            paths.emplace_back();
            auto& parent = paths.back().first;
            auto& path = paths.back().second;

            auto cur_node = trellis.back().back();

            TNode* previous_node = nullptr;

            while (true) {
                if (cur_node->name == 'y') {
                    const auto y_node = dynamic_cast<YNode*>(cur_node);
                    path.emplace_front(cur_node);

                    parent = y_node->max_mitosis_parent;

                    if (parent) {
                        const auto c_parent_node = dynamic_cast<CNode*>(parent);
                        c_parent_node->mitosis = 1;
                    } else {
                        const auto c_node = dynamic_cast<CNode*>(previous_node);
                        c_node->enter = 1;
                    }

                    break;
                }

                if (cur_node->name == 'a') {
                    break;
                }

                // event variable updates
                if (cur_node->name == 'c') {
                    const auto c_node = dynamic_cast<CNode*>(cur_node);
                    c_node->count = min(static_cast<unsigned>(2), c_node->count+1);

                    if (previous_node) {
                        if (previous_node->name == 'c') {
                            for (size_t i=0;i<c_node->links.size()-1;i++) {
                                if (c_node->links[i] == previous_node) {
                                    c_node->migrations[i] = 1;
                                }
                            }
                        } else if (previous_node->name == 'x') {
                            c_node->vanishing = 1;
                        }
                    }

                }

                previous_node = cur_node;
                // add to path
                path.emplace_front(cur_node);
                cur_node = cur_node->backward_pointer;
            }

            // inefficient - but good starting point
            for (auto it = trellis.begin(); it!=trellis.end(); ++it) {
                for (const auto& node : *it) {
                    // A Node update
                    if (node->name == 'a') {
                        size_t i = 0;
                        for (const auto& nf_node : node->links) {
                            if (nf_node->name == 'c') {
                                const auto nf_c_node = dynamic_cast<CNode*>(nf_node);

                                if (nf_c_node->count == 0) {
                                    // 0 count in forest
                                    node->weights.at(i) = log(nf_c_node->pr_c1) - log(nf_c_node->pr_c0);
                                } else if (nf_c_node->count == 1) {
                                    // 1 count
                                    node->weights.at(i) = log(nf_c_node->pr_c2) - log(nf_c_node->pr_c1);
                                } else {
                                    // 2 or more count
                                    node->weights.at(i) = -numeric_limits<double>::infinity();
                                }
                            } // A to Y is aux and unchanged
                            i++;
                        }
                    } // XNodes are aux and unchanged
                    // C Node update
                    else if (node->name == 'c') {
                        // C to B - 0 weight
                        if (node->links.back()->name == 'b') {
                            continue;
                        }
                        const auto c_node = dynamic_cast<CNode*>(node);
                        for (size_t i = 0; i < c_node->pr_m.size(); i++) {
                            const auto nf_c_node = dynamic_cast<CNode*>(c_node->links.at(i));

                            const auto forest_m_pr =
                                    c_node->migrations.at(i)
                                    ? c_node->pr_m.at(i)
                                    : 1.0 - c_node->pr_m.at(i);

                            if (nf_c_node->count == 0) {
                                // 0 count in forest
                                c_node->weights.at(i) =
                                    log(c_node->pr_m[i])
                                    - log(forest_m_pr)
                                    + log(nf_c_node->pr_c1)
                                    - log(nf_c_node->pr_c0);

                            } else if (nf_c_node->count == 1) {
                                // 1 count
                                c_node->weights[i] =
                                log(c_node->pr_m[i])
                                - log(forest_m_pr)
                                + log(nf_c_node->pr_c2)
                                - log(nf_c_node->pr_c1);

                            } else {
                                // 2 or more count
                                c_node->weights[i] = -numeric_limits<double>::infinity();
                            }
                        }

                        if (c_node->vanishing) {
                            c_node->weights.back() = log(c_node->pr_v1) - log(c_node->pr_v1);
                        } else {
                            c_node->weights.back() = log(c_node->pr_v1) - log(c_node->pr_v0);
                        }
                    }

                    else if (node->name == 'y') {
                        const auto y_node = dynamic_cast<YNode*>(node);

                        size_t i = 0;
                        for (const auto& nf_node : node->links) {
                            if (nf_node->name == 'c') {
                                const auto nf_c_node = dynamic_cast<CNode*>(nf_node);

                                const auto forest_i_pr =
                                    nf_c_node->enter
                                    ? nf_c_node->pr_i1
                                    : nf_c_node->pr_i0;

                                if (nf_c_node->count == 0) {
                                    // 0 count in forest
                                    y_node->weights.at(i) =
                                        log(nf_c_node->pr_i1)
                                        - log(forest_i_pr)
                                        + log(nf_c_node->pr_c1)
                                        - log(nf_c_node->pr_c0);
                                } else if (nf_c_node->count == 1) {
                                    // 1 count
                                    y_node->weights.at(i) =
                                        log(nf_c_node->pr_i1)
                                        - log(forest_i_pr)
                                        + log(nf_c_node->pr_c2)
                                        - log(nf_c_node->pr_c1);
                                } else {
                                    // 2 or more count
                                    y_node->weights.at(i) = -numeric_limits<double>::infinity();
                                }

                                // mitosis arcs
                                //size_t j = 0;
                                //for (const auto& dest : y_node->multi_links) {
                                //    auto daughter = dynamic_cast<CNode*>(y_node->links.at(j));

                                  //    for (const auto& [fst, snd] : dest) {
                                  //        const auto mitosis_parent = dynamic_cast<CNode*>(fst);

                                  //        const auto first_mitosis_pr = log(mitosis_parent->pr_s1);

                                  //        const auto second_mitosis_pr = mitosis_parent->mitosis
                                  //            ? log(mitosis_parent->pr_s1)
                                  //            : log(mitosis_parent->pr_s0);

                                  //        // we'll do that later
                                  //    }

                                //    j++;
                                //}
                            } // else aux
                            i++;
                        }
                    }
                }
            }
        }
    }



};