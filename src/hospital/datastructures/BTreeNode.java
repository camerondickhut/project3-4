package src.hospital.datastructures;

/*
 * Class: BTreeNode
 * Description: a single node of a B-Tree with minimum degree t. Each node
 * holds up to 2t - 1 sorted keys and, if internal, up to 2t children.
 * Every node except the root holds at least t - 1 keys.
 */
public class BTreeNode<T extends Comparable<T>> {
    protected T[] keys; // t-1 to 2t-1 keys
    protected BTreeNode<T>[] children; // t to 2t children, length will be 2t so that we don't need to pass t around
    protected int numberOfKeys; // Current number of keys stored in node
    protected boolean isLeaf; // True if leaf node, false otherwise

    /*
     * Function: constructor for BTreeNode class, creates an empty node with
     * room for 2t - 1 keys and 2t children
     * Input: int minimumDegree - the B-Tree's minimum degree t (t >= 2)
     * boolean isLeaf - true if the node is a leaf, false otherwise
     * Output: none
     */
    @SuppressWarnings({ "unchecked", "rawtypes" })
    public BTreeNode(int minimumDegree, boolean isLeaf) {
        this.isLeaf = isLeaf;
        this.keys = (T[]) new Comparable[2 * minimumDegree - 1];
        this.children = (BTreeNode<T>[]) new BTreeNode[2 * minimumDegree];
        this.numberOfKeys = 0;
    }

    /*
     * Function: checks if node is full (has 2t - 1 keys, taking up the entire keys
     * array)
     * Input: none
     * Output: boolean - true if the node is full, false otherwise
     */
    public boolean isFull() {
        return numberOfKeys == keys.length;
    }

    /*
     * Function: checks if node is leaf (has no children)
     * Input: none
     * Output: boolean - true if the node is a leaf, false otherwise
     */
    public boolean isLeaf() {
        return isLeaf;
    }

    /*
     * Function: getters for BTreeNode class
     * Input: none
     * Output: attributes of the BTreeNode object
     */
    public int getNumberOfKeys() {
        return numberOfKeys;
    }

    /*
     * Function: returns the key at the given index
     * Input: int index - position of the key (0 to numberOfKeys - 1)
     * Output: T - the key, throws IndexOutOfBoundsException if index is invalid
     */
    public T getKey(int index) {
        if (index < 0 || index >= numberOfKeys) {
            throw new IndexOutOfBoundsException("Index out of bounds for keys array.");
        }
        return keys[index];
    }

    /*
     * Function: returns the child at the given index, check isLeaf() first
     * Input: int index - position of the child (0 to numberOfKeys)
     * Output: BTreeNode<T> - the child node, throws IllegalStateException if
     * this node is a leaf or IndexOutOfBoundsException if index is invalid
     */
    public BTreeNode<T> getChild(int index) {
        if (isLeaf()) {
            throw new IllegalStateException("Leaf nodes do not have children.");
        }
        if (index < 0 || index > numberOfKeys) {
            throw new IndexOutOfBoundsException("Index out of bounds for children array.");
        }
        return children[index];
    }
}
