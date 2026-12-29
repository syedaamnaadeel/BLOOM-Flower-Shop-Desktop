// Data structures from the CS-212 lab manual, written by hand (no STL containers)
#pragma once
#include <string>
#include <utility>

const int FLOWERS = 14;
struct Flower { std::string name; int price; const char* color; int petals; };

// Lab 1: array of structures
inline Flower flowers[FLOWERS] = {
 {"Red Rose",250,"#c9184a",8},{"Pink Rose",230,"#f27aa5",8},{"White Rose",230,"#e9e2ef",8},{"Tulip",300,"#ff6b6b",3},
 {"Sunflower",280,"#f6b700",18},{"Lily",400,"#f4a6c8",6},{"Daisy",120,"#ffffff",16},{"Orchid",550,"#9d4edd",5},
 {"Carnation",150,"#e5598b",14},{"Peony",600,"#f59ac0",11},{"Baby's Breath",100,"#dfe8f5",10},{"Lavender",180,"#8b6fc9",12},
 {"Hydrangea",450,"#6c8ee8",13},{"Gerbera",200,"#ff8c42",20}};

// Lab 4: bubble sort on an index array (by name or by price)
inline void bubbleSort(int a[], int n, bool byPrice) {
    for (int pass = 0; pass < n - 1; pass++) {
        bool swapped = false;
        for (int i = 0; i < n - 1 - pass; i++) {
            const Flower &x = flowers[a[i]], &y = flowers[a[i+1]];
            if (byPrice ? x.price > y.price : x.name > y.name) { std::swap(a[i], a[i+1]); swapped = true; }
        }
        if (!swapped) break;
    }
}
// Lab 5: binary search for an exact name in a name-sorted index array
inline int binarySearch(const int a[], int n, const std::string& name) {
    int low = 0, high = n - 1;
    while (low <= high) {
        int mid = (low + high) / 2;
        if (flowers[a[mid]].name == name) return a[mid];
        if (flowers[a[mid]].name < name) low = mid + 1; else high = mid - 1;
    }
    return -1;
}

// Lab 6: singly linked list used as the cart
struct Order { int qty[FLOWERS] = {0}; int total = 0; std::string customer, area; };
struct Node { Order data; Node* next; };
struct LinkedList {
    Node* head = nullptr;
    void insertEnd(const Order& o) { Node** p = &head; while (*p) p = &(*p)->next; *p = new Node{o, nullptr}; }
    void removeAt(int i) { Node** p = &head; while (*p && i-- > 0) p = &(*p)->next;
        if (*p) { Node* dead = *p; *p = dead->next; delete dead; } }
    void clear() { while (head) removeAt(0); }
    ~LinkedList() { clear(); }
};
// Lab 7: array stack, used for Undo in the bouquet builder
struct Stack {
    int items[200]; int top = -1;
    bool push(int v) { if (top == 199) return false; items[++top] = v; return true; }
    bool pop(int& v) { if (top < 0) return false; v = items[top--]; return true; }
};
// Lab 8: circular array queue of orders (first come, first served)
struct Queue {
    static const int N = 20; Order items[N]; int front = 0, count = 0;
    bool enqueue(const Order& o) { if (count == N) return false; items[(front + count++) % N] = o; return true; }
    bool dequeue() { if (!count) return false; front = (front + 1) % N; count--; return true; }
    const Order& at(int i) const { return items[(front + i) % N]; }
};
// Labs 9-11: binary search tree of flowers by price; in-order traversal
struct TreeNode { int id; TreeNode *left = nullptr, *right = nullptr; };
inline void insert(TreeNode*& root, int id) {
    if (!root) root = new TreeNode{id};
    else insert(flowers[id].price < flowers[root->id].price ? root->left : root->right, id);
}
inline void inorder(TreeNode* r, int out[], int& n) { if (!r) return; inorder(r->left, out, n); out[n++] = r->id; inorder(r->right, out, n); }

// Labs 12-13: delivery areas as a graph (adjacency matrix), BFS finds the fewest stops
const int AREAS = 6;
inline const char* areaNames[AREAS] = {"BLOOM Shop (University Road)","Gulshan","Johar","Nazimabad","Saddar","Clifton"};
inline const int roads[AREAS][AREAS] = {{0,1,1,0,0,0},{1,0,1,1,0,0},{1,1,0,0,0,0},{0,1,0,0,1,0},{0,0,0,1,0,1},{0,0,0,0,1,0}};
inline int stopsTo(int target) {
    int dist[AREAS], q[AREAS], front = 0, rear = 0;
    for (int i = 0; i < AREAS; i++) dist[i] = -1;
    dist[0] = 0; q[rear++] = 0;
    while (front < rear) { int u = q[front++];
        for (int v = 0; v < AREAS; v++) if (roads[u][v] && dist[v] < 0) { dist[v] = dist[u] + 1; q[rear++] = v; } }
    return dist[target];
}
inline int discountPercent(int n) { return n >= 10 ? 15 : n >= 8 ? 12 : n >= 5 ? 8 : n >= 3 ? 5 : 0; }
