/*
 * btree.h - Generic B-Tree with insert, search and delete.
 *
 * CS 201 Project #3/#4 - Nota Hospital Simulation
 * Project #4, Addition 1 (Faizan Khan): the delete operation.
 *
 * Follows Cormen, Leiserson, Rivest and Stein, "Introduction to
 * Algorithms", 4th ed., Chapter 18 (B-Trees). Every node except the root
 * holds between t-1 and 2t-1 keys, where t is the minimum degree. The
 * simulation uses t = 3, so nodes hold 2 to 5 keys.
 *
 * Deletion uses the single-pass method from the book: on the way down it
 * makes sure the child it is about to descend into already has at least t
 * keys, so it never has to back up the tree to repair an underfull node.
 *
 * T must support operator< and operator==.
 */
#ifndef BTREE_H
#define BTREE_H

#include <algorithm>
#include <vector>

template <typename T>
class BTree {
public:
    /*
     * BTreeNode
     * One node of the tree. Leaves have no children.
     */
    struct Node {
        bool leaf = true;
        std::vector<T> keys;
        std::vector<Node *> children;
        ~Node()
        {
            for (Node *c : children)
                delete c;
        }
    };

    /*
     * BTree
     * Input: minimumDegree - t, must be at least 2.
     */
    explicit BTree(int minimumDegree = 3)
        : t_(minimumDegree < 2 ? 2 : minimumDegree), root_(new Node())
    {
    }

    ~BTree() { delete root_; }

    BTree(const BTree &) = delete;              // the tree owns raw nodes
    BTree &operator=(const BTree &) = delete;

    int minimumDegree() const { return t_; }
    int size() const { return count_; }
    bool empty() const { return count_ == 0; }
    const Node *root() const { return root_; }

    /* ---------------------------------------------------------------
     * Search
     * --------------------------------------------------------------- */

    /*
     * search
     * Finds a key in the tree (CLRS B-TREE-SEARCH).
     * Input:  key - the key to look for.
     * Output: pointer to the stored key, or nullptr if it is not present.
     *         The pointer stays valid until the next insert or remove.
     */
    T *search(const T &key) const { return search(root_, key); }

    /*
     * contains
     * Input:  key - the key to look for.
     * Output: true if the key is in the tree.
     */
    bool contains(const T &key) const { return search(key) != nullptr; }

    /* ---------------------------------------------------------------
     * Insert
     * --------------------------------------------------------------- */

    /*
     * insert
     * Adds a key (CLRS B-TREE-INSERT). Duplicates are rejected, so a
     * discharged patient can be readmitted only after being removed.
     * Input:  key - the key to add.
     * Output: true if it was added, false if an equal key already exists.
     */
    bool insert(const T &key)
    {
        if (contains(key))
            return false;
        Node *r = root_;
        if ((int)r->keys.size() == 2 * t_ - 1) {   // root full: grow upward
            Node *s = new Node();
            s->leaf = false;
            s->children.push_back(r);
            splitChild(s, 0);
            root_ = s;
            insertNonFull(s, key);
        } else {
            insertNonFull(r, key);
        }
        count_++;
        return true;
    }

    /* ---------------------------------------------------------------
     * Delete  (Project #4, Addition 1)
     * --------------------------------------------------------------- */

    /*
     * remove
     * Deletes a key (CLRS B-TREE-DELETE). Used when a patient is
     * discharged or a doctor permanently leaves Nota.
     * Input:  key - the key to delete.
     * Output: true if the key was found and removed, false otherwise.
     */
    bool remove(const T &key)
    {
        if (!contains(key))
            return false;
        removeFrom(root_, key);
        // If the root lost its last key, its only child becomes the root
        // and the tree loses a level.
        if (root_->keys.empty() && !root_->leaf) {
            Node *old = root_;
            root_ = old->children[0];
            old->children.clear();   // do not delete the new root
            delete old;
        }
        count_--;
        return true;
    }

    /* ---------------------------------------------------------------
     * Traversal and checking
     * --------------------------------------------------------------- */

    /*
     * inOrder
     * Output: every key in the tree in sorted order.
     */
    std::vector<T> inOrder() const
    {
        std::vector<T> out;
        inOrder(root_, out);
        return out;
    }

