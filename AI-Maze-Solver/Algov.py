from maze import maze, start, goal, get_neighbors, directions
from collections import deque
import time

def reconstruct_path(parent, goal):
    path = []
    current = goal

    while current is not None:
        path.append(current)
        current = parent[current]

    path.reverse()
    return path



def make_result(path, visited_order, execution_time):

    found = bool(path)

    return {
        "visited_order": visited_order,
        "path": path,
        "found": found,
        "execution_time": execution_time,
        "visited_count": len(visited_order),
        "path_length": len(path) - 1 if found else 0
    }


def bfs(maze, start, goal):
    start_time = time.perf_counter()
    queue = deque([start])
    visited = {start}
    parent = {start: None}
    visited_order = []

    while queue:
        current = queue.popleft()
        visited_order.append(current)

        if current == goal:

         path = reconstruct_path(parent, goal)
         execution_time = time.perf_counter() - start_time
         return make_result(path, visited_order, execution_time)
    
        for neighbor in get_neighbors(maze, current):
            if neighbor not in visited:
                visited.add(neighbor)
                parent[neighbor] = current
                queue.append(neighbor)

    execution_time = time.perf_counter() - start_time
    return make_result([], visited_order, execution_time)



def dfs(maze, start, goal):
    start_time = time.perf_counter()
    stack = [start]
    visited = {start}
    parent = {start: None}
    visited_order = []

    while stack:
        current = stack.pop()
        visited_order.append(current)

        if current == goal:
         path = reconstruct_path(parent, goal)
         execution_time = time.perf_counter() - start_time
         return make_result(path, visited_order, execution_time)

        for neighbor in reversed(get_neighbors(maze, current)):
            if neighbor not in visited:
                visited.add(neighbor)
                parent[neighbor] = current
                stack.append(neighbor)

    execution_time = time.perf_counter() - start_time

    return make_result([], visited_order, execution_time)



if __name__ == "__main__":

    for name, search in (("BFS", bfs), ("DFS", dfs)):

        result = search(maze, start, goal)

        print(f"\n========== {name} Results ==========")
        print("Found:", result["found"])
        print("Execution Time:", result["execution_time"], "seconds")
        print("Visited Count:", result["visited_count"])
        print("Path Length:", result["path_length"])
        print("Path:", result["path"])
        print("Visited Order:", result["visited_order"])