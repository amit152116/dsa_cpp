#pragma once

#include <deque>
#include <utility>

// -----------------------------------------------------------------------------
// Pool: owns all nodes of a linked structure
// -----------------------------------------------------------------------------
// Usage:
//     Pool<Node> pool;
//     Node* root = pool.make(1);   // instead of new Node(1)
//     root->left = pool.make(2);
//
// The pool frees every node when it goes out of scope, whatever the links look
// like: cycles and shared nodes are fine. So:
//   - never delete a node, and do not delete children in a node's destructor
//   - do not use a node after its pool is gone. Functions that create nodes
//     take the pool as a parameter.
//   - a node that is removed from the structure keeps its memory until the end
// -----------------------------------------------------------------------------
template <typename T>
class Pool {
  private:

    std::deque<T> items_;  // never moves its elements when it grows at the end

  public:

    Pool() = default;
    ~Pool() = default;

    // The links of copied nodes would still point into the old pool
    Pool(const Pool&) = delete;
    auto operator=(const Pool&) -> Pool& = delete;
    Pool(Pool&&) = delete;
    auto operator=(Pool&&) -> Pool& = delete;

    // Creates a T and returns a pointer that stays valid as long as the pool
    template <typename... Args>
    auto make(Args&&... args) -> T* {
        return &items_.emplace_back(std::forward<Args>(args)...);
    }
};
