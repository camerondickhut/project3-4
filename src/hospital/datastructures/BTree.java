package src.hospital.datastructures;

import java.util.ArrayList;
import java.util.List;

/*
 * Class: 
 */
public class BTree<T extends Comparable<T>> {
    private BTreeNode<T> root;
    private final int minimumDegree;

    public BTree(int minimumDegree) {
        if (minimumDegree < 2) {
            throw new IllegalArgumentException("Minimum degree must be at least 2");
        }
        this.minimumDegree = minimumDegree;
        root = new BTreeNode<>(minimumDegree, true);
    }

    /*
     * Function: searches for a key in the B-Tree
     * Input: T key - the key to search for
     * Output: T - the key if found, null otherwise
     */
    public T search(T key) {
        return search(root, key);
    }

    /*
     * Function: recursively searches for a key in the B-Tree starting from the
     * given node
     * Input: BTreeNode<T> node - the current node to search in
     * T key - the key to search for
     * Output: T - the key if found, null otherwise
     */
    private T search(BTreeNode<T> node, T key) {
        // Find the first key greater than or equal to the given key
        int keyIndex = 0;
        while (keyIndex < node.getNumberOfKeys() && key.compareTo(node.getKey(keyIndex)) > 0) {
            keyIndex++;
        }
        // Check if found key is equal, return if so
        if (keyIndex < node.getNumberOfKeys() && key.compareTo(node.getKey(keyIndex)) == 0) {
            return node.getKey(keyIndex);
        }
        // Otherwise, if leaf, cannot progress further down and key doesn't exist,
        // return null
        else if (node.isLeaf()) {
            return null;
        }
        // Otherwise, recursively search the appropriate child node
        else {
            return search(node.getChild(keyIndex), key);
        }
    }

    /*
     * Function: splits a full child node of the given parent node at the specified
     * index
     * Input: BTreeNode<T> parent - the parent node
     * int childIndex - the index of the child to split
     * Output: none
     */
    private void splitChild(BTreeNode<T> parent, int childIndex) {
        // Get the full child node to split
        BTreeNode<T> fullChild = parent.getChild(childIndex);
        // Create a new node to hold the keys and children of the full child
        BTreeNode<T> newChild = new BTreeNode<>(minimumDegree, fullChild.isLeaf());
        newChild.numberOfKeys = minimumDegree - 1;

        // Move the last t - 1 keys from full child to new child
        for (int j = 0; j < minimumDegree - 1; j++) {
            newChild.keys[j] = fullChild.getKey(minimumDegree + j);
            fullChild.keys[minimumDegree + j] = null;
        }
        // If full child is not a leaf, move the last t children from full child to new
        // child
        if (!fullChild.isLeaf()) {
            for (int j = 0; j < minimumDegree; j++) {
                newChild.children[j] = fullChild.getChild(minimumDegree + j);
                fullChild.children[minimumDegree + j] = null;
            }
        }
        // Update full child number of keys
        fullChild.numberOfKeys = minimumDegree - 1;

        // Shift parent's children to make space for new child
        for (int j = parent.getNumberOfKeys(); j >= childIndex + 1; j--) {
            parent.children[j + 1] = parent.getChild(j);
        }
        // Insert new child into parent's children
        parent.children[childIndex + 1] = newChild;

        // Shift parent's keys to make space for median key from full child
        for (int j = parent.getNumberOfKeys() - 1; j >= childIndex; j--) {
            parent.keys[j + 1] = parent.getKey(j);
        }
        // Move median key to parent
        parent.keys[childIndex] = fullChild.keys[minimumDegree - 1];
        // Update parent's number of keys
        parent.numberOfKeys++;
    }

    /*
     * Function: inserts a key into the B-Tree if it doesn't already exist
     * Input: T key - the key to insert
     * Output: boolean - true if the key was inserted, false if it already exists
     */
    public boolean insert(T key) {
        if (search(key) != null) {
            return false;
        }

        if (root.isFull()) {
            BTreeNode<T> newRoot = new BTreeNode<>(minimumDegree, false);
            newRoot.children[0] = root;
            splitChild(newRoot, 0);
            root = newRoot;
        }
        insertNonFull(root, key);
        return true;
    }

    /*
     * Function: inserts a key into a node that is not full, if the node is a
     * leaf the key is placed in sorted order, otherwise the correct child is
     * found (splitting it first if full) and the insert continues down
     * Input: BTreeNode<T> node - the non-full node to insert into
     * T key - the key to insert
     * Output: none
     */
    private void insertNonFull(BTreeNode<T> node, T key) {
        // Start at last key of the node
        int keyIndex = node.getNumberOfKeys() - 1;
        if (node.isLeaf()) {
            // Shift keys larger than key right one to make room for insert
            while (keyIndex >= 0 && key.compareTo(node.getKey(keyIndex)) < 0) {
                node.keys[keyIndex + 1] = node.keys[keyIndex];
                keyIndex--;
            }
            // Place key in gap and update keyCount
            node.keys[keyIndex + 1] = key;
            node.numberOfKeys++;
        } else {
            // find child the key belongs in
            while (keyIndex >= 0 && key.compareTo(node.getKey(keyIndex)) < 0) {
                keyIndex--;
            }
            keyIndex++;
            // split child if full
            if (node.children[keyIndex].isFull()) {
                splitChild(node, keyIndex);
                // median moved up, go right one if key larger
                if (key.compareTo(node.getKey(keyIndex)) > 0) {
                    keyIndex++;
                }
            }
            // continue insertion with child
            insertNonFull(node.children[keyIndex], key);
        }
    }

    /*
     * Function: returns the root node of the B-Tree, used to draw the tree
     * Input: none
     * Output: BTreeNode<T> - the root node (never null, may have 0 keys)
     */
    public BTreeNode<T> getRoot() {
        return root;
    }

    /*
     * Function: returns every key in the B-Tree in sorted order
     * Input: none
     * Output: List<T> - all keys, smallest to largest
     */
    public List<T> inOrder() {
        List<T> result = new ArrayList<>();
        inOrder(root, result);
        return result;
    }

    /*
     * Function: recursively adds the keys of a subtree to a list in sorted order,
     * visiting each child before the key to its right
     * Input: BTreeNode<T> node - the root of the subtree to visit
     * List<T> sortedKeys - the list keys are added to
     * Output: none
     */
    private void inOrder(BTreeNode<T> node, List<T> result) {
        for (int keyIndex = 0; keyIndex < node.getNumberOfKeys(); keyIndex++) {
            if (!node.isLeaf()) {
                inOrder(node.children[keyIndex], result);
            }
            result.add(node.keys[keyIndex]);
        }
        if (!node.isLeaf()) {
            inOrder(node.children[node.getNumberOfKeys()], result);
        }
    }
}
