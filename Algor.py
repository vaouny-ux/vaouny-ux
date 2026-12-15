from maze import maze, start, goal, get_neighbors, directions
import heapq
from itertools import count
from time import perf_counter


def manhattan(position, target):
    """Estimate the distance using up/down/left/right moves."""
    return abs(position[0] - target[0]) + abs(position[1] - target[1])


def build_path(parent, current):
    """Follow parent links from the goal back to the start."""
    path = [current]
    while current in parent:
        current = parent[current]
        path.append(current)
    path.reverse()
    return path


def make_result(visited_order, path, started_at):
    """Build the same result format for the maze search algorithms."""
    found = bool(path)
    return {
        "visited_order": visited_order,
        "path": path,
        "found": found,
        "execution_time": perf_counter() - started_at,
        "visited_count": len(visited_order),
        "path_length": len(path) - 1 if found else 0,
    }


def greedy_search(maze, start, goal):
    """Return Greedy Best-First Search results in the shared six-field format."""
    started_at = perf_counter()
    tie_breaker = count()
    frontier = [(manhattan(start, goal), next(tie_breaker), start)]
    parent = {}
    discovered = {start}
    expanded = set()
    visited_order = []

    while frontier:
        _, _, current = heapq.heappop(frontier)
        if current in expanded:
            continue
        expanded.add(current)
        visited_order.append(current)

        if current == goal:
            path = build_path(parent, goal)
            return make_result(visited_order, path, started_at)

        for neighbor in get_neighbors(maze, current):
            if neighbor in discovered:
                continue

            discovered.add(neighbor)
            parent[neighbor] = current
            heapq.heappush(
                frontier,
                (manhattan(neighbor, goal), next(tie_breaker), neighbor),
            )

    return make_result(visited_order, [], started_at)


def a_star_search(maze, start, goal):
    """Return A* results using the shared six-field format."""
    started_at = perf_counter()
    tie_breaker = count()
    start_h = manhattan(start, goal)
    frontier = [(start_h, next(tie_breaker), 0, start)]
    parent = {}
    cost_so_far = {start: 0}
    expanded = set()
    visited_order = []

    while frontier:
        _, _, current_cost, current = heapq.heappop(frontier)
        if current in expanded or current_cost != cost_so_far.get(current):
            continue
        expanded.add(current)
        visited_order.append(current)

        if current == goal:
            path = build_path(parent, goal)
            return make_result(visited_order, path, started_at)

        for neighbor in get_neighbors(maze, current):
            new_cost = current_cost + 1
            if new_cost >= cost_so_far.get(neighbor, float("inf")):
                continue

            parent[neighbor] = current
            cost_so_far[neighbor] = new_cost
            estimate = new_cost + manhattan(neighbor, goal)
            heapq.heappush(
                frontier,
                (estimate, next(tie_breaker), new_cost, neighbor),
            )

    return make_result(visited_order, [], started_at)


if __name__ == "__main__":
    for name, search in (("Greedy", greedy_search), ("A*", a_star_search)):
        result = search(maze, start, goal)
        print(f"\n{name}")
        print("found:", result["found"])
        print("visited_count:", result["visited_count"])
        print("path_length:", result["path_length"])
        print("visited_order:", result["visited_order"])
