# Cell Tracking

## Implements
    Global Linking of Cell Tracks Using the Viterbi Algorithm
    But Lite!
    - No Skip
    - No Swap
    - Simple watershed for segmentation
    - Arc utilities based on simple heuristics

## Structure
    Refer to nodes.h
    Every state is a node
    Nodes have forward links and weights
    Everything is mostly as described in the paper

## Usage
    Double click to open the release installer binary
    Install
    Find and open the installed app
    The app contains further instructions

## Issues
    Segmentation Morph needs to be dynamic
    mitosis arcs not added
    mitosis arcs not updated