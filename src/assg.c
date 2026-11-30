// Name: Nikash Naik
// CCID: nsnaik
// Lecture section: A1
// Instructor: Henry Tang
// Lab section: D02


#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#define INITIAL_CAPACITY 16
#define MAX_LINE  256



typedef struct Node {
    int x;
    int y;
    int g;               // Exact path cost from start to current node
    int h;               // Heuristic estimate cost from current node to end
    int f;               // Total estimated cost (f = g + h)
    struct Node *parent; // Pointer to parent node for reconstructing the path
} Node;

typedef struct {
    Node **data;        // Array of Node pointers
    int size;           // Current number of elements in the heap
    int capacity;       // Maximum capacity of the heap
} MinHeap;

typedef struct {
    Node **data;        // Array of Node pointers in the closed list
    int size;           // Current number of elements in the closed list
    int capacity;       // Maximum capacity of the closed list
} ClosedList;

typedef struct {
    int x;
    int y;
    int w;
    int h;
} Wall;

Node *create_node(int x, int y, int g, int h, Node *parent);

void heap_init(MinHeap *heap);
void heap_insert(MinHeap *heap, Node *node);
Node *heap_extract_min(MinHeap *heap);
void heapify_up(MinHeap *heap, int index);
void heapify_down(MinHeap *heap, int index);
int heap_find(const MinHeap *heap, int x, int y);
void heap_decrease_key(MinHeap *heap, int index, int new_g, int new_h);
bool heap_is_empty(const MinHeap *heap);
void heap_free(MinHeap *heap);

void closed_list_init(ClosedList *list);
void closed_list_add(ClosedList *list, Node *node);
bool closed_list_contains(const ClosedList *list, int x, int y);
void closed_list_free(ClosedList *list);




Node *create_node(int x, int y, int g, int h, Node *parent) {
    Node *node = malloc(sizeof(Node));
    if (node == NULL) {
        return NULL;
    }
    node->x = x;
    node->y = y;
    node->g = g;
    node->h = h;
    node->f = g + h;
    node->parent = parent;
    return node;
}

void heap_init(MinHeap *heap) {
    heap->data = malloc(INITIAL_CAPACITY * sizeof(*heap->data));
    heap->size = 0;
    if (heap->data == NULL) {
        heap->capacity = 0;
        return;
    }
    heap->capacity = INITIAL_CAPACITY;
}

void closed_list_init(ClosedList *list) {
    list->data = malloc(INITIAL_CAPACITY * sizeof(*list->data));
    list->size = 0;
    if (list->data == NULL) {
        list->capacity = 0;
        return;
    }
    list->capacity = INITIAL_CAPACITY;
}

void heap_free(MinHeap *heap) {
    for (int i = 0; i < heap->size; i++) {
        free(heap->data[i]);
    }
    free(heap->data);
    heap->data = NULL;
    heap->size = 0;
    heap->capacity = 0;
}

void closed_list_free(ClosedList *list) {
    for (int i = 0; i < list->size; i++) {
        free(list->data[i]);
    }
    free(list->data);
    list->data = NULL;
    list->size = 0;
    list->capacity = 0;
}



void closed_list_add(ClosedList *list, Node *node) {
    if (node == NULL) {
        return;
    }
    if (list->size == list->capacity) {
        int new_capacity;
        if (list->capacity == 0) {
            new_capacity = INITIAL_CAPACITY;
        } else {
            new_capacity = list->capacity * 2;
        }
        Node **tmp = realloc(list->data, new_capacity * sizeof(*list->data));
        if (tmp == NULL) {
            return;
        }
        list->data = tmp;
        list->capacity = new_capacity;
    }
    list->data[list->size] = node;
    list->size = list->size + 1;
}

bool closed_list_contains(const ClosedList *list, int x, int y) {
    for (int i = 0; i < list->size; i++) {
        if (list->data[i]->x == x && list->data[i]->y == y) {
            return true;
        }
    }
    return false;
}

bool node_less(const Node *a, const Node *b) {
    if (a->f != b->f) {
        return a->f < b->f;
    }
    if (a->h != b->h) {
        return a->h < b->h;
    }
    if (a->x != b->x) {
        return a->x < b->x;
    }
    return a->y <  b->y;
}

void heap_swap(MinHeap *heap, int i, int j) {
    Node *temp = heap->data[i];
    heap->data[i] = heap->data[j];
    heap->data[j] = temp;
}

void heapify_up(MinHeap *heap, int index) {
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (!node_less(heap->data[index], heap->data[parent])) {
            break;
        }
        heap_swap(heap, index, parent);
        index = parent;
    }
}

