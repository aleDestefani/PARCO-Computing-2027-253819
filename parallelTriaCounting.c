#include <stdio.h>
#include <stdlib.h>

#include <omp.h>

typedef struct
{
    int u;
    int v;
} Edge;

int compare_edges(const void* a, const void* b)
{
    const Edge* edge_a = (const Edge*)a;
    const Edge* edge_b = (const Edge*)b;

    if (edge_a->u < edge_b->u)
        return -1;

    if (edge_a->u > edge_b->u)
        return 1;

    if (edge_a->v < edge_b->v)
        return -1;

    if (edge_a->v > edge_b->v)
        return 1;

    return 0;
}

int binary_search(int *col_idx, int left, int right, int target)
{
    while (left < right)
    {
        int mid = left + (right - left) / 2;

        if (col_idx[mid] == target)
        {
            return 1;  // Element found
        }
        else if (col_idx[mid] < target)
        {
            left = mid + 1;
        }
        else
        {
            right = mid;
        }
    }

    return 0;  // Element not found
}

long long int count_triangles_binary_sequential(int unique_edges, Edge* graph, int* row_ptr, int* col_idx)
{
    long long int c = 0;

    for (int e = 0; e < unique_edges; ++e)
    {
        int u = graph[e].u;
        int v = graph[e].v;

        // Neighbor lists of u and v
        int start_u = row_ptr[u];
        int end_u = row_ptr[u + 1];

        int start_v = row_ptr[v];
        int end_v = row_ptr[v + 1];

        // Find the shorter and the longest list
        int short_start, short_end;
        int long_start, long_end;

        if ((end_u - start_u) <= (end_v - start_v))
        {
            short_start = start_u;
            short_end = end_u;

            long_start = start_v;
            long_end = end_v;
        }
        else
        {
            short_start = start_v;
            short_end = end_v;

            long_start = start_u;
            long_end = end_u;
        }

        // Search every element of the shorter list
        // inside the longer list
        for (int i = short_start; i < short_end; ++i)
        {
            int w = col_idx[i];

            if (w > v)
            {
                if (binary_search(col_idx, long_start, long_end, w))
                {
                    ++c;
                }
            }
        }
    }

    return c;
}

long long int count_triangles_binary_parallel(
    int unique_edges,
    Edge* graph,
    int* row_ptr,
    int* col_idx)
{
    long long int c = 0;

    #pragma omp parallel for reduction(+:c) schedule(runtime)
    for (int e = 0; e < unique_edges; ++e)
    {
        int u = graph[e].u;
        int v = graph[e].v;

        int start_u = row_ptr[u];
        int end_u = row_ptr[u + 1];

        int start_v = row_ptr[v];
        int end_v = row_ptr[v + 1];

        int short_start, short_end;
        int long_start, long_end;

        if ((end_u - start_u) <= (end_v - start_v))
        {
            short_start = start_u;
            short_end = end_u;
            long_start = start_v;
            long_end = end_v;
        }
        else
        {
            short_start = start_v;
            short_end = end_v;
            long_start = start_u;
            long_end = end_u;
        }

        for (int i = short_start; i < short_end; ++i)
        {
            int w = col_idx[i];

            if (w > v)
            {
                if (binary_search(col_idx, long_start, long_end, w))
                    ++c;
            }
        }
    }

    return c;
}

long long int count_triangles_parallel(int unique_edges, Edge* graph, int *row_ptr, int *col_idx)
{
	long long int c = 0;
	
	#pragma omp parallel for reduction(+:c) schedule(runtime)
	for(int e = 0; e < unique_edges; ++e)	//for all the edges
	{
		int u = graph[e].u;
		int v = graph[e].v;
		
		int i = row_ptr[u];
		int j = row_ptr[v];
		
		while(i < row_ptr[u+1] && j < row_ptr[v+1])
		{
			int a = col_idx[i];
			int b = col_idx[j];
			
			if(a == b)
			{
				//found a common neighbor:
				
				if(a > v)	//necessary to avoid counting more times the same triangle
				{
					++c;
				}
				
				++i;
				++j;
			}
			else if (a < b)
			{
				++i;
			}
			else
			{
				++j;
			}
		}
		
	}
	
	return c;
}

