package src.hospital.datastructures;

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

    // Methods
    // insert, split, search, insertnonfull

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
        int keyIndex = 0;
        while (keyIndex < node.getNumberOfKeys() && key.compareTo(node.getKey(keyIndex)) > 0) {
            keyIndex++;
        }
        if (keyIndex < node.getNumberOfKeys() && key.compareTo(node.getKey(keyIndex)) == 0) {
            return node.getKey(keyIndex);
        } else if (node.isLeaf()) {
            return null;
        } else {
            return search(node.getChild(keyIndex), key);
        }
    }

}