    /*
     * validate
     * Checks the B-Tree properties, used by the make test target:
     *   - keys inside each node are in strictly increasing order
     *   - every node except the root holds between t-1 and 2t-1 keys
     *   - the root holds at most 2t-1 keys (and at least 1 unless empty)
     *   - a node with k keys has k+1 children, or none if it is a leaf
     *   - every leaf sits at the same depth
     * Output: true if all properties hold.
     */
    bool validate() const
    {
        if (root_->keys.empty())
            return root_->leaf;           // empty tree: root is a leaf
        if ((int)root_->keys.size() > 2 * t_ - 1)
            return false;
        int leafDepth = -1;
        return validate(root_, 0, leafDepth, true);
    }

private:
    int t_;
    Node *root_;
    int count_ = 0;

    /* ----------------------- search helper ------------------------- */

    T *search(Node *node, const T &key) const
    {
        size_t i = 0;
        while (i < node->keys.size() && node->keys[i] < key)
            i++;
        if (i < node->keys.size() && node->keys[i] == key)
            return &node->keys[i];
        if (node->leaf)
            return nullptr;
        return search(node->children[i], key);
    }

    /* ----------------------- insert helpers ------------------------ */

    /*
     * splitChild
     * Splits the full child at childIndex into two nodes and lifts its
     * middle key into the parent (CLRS B-TREE-SPLIT-CHILD).
     */
    void splitChild(Node *parent, int childIndex)
    {
        Node *full = parent->children[childIndex];
        Node *right = new Node();
        right->leaf = full->leaf;

        // Right half takes the top t-1 keys; the middle key moves up.
        right->keys.assign(full->keys.begin() + t_, full->keys.end());
        if (!full->leaf)
            right->children.assign(full->children.begin() + t_, full->children.end());

        T middle = full->keys[t_ - 1];
        full->keys.resize(t_ - 1);
        if (!full->leaf)
            full->children.resize(t_);

        parent->children.insert(parent->children.begin() + childIndex + 1, right);
        parent->keys.insert(parent->keys.begin() + childIndex, middle);
    }

    /*
     * insertNonFull
     * Inserts into a node that is known not to be full, splitting any
     * full child on the way down (CLRS B-TREE-INSERT-NONFULL).
     */
    void insertNonFull(Node *node, const T &key)
    {
        int i = (int)node->keys.size() - 1;
        if (node->leaf) {
            node->keys.push_back(key);
            while (i >= 0 && key < node->keys[i]) {
                node->keys[i + 1] = node->keys[i];
                i--;
            }
            node->keys[i + 1] = key;
            return;
        }
        while (i >= 0 && key < node->keys[i])
            i--;
        i++;
        if ((int)node->children[i]->keys.size() == 2 * t_ - 1) {
            splitChild(node, i);
            if (node->keys[i] < key)
                i++;
        }
        insertNonFull(node->children[i], key);
    }

    /* ----------------------- delete helpers ------------------------ */

    /*
     * removeFrom
     * Deletes key from the subtree rooted at node, which is guaranteed to
     * hold at least t keys unless it is the root.
     */
    void removeFrom(Node *node, const T &key)
    {
        int idx = 0;
        while (idx < (int)node->keys.size() && node->keys[idx] < key)
            idx++;

        if (idx < (int)node->keys.size() && node->keys[idx] == key) {
            if (node->leaf)
                node->keys.erase(node->keys.begin() + idx);   // case 1
            else
                removeFromInternal(node, idx);                // case 2
            return;
        }
        if (node->leaf)
            return;   // not in the tree (contains() already ruled this out)

        // Case 3: descend, but first make sure the child can spare a key.
        bool last = (idx == (int)node->keys.size());
        if ((int)node->children[idx]->keys.size() < t_)
            fill(node, idx);
        // fill() may have merged the last child into its left sibling.
        if (last && idx > (int)node->keys.size())
            removeFrom(node->children[idx - 1], key);
        else
            removeFrom(node->children[idx], key);
    }

    /*
     * removeFromInternal
     * Case 2: the key sits in an internal node at position idx. Replace it
     * with its predecessor or successor if one of those children can spare
     * a key; otherwise merge the two children and delete from the merge.
     */
    void removeFromInternal(Node *node, int idx)
    {
        T key = node->keys[idx];
        Node *left = node->children[idx];
        Node *right = node->children[idx + 1];

        if ((int)left->keys.size() >= t_) {            // case 2a
            T pred = predecessor(left);
            node->keys[idx] = pred;
            removeFrom(left, pred);
        } else if ((int)right->keys.size() >= t_) {    // case 2b
            T succ = successor(right);
            node->keys[idx] = succ;
            removeFrom(right, succ);
        } else {                                       // case 2c
            mergeChildren(node, idx);
            removeFrom(left, key);
        }
    }