long long int count_triangles_sequential(int unique_edges, Edge* graph, int *row_ptr, int *col_idx)
{
	long long int c = 0;
	int u, v;	//temp values
	
	int i, j;	//needed for the pointers intersection
	
	for(int e = 0; e < unique_edges; ++e)	//for all the edges
	{
		u = graph[e].u;
		v = graph[e].v;
		
		i = row_ptr[u];
		j = row_ptr[v];
		
		while(i < row_ptr[u+1] && j < row_ptr[v+1])
		{
			int a = col_idx[i];
			int b = col_idx[j];
			
			if(a == b)
			{
				//found a common neighbor:
				
				if(a > v)	//necessary to avoid counting more times the same triangle
				{
					++c;
				}
				
				++i;
				++j;
			}
			else if (a < b)
			{
				++i;
			}
			else
			{
				++j;
			}
		}
		
	}
	
	return c;
}


int main(int argc, char *argv[])
{
	//omp_set_num_threads(8); //just for test on the local machine
	omp_set_dynamic(0);
	
	int u, v;
    int max_vertex = -1;	//negative so that it will be changed with a new value
    int num_edges = 0;

    // Open input file

    const char *filename = (argc > 1) ? argv[1] : "graph.txt";
	FILE* fp = fopen(filename, "r");

    if (fp == NULL)
    {
        printf("Error during the opening of graph.txt\n");
        return 1;
    }

    printf("File opened correctly\n");

    // First pass: count edges and find maximum vertex ID
    
    char line[256];

	while (fgets(line, sizeof(line), fp))
	{
	    if (line[0] == '#')
	        continue;
	
	    if (sscanf(line, "%d %d", &u, &v) == 2)
	    {
	        if (u < 0 || v < 0)
	        {
	            printf("Error: negative vertex ID\n");
	            fclose(fp);
	            return 1;
	        }
	
	        num_edges++;	//here we have for sure found an edge
	
	        if (u > max_vertex)
	        {
	            max_vertex = u;        	
			}
	
	        if (v > max_vertex)
	        {
	            max_vertex = v;        	
			}
	    }
	}

    if (num_edges == 0)  // Handle empty graph
    {
        printf("Number of triangles: 0\n");
        fclose(fp);
        return 0;
    }

    int n = max_vertex + 1;	// Number of vertices. We add 1 because we usually start with the 0 node

    printf("Number of vertices: %d\n", n);
    printf("Number of edges in input: %d\n", num_edges);

	//construct the degree array, and the other 2 arrays

	Edge* graph = malloc((size_t)num_edges * sizeof(Edge));	//I need the array of Edge struct just to build the other arrays

	if (graph == NULL)
	{
	    printf("Memory allocation error\n");
	    fclose(fp);
	    return 1;
	}
	
	rewind(fp);

	int e = 0;

	while (fgets(line, sizeof(line), fp))
	{
	    if (line[0] == '#')
	        continue;
	
	    if (sscanf(line, "%d %d", &u, &v) == 2)
	    {
	        if( u != v )	//if it is not a self loop
	    	{
	    		if(u < v)	//just ordering the arches
	    		{
		    		graph[e].u = u;
		        	graph[e].v = v;	
				}else
				{
					graph[e].u = v;
		        	graph[e].v = u;	
				}
	    		++e;
			}
		}
	}
    
    qsort(graph, e, sizeof(Edge), compare_edges);
    
    // Remove duplicate edges
	int unique_edges = 0;
	
	for (int i = 0; i < e; ++i)
	{
	    if (i == 0 || graph[i].u != graph[i-1].u || graph[i].v != graph[i-1].v)
	    {
	        graph[unique_edges] = graph[i];
	        unique_edges++;
	    }
	}
	
	e = unique_edges;
    
	int* degree = calloc((size_t)n, sizeof(int));
	
	if (degree == NULL) 
	{
	    printf("Memory allocation error\n");
	    return 1;
	}
	
	for(int i=0; i<unique_edges; ++i)
	{
		degree[graph[i].u]++;
		degree[graph[i].v]++;
	}
	
	/*
	
	printf("degree:\n");

	for (int i = 0; i < n; ++i)
	{
	    printf("%d ", degree[i]);
	}
	
	printf("\n");
	
	*/
	
	//construct of row_ptr
	
	int* row_ptr = calloc((size_t)(n+1), sizeof(int));	//calloc initialise the cells to 0

	if (row_ptr == NULL) 
	{
	    printf("Memory allocation error\n");
	    return 1;
	}

	for(int i=1; i<=n; ++i)	//for all the row_ptr cells, which have 1 extra cell
	{
		row_ptr[i] = row_ptr[i-1] + degree[i-1];
	}
	
	/*
	
	printf("row_ptr:\n");

	for (int i = 0; i <= n; ++i)
	{
	    printf("%d ", row_ptr[i]);
	}

	printf("\n");
	
	*/
	
	//build of col_idx
	
	int* col_idx = calloc((size_t)row_ptr[n], sizeof(int));
	
	if (col_idx == NULL) 
	{
	    printf("Memory allocation error\n");
	    return 1;
	}
	
	int* next = malloc((size_t)n * sizeof(int));

	if (next == NULL) 
	{
	    printf("Memory allocation error\n");
	    return 1;
	}
	
	for (int i = 0; i < n; ++i)
	{
	    next[i] = row_ptr[i];
	}
	
	
	for(int i=0; i<unique_edges; ++i)
	{
		col_idx[next[graph[i].u]] = graph[i].v;
		next[graph[i].u]++;
		
		col_idx[next[graph[i].v]] = graph[i].u;
		next[graph[i].v]++;
	}
	
	/*
	printf("col_idx:\n");

	for (int i = 0; i < row_ptr[n]; ++i)
	{
	    printf("%d ", col_idx[i]);
	}
	
	printf("\n");

	*/
	
	double t_parallel, t_sequential;
	
	double start = omp_get_wtime();
	
	long long int triangles_parallel =
    count_triangles_parallel(unique_edges, graph, row_ptr, col_idx);

	double end = omp_get_wtime();
	
	t_parallel = end - start;
	
	printf("Number of triangles in parallel: %lld\n", triangles_parallel);
	printf("Execution time: %f seconds\n", t_parallel);

	start = omp_get_wtime();
	
	long long int triangles_sequential =
    count_triangles_sequential(unique_edges, graph, row_ptr, col_idx);

	end = omp_get_wtime();
	
	t_sequential = end - start;
	
	printf("Number of triangles sequential: %lld\n", triangles_sequential);
	printf("Execution time: %f seconds\n", t_sequential);
	
	double start_binary = omp_get_wtime();

	long long int triangles_binary = count_triangles_binary_sequential(unique_edges, graph, row_ptr, col_idx);
	
	double end_binary = omp_get_wtime();
	
	double t_binary = end_binary - start_binary;
	
	printf("Number of triangles (Binary Search): %lld\n",
	       triangles_binary);
	
	printf("Binary Search execution time: %.9f seconds\n",
	       t_binary);
	       
	double start_binary_parallel = omp_get_wtime();

	long long int triangles_binary_parallel = count_triangles_binary_parallel(unique_edges, graph, row_ptr, col_idx);
	
	double end_binary_parallel = omp_get_wtime();
	
	double t_binary_parallel = end_binary_parallel - start_binary_parallel;
	
	printf("Binary Search Parallel: %lld\n", triangles_binary_parallel);
	printf("Binary Search Parallel time: %.9f seconds\n", t_binary_parallel);
	
	if (triangles_parallel == triangles_sequential &&
    triangles_sequential == triangles_binary &&
    triangles_binary == triangles_binary_parallel)
	{
	    printf("Correctness check: OK\n");
	}
	else
	{
	    printf("Correctness check: ERROR\n");
	}
	    
	if (t_parallel > 0.0)
	{
	    double speed_up = t_sequential / t_parallel;
	    printf("Speedup: %.6f\n", speed_up);
	}
	else
	{
	    printf("Speedup: not measurable\n");
	}
	
	printf("Number of threads: %d\n", omp_get_max_threads());

	fclose(fp);
	free(graph);
	free(degree);
	free(row_ptr);
	free(col_idx);
	free(next);

	return 0;
}

