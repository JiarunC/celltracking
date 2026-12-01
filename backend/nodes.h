#pragma once
#include <utility>
#include <vector>
#include <limits>

struct XNode;
using namespace std;

struct TNode {
    char name;
    vector<TNode*> links = vector<TNode*>();
    vector<double> weights = vector<double>();

    double partial_sum = -numeric_limits<double>::infinity();
    TNode* backward_pointer = nullptr;

    virtual void clear_backward() {
        partial_sum = -numeric_limits<double>::infinity();
    }


    explicit TNode(const char n) : name(n) {}
    virtual ~TNode() = default;
};

/*** cell node ***/
struct CNode : TNode{
    explicit CNode(const unsigned frame, const unsigned index) : TNode('c'), frame(frame), index(index) {}
    // used to get the Y node of current frame and help in visualization
    unsigned frame;
    unsigned index;

    unsigned area = 0;
    pair<double, double> centroid;
    /*** event variables in FOREST ***/
    /*** Dynamic ***/
    // variable cell count - (0 - 2)
    unsigned count = 0;
    // variable mitosis event - (boolean)
    unsigned mitosis = 0;
    // variable enter event - (boolean)
    unsigned enter = 0;
    // either dies or exits - (boolean)
    unsigned vanishing = 0;
    // migration variable to each connection - parallel with links' first n-1 elements
    vector<unsigned> migrations = vector<unsigned>();
    /*** migration probabilities ***/
    /*** static ***/
    vector<double> pr_m = vector<double>();

    /*** probabilities ***/
    /*** static ***/
    // probabilities of cell counts
    double pr_c0 = 0;
    double pr_c1 = 0;
    double pr_c2 = 0;

    // probabilities of mitosis event
    double pr_s0 = 0;
    double pr_s1 = 0;

    // probabilities of enter event
    double pr_i0 = 0;
    double pr_i1 = 0;

    // probabilities of vanishing event
    double pr_v0 = 0;
    double pr_v1 = 0;

    /*** arcs ***/
    /*** Static ***/
    // links - first n-1 to cells - last one to X or B

    /*** Weights ***/
    /*** Dynamic ***/
    // weights on arcs - parallel with links
};

/*** exit node ***/
struct XNode : TNode{
    XNode() : TNode('x') {}
    // links - size of 1 - to an XNode or an BNode
    // weights on arcs - parallel with links
};

/*** not yet born node ***/
struct YNode : TNode{
    YNode() : TNode('y') {}
    // links - first n-1 to cells - last one to Y or B
    // weights on arcs - parallel with links

    // if nullptr - using birth arc
    // if parent - using parent to destination
    // pair(destination, max parent)
    unordered_map<TNode*, TNode*> max_mitosis_parents = unordered_map<TNode*, TNode*>();

    // mitosis arcs - parallel with links' n-1
    // since last one is to another YNode/BNode
    // each vector of pairs correspond to a mitosis arc pointing to the same indexed link in links
    // pairs of parent and weight
    unordered_map<TNode*, unordered_map<TNode*, double>> multi_links = unordered_map<TNode*, unordered_map<TNode*, double>>();
};

struct ANode : TNode {
    ANode() : TNode('a') {}
    // links - first n-1 to cells - last one to Y
    // weights on arcs - parallel with links
};

struct BNode : TNode {
    BNode() : TNode('b') {}
    // links - for consistency
    // does not have forward links
};