    // Largest key in the subtree (walk right).
    T predecessor(Node *node) const
    {
        while (!node->leaf)
            node = node->children.back();
        return node->keys.back();
    }

    // Smallest key in the subtree (walk left).
    T successor(Node *node) const
    {
        while (!node->leaf)
            node = node->children.front();
        return node->keys.front();
    }

    /*
     * fill
     * Gives child idx at least t keys by borrowing from a sibling that has
     * one to spare, or merging with a sibling when neither does.
     */
    void fill(Node *node, int idx)
    {
        if (idx > 0 && (int)node->children[idx - 1]->keys.size() >= t_)
            borrowFromPrev(node, idx);
        else if (idx < (int)node->children.size() - 1 &&
                 (int)node->children[idx + 1]->keys.size() >= t_)
            borrowFromNext(node, idx);
        else if (idx < (int)node->children.size() - 1)
            mergeChildren(node, idx);
        else
            mergeChildren(node, idx - 1);
    }

    /*
     * borrowFromPrev
     * Moves the parent's separating key down into child idx and the left
     * sibling's last key up into the parent.
     */
    void borrowFromPrev(Node *node, int idx)
    {
        Node *child = node->children[idx];
        Node *sibling = node->children[idx - 1];

        child->keys.insert(child->keys.begin(), node->keys[idx - 1]);
        if (!child->leaf) {
            child->children.insert(child->children.begin(), sibling->children.back());
            sibling->children.pop_back();
        }
        node->keys[idx - 1] = sibling->keys.back();
        sibling->keys.pop_back();
    }

    /*
     * borrowFromNext
     * Moves the parent's separating key down into child idx and the right
     * sibling's first key up into the parent.
     */
    void borrowFromNext(Node *node, int idx)
    {
        Node *child = node->children[idx];
        Node *sibling = node->children[idx + 1];

        child->keys.push_back(node->keys[idx]);
        if (!child->leaf) {
            child->children.push_back(sibling->children.front());
            sibling->children.erase(sibling->children.begin());
        }
        node->keys[idx] = sibling->keys.front();
        sibling->keys.erase(sibling->keys.begin());
    }

    /*
     * mergeChildren
     * Merges child idx+1 into child idx, pulling the separating key down
     * between them. The parent loses one key and one child.
     */
    void mergeChildren(Node *node, int idx)
    {
        Node *left = node->children[idx];
        Node *right = node->children[idx + 1];

        left->keys.push_back(node->keys[idx]);
        left->keys.insert(left->keys.end(), right->keys.begin(), right->keys.end());
        if (!left->leaf)
            left->children.insert(left->children.end(),
                                  right->children.begin(), right->children.end());

        node->keys.erase(node->keys.begin() + idx);
        node->children.erase(node->children.begin() + idx + 1);

        right->children.clear();   // children now belong to left
        delete right;
    }

    /* --------------------- traversal / checking -------------------- */

    void inOrder(Node *node, std::vector<T> &out) const
    {
        if (!node)
            return;
        for (size_t i = 0; i < node->keys.size(); i++) {
            if (!node->leaf)
                inOrder(node->children[i], out);
            out.push_back(node->keys[i]);
        }
        if (!node->leaf)
            inOrder(node->children.back(), out);
    }

    bool validate(Node *node, int depth, int &leafDepth, bool isRoot) const
    {
        int k = (int)node->keys.size();
        if (k > 2 * t_ - 1)
            return false;
        if (!isRoot && k < t_ - 1)
            return false;
        for (int i = 1; i < k; i++)
            if (!(node->keys[i - 1] < node->keys[i]))
                return false;

        if (node->leaf) {
            if (!node->children.empty())
                return false;
            if (leafDepth == -1)
                leafDepth = depth;
            return depth == leafDepth;     // all leaves at the same depth
        }
        if ((int)node->children.size() != k + 1)
            return false;
        for (Node *c : node->children)
            if (!validate(c, depth + 1, leafDepth, false))
                return false;
        return true;
    }
};

#endif
