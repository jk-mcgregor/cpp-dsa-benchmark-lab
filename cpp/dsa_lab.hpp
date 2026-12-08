#ifndef DSA_LAB_HPP
#define DSA_LAB_HPP

/**
 * C++17 Data Structures & Algorithm Lab (Standard Library Only).
 *
 * Contains:
 *  1. SinglyLinkedList<T>  - Manual pointer-based linked list (push_front, push_back, find, size).
 *  2. LinearProbeHashTable - Open-addressing hash table with linear probing, dynamic resize,
 *                            and live load_factor() tracking.
 *  3. BinarySearchTree     - Integer BST with insert, search, sorted in_order traversal, and height.
 *  4. bubble_sort(...)     - O(n^2) comparison sort.
 *     merge_sort(...)      - O(n log n) divide-and-conquer sort.
 */

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace dsa_lab {

// ============================================================================
// 1. Singly Linked List (Pointer-Based Nodes)
// ============================================================================

template <typename T>
class SinglyLinkedList {
private:
    struct Node {
        T value;
        Node* next;
        explicit Node(const T& val, Node* nxt = nullptr) : value(val), next(nxt) {}
    };

    Node* head_;
    Node* tail_;
    std::size_t count_;

    void clear_nodes() noexcept {
        Node* current = head_;
        while (current != nullptr) {
            Node* next_node = current->next;
            delete current;
            current = next_node;
        }
        head_ = nullptr;
        tail_ = nullptr;
        count_ = 0;
    }

public:
    SinglyLinkedList() noexcept : head_(nullptr), tail_(nullptr), count_(0) {}

    ~SinglyLinkedList() noexcept {
        clear_nodes();
    }

    // Disable copy to avoid accidental shallow pointer copies; allow move
    SinglyLinkedList(const SinglyLinkedList&) = delete;
    SinglyLinkedList& operator=(const SinglyLinkedList&) = delete;

    SinglyLinkedList(SinglyLinkedList&& other) noexcept
        : head_(other.head_), tail_(other.tail_), count_(other.count_) {
        other.head_ = nullptr;
        other.tail_ = nullptr;
        other.count_ = 0;
    }

    SinglyLinkedList& operator=(SinglyLinkedList&& other) noexcept {
        if (this != &other) {
            clear_nodes();
            head_ = other.head_;
            tail_ = other.tail_;
            count_ = other.count_;
            other.head_ = nullptr;
            other.tail_ = nullptr;
            other.count_ = 0;
        }
        return *this;
    }

    // O(1) insertion at the front of the list
    void push_front(const T& val) {
        Node* node = new Node(val, head_);
        head_ = node;
        if (tail_ == nullptr) {
            tail_ = node;
        }
        ++count_;
    }

    // O(1) insertion at the back using tail pointer
    void push_back(const T& val) {
        Node* node = new Node(val, nullptr);
        if (tail_ == nullptr) {
            head_ = node;
            tail_ = node;
        } else {
            tail_->next = node;
            tail_ = node;
        }
        ++count_;
    }

    // O(n) sequential search from head to tail
    bool contains(const T& target) const noexcept {
        Node* current = head_;
        while (current != nullptr) {
            if (current->value == target) {
                return true;
            }
            current = current->next;
        }
        return false;
    }

    std::size_t size() const noexcept {
        return count_;
    }

    bool empty() const noexcept {
        return count_ == 0;
    }
};

// Helper for sequential lookup in a contiguous std::vector
template <typename T>
inline bool vector_contains(const std::vector<T>& vec, const T& target) noexcept {
    for (const T& item : vec) {
        if (item == target) {
            return true;
        }
    }
    return false;
}


// ============================================================================
// 2. Open-Addressing Hash Table with Linear Probing & Load Factor Tracking
// ============================================================================

class LinearProbeHashTable {
private:
    enum class SlotState {
        EMPTY,
        OCCUPIED,
        TOMBSTONE
    };

    struct Slot {
        std::string key;
        int value = 0;
        SlotState state = SlotState::EMPTY;
    };

    std::vector<Slot> table_;
    std::size_t occupied_count_;
    std::size_t tombstone_count_;
    static constexpr double MAX_LOAD_FACTOR = 0.70;

    // Simple, deterministic FNV-1a 64-bit hash function
    static std::size_t hash_key(const std::string& key) noexcept {
        std::size_t hash = 14695981039346656037ULL;
        for (unsigned char ch : key) {
            hash ^= static_cast<std::size_t>(ch);
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    void rehash(std::size_t new_capacity) {
        std::vector<Slot> old_table = std::move(table_);
        table_.assign(new_capacity, Slot{});
        occupied_count_ = 0;
        tombstone_count_ = 0;

        for (const Slot& slot : old_table) {
            if (slot.state == SlotState::OCCUPIED) {
                insert_internal(slot.key, slot.value);
            }
        }
    }

    void insert_internal(const std::string& key, int value) {
        std::size_t cap = table_.size();
        std::size_t idx = hash_key(key) % cap;
        std::size_t first_tombstone = cap;

        for (std::size_t step = 0; step < cap; ++step) {
            std::size_t probe = (idx + step) % cap;
            Slot& slot = table_[probe];

            if (slot.state == SlotState::EMPTY) {
                std::size_t target = (first_tombstone != cap) ? first_tombstone : probe;
                if (table_[target].state == SlotState::TOMBSTONE) {
                    --tombstone_count_;
                }
                table_[target].key = key;
                table_[target].value = value;
                table_[target].state = SlotState::OCCUPIED;
                ++occupied_count_;
                return;
            }

            if (slot.state == SlotState::TOMBSTONE && first_tombstone == cap) {
                first_tombstone = probe;
            } else if (slot.state == SlotState::OCCUPIED && slot.key == key) {
                // Key already present: update value in place
                slot.value = value;
                return;
            }
        }
    }

public:
    explicit LinearProbeHashTable(std::size_t initial_capacity = 16)
        : table_(std::max<std::size_t>(4, initial_capacity)),
          occupied_count_(0),
          tombstone_count_(0) {}

    // Current load factor = occupied slots / total bucket capacity
    double load_factor() const noexcept {
        if (table_.empty()) {
            return 0.0;
        }
        return static_cast<double>(occupied_count_) / static_cast<double>(table_.size());
    }

    std::size_t size() const noexcept {
        return occupied_count_;
    }

    std::size_t capacity() const noexcept {
        return table_.size();
    }

    void insert(const std::string& key, int value) {
        double projected_lf =
            static_cast<double>(occupied_count_ + tombstone_count_ + 1) /
            static_cast<double>(table_.size());
        if (projected_lf > MAX_LOAD_FACTOR) {
            rehash(table_.size() * 2);
        }
        insert_internal(key, value);
    }

    bool get(const std::string& key, int& out_value) const noexcept {
        std::size_t cap = table_.size();
        if (cap == 0) {
            return false;
        }
        std::size_t idx = hash_key(key) % cap;

        for (std::size_t step = 0; step < cap; ++step) {
            std::size_t probe = (idx + step) % cap;
            const Slot& slot = table_[probe];

            if (slot.state == SlotState::EMPTY) {
                return false;
            }
            if (slot.state == SlotState::OCCUPIED && slot.key == key) {
                out_value = slot.value;
                return true;
            }
        }
        return false;
    }

    bool erase(const std::string& key) noexcept {
        std::size_t cap = table_.size();
        if (cap == 0) {
            return false;
        }
        std::size_t idx = hash_key(key) % cap;

        for (std::size_t step = 0; step < cap; ++step) {
            std::size_t probe = (idx + step) % cap;
            Slot& slot = table_[probe];

            if (slot.state == SlotState::EMPTY) {
                return false;
            }
            if (slot.state == SlotState::OCCUPIED && slot.key == key) {
                slot.state = SlotState::TOMBSTONE;
                --occupied_count_;
                ++tombstone_count_;
                return true;
            }
        }
        return false;
    }
};


// ============================================================================
// 3. Binary Search Tree (Insert, Search, In-Order Traversal, Height)
// ============================================================================

class BinarySearchTree {
private:
    struct TreeNode {
        int key;
        TreeNode* left;
        TreeNode* right;
        explicit TreeNode(int k) : key(k), left(nullptr), right(nullptr) {}
    };

    TreeNode* root_;
    std::size_t node_count_;

    void destroy_subtree(TreeNode* node) noexcept {
        if (node == nullptr) {
            return;
        }
        destroy_subtree(node->left);
        destroy_subtree(node->right);
        delete node;
    }

    bool insert_node(TreeNode*& node, int key) {
        if (node == nullptr) {
            node = new TreeNode(key);
            ++node_count_;
            return true;
        }
        if (key < node->key) {
            return insert_node(node->left, key);
        }
        if (key > node->key) {
            return insert_node(node->right, key);
        }
        // Duplicate key ignored
        return false;
    }

    bool search_node(const TreeNode* node, int key) const noexcept {
        const TreeNode* curr = node;
        while (curr != nullptr) {
            if (key == curr->key) {
                return true;
            }
            curr = (key < curr->key) ? curr->left : curr->right;
        }
        return false;
    }

    void inorder_collect(const TreeNode* node, std::vector<int>& out) const {
        if (node == nullptr) {
            return;
        }
        inorder_collect(node->left, out);
        out.push_back(node->key);
        inorder_collect(node->right, out);
    }

    // Height of an empty tree is 0; a single root node has height 1
    int height_node(const TreeNode* node) const noexcept {
        if (node == nullptr) {
            return 0;
        }
        int left_h = height_node(node->left);
        int right_h = height_node(node->right);
        return 1 + std::max(left_h, right_h);
    }

public:
    BinarySearchTree() noexcept : root_(nullptr), node_count_(0) {}

    ~BinarySearchTree() noexcept {
        destroy_subtree(root_);
    }

    BinarySearchTree(const BinarySearchTree&) = delete;
    BinarySearchTree& operator=(const BinarySearchTree&) = delete;

    bool insert(int key) {
        return insert_node(root_, key);
    }

    bool search(int key) const noexcept {
        return search_node(root_, key);
    }

    std::vector<int> in_order_traversal() const {
        std::vector<int> result;
        result.reserve(node_count_);
        inorder_collect(root_, result);
        return result;
    }

    int height() const noexcept {
        return height_node(root_);
    }

    std::size_t size() const noexcept {
        return node_count_;
    }
};


// ============================================================================
// 4. Sorting Algorithms: Bubble Sort O(n^2) vs. Merge Sort O(n log n)
// ============================================================================

// Bubble Sort: repeatedly compares adjacent elements and swaps if out of order
inline void bubble_sort(std::vector<int>& arr) {
    std::size_t n = arr.size();
    if (n < 2) {
        return;
    }
    for (std::size_t i = 0; i < n - 1; ++i) {
        bool swapped = false;
        for (std::size_t j = 0; j < n - 1 - i; ++j) {
            if (arr[j] > arr[j + 1]) {
                std::swap(arr[j], arr[j + 1]);
                swapped = true;
            }
        }
        if (!swapped) {
            break;
        }
    }
}

namespace detail {

inline void merge_ranges(std::vector<int>& arr, std::vector<int>& temp, std::size_t left, std::size_t mid, std::size_t right) {
    std::size_t i = left;
    std::size_t j = mid + 1;
    std::size_t k = left;

    while (i <= mid && j <= right) {
        if (arr[i] <= arr[j]) {
            temp[k++] = arr[i++];
        } else {
            temp[k++] = arr[j++];
        }
    }
    while (i <= mid) {
        temp[k++] = arr[i++];
    }
    while (j <= right) {
        temp[k++] = arr[j++];
    }
    for (std::size_t idx = left; idx <= right; ++idx) {
        arr[idx] = temp[idx];
    }
}

inline void merge_sort_recursive(std::vector<int>& arr, std::vector<int>& temp, std::size_t left, std::size_t right) {
    if (left >= right) {
        return;
    }
    std::size_t mid = left + (right - left) / 2;
    merge_sort_recursive(arr, temp, left, mid);
    merge_sort_recursive(arr, temp, mid + 1, right);
    merge_ranges(arr, temp, left, mid, right);
}

} // namespace detail

// Merge Sort: divides array in half recursively and merges sorted halves in O(n log n)
inline void merge_sort(std::vector<int>& arr) {
    if (arr.size() < 2) {
        return;
    }
    std::vector<int> temp(arr.size());
    detail::merge_sort_recursive(arr, temp, 0, arr.size() - 1);
}

} // namespace dsa_lab

#endif // DSA_LAB_HPP