void heap_insert(MinHeap *heap, Node *node) {
    if (node == NULL) {
        return;
    }
    if (heap->size == heap->capacity) {
        int new_capacity;
        if (heap->capacity == 0) {
            new_capacity = INITIAL_CAPACITY;
        } else {
            new_capacity = heap->capacity * 2;
        }
        Node **tmp = realloc(heap->data, new_capacity * sizeof(*heap->data));
        if (tmp == NULL) {
            return;
        }
        heap->data = tmp;
        heap->capacity = new_capacity;
    }
    heap->data[heap->size] = node;
    heap->size++;
    heapify_up(heap, heap->size - 1);
}

void heapify_down(MinHeap *heap, int index) {
    while (true) {
        int left = 2 * index + 1;
        int right = 2 * index + 2;
        int best = index;

        if (left < heap->size && node_less(heap->data[left], heap->data[best])) {
            best = left;
        }
        if (right < heap->size && node_less(heap->data[right], heap->data[best])) {
            best = right;
        }
        if (best == index) {
            break;
        }
        heap_swap(heap, index, best);
        index = best;
    }
}

Node *heap_extract_min(MinHeap *heap) {
    if (heap->size <= 0) {
        return NULL;
    }
    Node *min = heap->data[0];
    heap->data[0] = heap->data[heap->size - 1];
    heap->size--;
    heapify_down(heap, 0);
    return min;
}

int heap_find(const MinHeap *heap, int x, int y) {
    for (int i = 0; i < heap->size; i++) {
        if (heap->data[i]->x == x && heap->data[i]->y == y) {
            return i;
        }
    }
    return -1;
}

void heap_decrease_key(MinHeap *heap, int index, int new_g, int new_h) {
    if (index < 0 || index >= heap->size) {
        return;
    }
    Node *node = heap->data[index];
    node->g = new_g;
    node->h = new_h;
    node->f = new_g + new_h;
    heapify_up(heap, index);
}

bool heap_is_empty(const MinHeap *heap) {
    return heap->size == 0;
}


bool is_blank(const char *line) {
    while (*line != '\0') {
        if (*line != ' ' && *line != '\t') {
            return false;
        }
        line++;
    }
    return true;
}


typedef struct {
    Wall *data;
    int size;
    int capacity;
} WallList;


void wall_list_init(WallList *list) {
    list->data = malloc(INITIAL_CAPACITY * sizeof(*list->data));
    list->size = 0;
    if (list->data == NULL) {
        list->capacity = 0;
        return;
    }
    list->capacity = INITIAL_CAPACITY;

    
}


void wall_list_add(WallList *list, Wall wall) {
    if (list->size == list->capacity) {
        int new_capacity;
        if (list->capacity == 0) {
            new_capacity = INITIAL_CAPACITY;
        } else {
            new_capacity = list->capacity * 2;
        }
        Wall *tmp = realloc(list->data, new_capacity * sizeof(*list->data));
        if (tmp == NULL) {
            return;
        }
        list->data = tmp;
        list->capacity = new_capacity;
    }
    list->data[list->size] = wall;
    list->size = list->size + 1;
}


void wall_list_free(WallList *list) {
    free(list->data);
    list->data = NULL;
    list->size = 0;
    list->capacity = 0;
}


typedef struct {
    bool *blocked;  
    int min_x;
    int min_y;
    int width;
    int height;
} Grid;



bool grid_init(Grid *grid, int min_x, int min_y, int width, int height) {
    grid->min_x = min_x;
    grid->min_y = min_y;
    grid->width = width;
    grid->height = height;
    grid->blocked = calloc((size_t)width * height, sizeof(bool));
    return grid->blocked != NULL;
}

int grid_index(const Grid *grid, int x, int y) {
    int row = y - grid->min_y;
    int column = x - grid->min_x;
    return row * grid->width + column;
}


bool grid_in_bounds(const Grid *grid, int x, int y) {
    return x >= grid->min_x && x <= grid->min_x + grid->width - 1 &&
           y >= grid->min_y && y <= grid->min_y + grid->height - 1;
}


bool grid_is_blocked(const Grid *grid, int x, int y) {
    return grid->blocked[grid_index(grid, x, y)];
}

void grid_mark_walls(Grid *grid, const WallList *walls) {
    for (int i = 0; i < walls->size; i++) {
        Wall w = walls->data[i];
        for (int dy = 0; dy < w.h; dy++) {
            for (int dx = 0; dx < w.w; dx++) {
                grid->blocked[grid_index(grid, w.x + dx, w.y + dy)] = true;
            }
        }
    }
}

// TODO 9: free blocked, then NULL it.
void grid_free(Grid *grid) {
    free(grid->blocked);
    grid->blocked = NULL;
}


