// src/memory/memory_index.cpp — YOU IMPLEMENT. Spec §4.3.

#include "memory/memory_index.h"

#include <ios>
#include <bits/ios_base.h>

MemoryIndex::~MemoryIndex() {
    // TODO: free every node (post-order: both children before the node).
    destroy(root_);
}

bool MemoryIndex::insert(MemoryRecord rec) {
    // TODO: walk down from root_ (smaller ids left, larger right). Equal id:
    // return false and change nothing. Otherwise attach a new Node where the
    // walk fell off the tree, ++count_, return true.
    // Clue: memory ids arrive as 1, 2, 3, ..., so the tree is one long right
    // spine. A loop handles 5,000 nodes easily; so does recursion.

    // declare as Node** so we can use "new Node" later
    Node** current = &root_;

    while (*current != nullptr) {
        if (rec.id == (*current)->rec.id) return false;
        if (rec.id < (*current)->rec.id) current = &(*current)->left;
        else current = &(*current)->right;
    }

    *current = new Node{std::move(rec), nullptr, nullptr};
    count_++;
    return true;
}

const MemoryRecord* MemoryIndex::find(std::uint64_t id) const {
    const Node* n = root_;
    while (n != nullptr) {
        if (n->rec.id == id) return &n->rec;

        if (n->rec.id < id) n = n->right;
        else n = n->left;
    }
    return nullptr;
}

bool MemoryIndex::remove(std::uint64_t id) {
    // TODO: leaf, one child, two children (use the in-order successor or
    // predecessor). Spec Appendix C draws all three.
    // Clue: the successor (leftmost node of the right subtree) has no left
    // child but MAY have a right child: that child takes its place.
    // Clue: --count_ exactly once per successful remove. Counting inside
    // the helper AND here double-counts the two-children case.
    // Clue: when the removed node is the root, root_ itself must change.
    Node** current = &root_;
    while (*current != nullptr && (*current)->rec.id != id) {
        if (id < (*current)->rec.id) current = &(*current)->left;
        else current = &(*current)->right;
    }

    if (*current == nullptr) return false;

    Node* target = *current;
    if (target->left == nullptr) {
        *current = target->right;
    }
    else if (target->right == nullptr) {
        *current = target->left;
    }
    else { // two children case
        Node** s_p = &target->right;
        while ((*s_p)->left != nullptr) s_p = &(*s_p)->left;
        Node* successor = *s_p;
        target->rec = std::move(successor->rec);
        *s_p = successor->right;
        target = successor;
    }

    delete target;
    count_--;
    return true;
}

std::size_t MemoryIndex::size() const noexcept { return count_; }

std::size_t MemoryIndex::height() const {
    // TODO: empty tree = 0, one node = 1, otherwise 1 + the taller child.
    return height_of_node(root_);
}

void MemoryIndex::for_each_in_order(const std::function<void(const MemoryRecord&)>& fn) const {
    in_order(root_, fn);
}

void MemoryIndex::clear() {
    // TODO
    // Clue: after freeing the nodes, set root_ = nullptr and count_ = 0, or
    // the destructor frees them a second time.
    destroy(root_);
    root_ = nullptr;
    count_ = 0;
}

void MemoryIndex::destroy(Node* n) {
    std::vector<Node*> stack;

    if (n != nullptr) {
        stack.push_back(n);
    }

    while (!stack.empty()) {
        Node* current = stack.back();
        stack.pop_back();

        if (current->left  != nullptr) stack.push_back(current->left);
        if (current->right != nullptr) stack.push_back(current->right);

        delete current;
    }
}

std::size_t MemoryIndex::height_of_node(const Node* n) {
    if (n == nullptr) return 0;
    return 1 + std::max(height_of_node(n->left), height_of_node(n->right));
}

void MemoryIndex::in_order(const Node* n, const std::function<void(const MemoryRecord&)>& fn) {
    if (n != nullptr) {
        in_order(n->left, fn);
        fn(n->rec);
        in_order(n->right, fn);
    }
}
