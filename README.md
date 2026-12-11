## Parallel Triangle Counting

This project implements exact triangle counting in undirected graphs using OpenMP.

Two adjacency-list intersection strategies are implemented:
- Merge-based intersection
- Binary Search intersection

Both sequential and parallel implementations are provided.

## Graph Representation

Graphs are stored using Compressed Sparse Row (CSR) representation.

## Compilation

The program can be compiled using GCC with OpenMP support:

gcc -O3 -fopenmp parallelTriaCounting.c -o triangles

## Execution

Run the program by providing the input graph file:

./triangles graph.txt

## Scheduling

The OpenMP scheduling policy can be selected using the `OMP_SCHEDULE` environment variable.

## Author

Alessandro De Stefani