// TODO 10: |x1 - x2| + |y1 - y2|
int manhattan(int x1, int y1, int x2, int y2) {
    return 0;
}


// Runs the search and prints one time-step block per iteration.
// Returns the goal Node on success (still owned by closed_list, so do NOT
// free it here), or NULL if the search failed.
Node *run_search(const Grid *grid, MinHeap *open_list, ClosedList *closed_list,
                 int start_x, int start_y, int end_x, int end_y) {

    // TODO 11: create the start node -- g = 0, h = manhattan(start, end),
    //          parent = NULL -- and heap_insert it.

    // TODO 12: loop while the open list is not empty:
    //
    //   a. heap_extract_min
    //   b. closed_list_add it, and printf("(%d, %d)\n", ...)
    //   c. if it is the goal: printf("G\n") and return it
    //   d. otherwise expand neighbours in this exact order --
    //        left (x-1, y), right (x+1, y), top (x, y+1), bottom (x, y-1)
    //      and for each one:
    //        - skip it if not grid_in_bounds, or grid_is_blocked,
    //          or closed_list_contains
    //        - tentative_g = current->g + 1
    //        - idx = heap_find(open_list, nx, ny)
    //            if idx >= 0 and tentative_g < that node's g:
    //                heap_decrease_key(open_list, idx, tentative_g, its h)
    //                AND set that node's parent to current
    //                (decrease_key does not touch parent -- check it)
    //            if idx < 0:
    //                create_node(nx, ny, tentative_g, h, current)
    //                then heap_insert it
    //      Only call create_node once every skip-check above has passed.
    //      A node you malloc and then discard is a leak with no warning.
    //   e. after expanding: if heap_is_empty, printf("F\n") and stop;
    //      otherwise printf("P\n") and continue the loop.

    return NULL;
}


// ===========================================================================
//  STAGE 4 - Path output
// ===========================================================================

// TODO 13: walk goal->parent to count the path length. malloc an array of
//          that many Node* . Walk the chain again filling the array from
//          the back, so index 0 ends up holding the start node. Then
//          printf("Path:\n") and print the coordinates space-separated.
//          Free the array. Do NOT free the nodes -- closed_list owns them.
void print_path(Node *goal) {

}

int min_int(int a, int b) {
    if (a < b) {
        return a;
    }
    return b;
}

int max_int(int a, int b) {
    if (a > b) {
        return a;
    }
    return b;
}
// ===========================================================================
//  MAIN
// ===========================================================================

int main(void) {
    char line[MAX_LINE];
    int start_x, start_y, end_x, end_y;
    WallList walls;

    wall_list_init(&walls);
    printf("Start:\n");
    fgets(line, sizeof(line), stdin);
    sscanf(line, " ( %d , %d )", &start_x, &start_y);
    printf("(%d, %d)\n", start_x, start_y);
   
    int min_int(int a, int b);
    int max_int(int a, int b);
    
    printf("End:\n");
    fgets(line, sizeof(line), stdin);
    sscanf(line, " ( %d , %d )", &end_x, &end_y);
    printf("(%d, %d)\n", end_x, end_y);

    printf("Walls:\n");
    while (fgets(line, sizeof(line), stdin) != NULL) {
        if (strncmp(line, "done", 4) == 0) {
            printf("done\n");
            break;
        }
        Wall wall;
        if (sscanf(line, " ( %d , %d ) , %d , %d",
                   &wall.x, &wall.y, &wall.w, &wall.h) == 4) {
            printf("(%d, %d), %d, %d\n", wall.x, wall.y, wall.w, wall.h);
            wall_list_add(&walls, wall);
        }
    }

    int min_x = min_int(start_x, end_x);
    int max_x = max_int(start_x, end_x);
    int min_y = min_int(start_y, end_y);
    int max_y = max_int(start_y, end_y);

    for (int i = 0; i < walls.size; i++) {
        Wall w = walls.data[i];
        min_x = min_int(min_x, w.x);
        max_x = max_int(max_x, w.x + w.w - 1);
        min_y = min_int(min_y, w.y);
        max_y = max_int(max_y, w.y + w.h - 1);
    }

    int width = max_x - min_x + 1;
    int height = max_y - min_y + 1;

    printf("SW Corner:\n(%d, %d), %d, %d\n", min_x, min_y, width, height);
    printf("Start Search:\n");  

    // TODO 16: grid_init, then grid_mark_walls.

    // TODO 17: heap_init, closed_list_init, then run_search.

    // TODO 18: if run_search returned non-NULL, print_path on it.
    //          Must happen BEFORE anything frees the nodes.

    // TODO 19: cleanup -- heap_free, closed_list_free, grid_free,
    //          wall_list_free. Every malloc in this program has exactly
    //          one matching free.

    return 0;
}
