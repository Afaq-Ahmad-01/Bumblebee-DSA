# Smart Campus Assistant (DSA Complex Computing Problem)

Console program (the real project) + a display-only HTML viewer.
No STL containers, no library algorithms inside the modules. Only arrays, structs, pointers.

## Build and run
    g++ -std=c++17 -O2 -o smart_campus main.cpp
    ./smart_campus            # menu for M1..M6, evaluation, tests, export
    ./smart_campus --test     # 121 checks (input / expected / actual)
    ./smart_campus --eval     # counter-based evaluation tables
    ./smart_campus --export   # writes smart_campus_export.json

Open viewer.html in a browser. It replays the trace the C++ code exported.
It never runs algorithms. "Load" button lets you open a fresh export.
To refresh the built-in sample: run --export, then paste the JSON over the sample in viewer.html.

## Files
| File | Module | Who |
|---|---|---|
| common.h | counters, trace, strings, input, tables, JSON | everyone |
| m1_records.h | doubly linked list, 7 sorts, storage compare | Ismaeel/Zayan/Afaq - split as agreed |
| m2_desk.h | stacks (undo/redo), circular queue | |
| m3_lookup.h | linear/binary search, 3 hash tables | |
| m4_catalog.h | BST, traversals, hierarchy | |
| m5_map.h | graph, BFS, DFS, Dijkstra, Prim, Kruskal | |
| m6_huffman.h | min-heap, Huffman coding | |
| eval.h, tests.h, export.h, main.cpp | evaluation, tests, export, menus | |

## Complexity cheat sheet
| Thing | Cost |
|---|---|
| Bubble / insertion / selection | O(n^2) (bubble and insertion O(n) on sorted) |
| Shell (gaps n/2) | between O(n log n) and O(n^2) |
| Merge / heap | O(n log n) always |
| Quick (last pivot) | O(n log n) avg, O(n^2) on sorted input |
| Stack / queue push, pop | O(1) |
| Linear / binary search | O(n) / O(log n) |
| Hash (good load) | O(1) avg; chaining, linear probing, double hashing |
| BST | O(log n) balanced, O(n) skewed |
| BFS / DFS | O(V+E) with adjacency list |
| Dijkstra / Prim (array scan) | O(V^2) |
| Kruskal | O(E log E) sort + near O(1) union-find |
| Huffman | O(k log k) for k distinct characters |

## Honest notes
- Memory: at 15 buildings the adjacency list is NOT smaller in bytes than the matrix (about 920 vs 900). It wins as the graph grows: O(V+E) vs O(V^2). Say this in the viva.
- Quick sort with last-element pivot is slow on sorted input. That is expected, and the evaluation shows it.
- Sample data (40 students, 12 courses, 15 buildings, notice text) is in the load* functions. Replace with your own.

## Integrity
This is a reference to learn from. Before submitting, rewrite it in your own way or be able to explain every line (trace a sort or Dijkstra by hand). The viva and the integrity clause apply to your group.

## Keeping the GUI in sync
    ./update_gui.sh          # compile, test, export, rebuild viewer.html
    ./update_gui.sh watch    # does it again every time you save a .h/.cpp file
Then just refresh viewer.html in the browser. (viewer_template.html is the page without data; don't edit viewer.html by hand.)
