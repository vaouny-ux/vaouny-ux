from Algov import bfs, dfs
from Algor import a_star_search, greedy_search
from maze import maze, start, goal


ALGORITHMS = {
    "BFS": bfs,
    "DFS": dfs,
    "Greedy": greedy_search,
    "A*": a_star_search,
}


class AIAnimator:
    """
    Handles AI Maze Solving animation & results rendering on top of main.py's canvas.

    Kept in a dedicated module so main.py only needs to initialize it once and call:
      - start(algo_name)
      - stop()
      - reset()
      - draw_overlay()
    """

    def __init__(self, root, canvas, layout_getter, stats_updater, on_victory, bunny_image):
        self.root = root
        self.canvas = canvas
        self.get_layout = layout_getter
        self.update_stats = stats_updater
        self.on_victory = on_victory
        self.bunny_image = bunny_image

        self._job = None
        self._running = False
        self._phase = "idle"  

        self._algo_name = ""
        self._visited_order = []
        self._path = []
        self._result = None

        self._visited_idx = 0
        self._path_idx = 0
        self._bunny_idx = 0

        self._explored_cells = []
        self._current_cell = None
        self._path_cells = []
        self._bunny_cell = None

    def is_running(self):
        return self._running

    def is_bunny_moving(self):
        return self._bunny_cell is not None

    def stop(self):
        self._running = False
        if self._job is not None:
            try:
                self.root.after_cancel(self._job)
            except Exception:
                pass
            self._job = None

    def reset(self):
        self.stop()
        self._phase = "idle"
        self._algo_name = ""
        self._visited_order = []
        self._path = []
        self._result = None
        self._visited_idx = 0
        self._path_idx = 0
        self._bunny_idx = 0
        self._explored_cells = []
        self._current_cell = None
        self._path_cells = []
        self._bunny_cell = None
        self.canvas.delete("ai_overlay")

    def start(self, algo_name):
        self.reset()

        algo_fn = ALGORITHMS.get(algo_name)
        if algo_fn is None:
            self.update_stats(
                status_text=f"Unknown algorithm: {algo_name}",
                status_color="#E53935",
                path_text="Path Length: -",
                visited_text="Visited Nodes: -",
            )
            return

        self._algo_name = algo_name
        self._result = algo_fn(maze, start, goal)
        self._visited_order = list(self._result.get("visited_order", []))
        self._path = list(self._result.get("path", []))

        self._running = True
        self._phase = "exploring"

        exec_ms = self._result.get("execution_time", 0.0) * 1000.0
        self.update_stats(
            status_text=f"{algo_name}: Exploring...",
            status_color="#4E663B",
            path_text="Path Length: ...",
            visited_text=f"Visited Nodes: 0 / {len(self._visited_order)} ({exec_ms:.2f} ms)",
        )
        self._step_explore()

    def _cell_center(self, cell):
        maze_x, maze_y, cell_size = self.get_layout()
        r, c = cell
        cx = maze_x + c * cell_size + cell_size / 2
        cy = maze_y + r * cell_size + cell_size / 2
        return cx, cy, cell_size

    def _step_explore(self):
        if not self._running or self._phase != "exploring":
            return

        total = len(self._visited_order)
        if self._visited_idx < total:
            
            batch = 2 if total <= 200 else 3
            end_idx = min(total, self._visited_idx + batch)
            while self._visited_idx < end_idx:
                cell = self._visited_order[self._visited_idx]
                self._explored_cells.append(cell)
                self._current_cell = cell
                self._visited_idx += 1

            exec_ms = self._result.get("execution_time", 0.0) * 1000.0
            self.update_stats(
                status_text=f"{self._algo_name}: Exploring...",
                status_color="#4E663B",
                path_text="Path Length: ...",
                visited_text=f"Visited Nodes: {self._visited_idx} / {total} ({exec_ms:.2f} ms)",
                redraw=False,
            )
            self.draw_overlay()
            self._job = self.root.after(18, self._step_explore)
            return

        
        self._current_cell = None
        if not self._result.get("found") or not self._path:
            self._phase = "done"
            self._running = False
            self.update_stats(
                status_text=f"{self._algo_name}: No Path Found!",
                status_color="#E53935",
                path_text="Path Length: 0",
                visited_text=f"Visited Nodes: {self._result.get('visited_count', 0)}",
            )
            return

        self._phase = "path"
        self._path_idx = 0
        self.update_stats(
            status_text=f"{self._algo_name}: Drawing Path...",
            status_color="#4E663B",
            path_text=f"Path Length: {self._result.get('path_length', 0)}",
            visited_text=f"Visited Nodes: {self._result.get('visited_count', 0)}",
        )
        self._step_path()

    def _step_path(self):
        if not self._running or self._phase != "path":
            return

        total_path = len(self._path)
        if self._path_idx < total_path:
            batch = 2 if total_path > 80 else 1
            end_idx = min(total_path, self._path_idx + batch)
            while self._path_idx < end_idx:
                self._path_cells.append(self._path[self._path_idx])
                self._path_idx += 1

            self.draw_overlay()
            self._job = self.root.after(18, self._step_path)
            return

    
        self._phase = "moving"
        self._bunny_idx = 0
        self._bunny_cell = self._path[0]
        exec_ms = self._result.get("execution_time", 0.0) * 1000.0
        self.update_stats(
            status_text=f"{self._algo_name}: Bunny on the way!",
            status_color="#4E663B",
            path_text=f"Path Length: {self._result.get('path_length', 0)}",
            visited_text=f"Visited Nodes: {self._result.get('visited_count', 0)} ({exec_ms:.2f} ms)",
        )
        self._step_bunny()

    def _step_bunny(self):
        if not self._running or self._phase != "moving":
            return

        if self._bunny_idx < len(self._path):
            self._bunny_cell = self._path[self._bunny_idx]
            self._bunny_idx += 1
            self.draw_overlay()
            self._job = self.root.after(26, self._step_bunny)
            return

        
        self._phase = "done"
        self._running = False
        exec_ms = self._result.get("execution_time", 0.0) * 1000.0
        self.update_stats(
            status_text=f"{self._algo_name}: Goal Reached!",
            status_color="#4E663B",
            path_text=f"Path Length: {self._result.get('path_length', 0)}",
            visited_text=f"Visited Nodes: {self._result.get('visited_count', 0)} ({exec_ms:.2f} ms)",
        )
        self._job = self.root.after(450, self._finish_victory)

    def _finish_victory(self):
        self._job = None
        if self._phase == "done":
            self.on_victory()

    def draw_overlay(self):
        """Redraws visited cells, final path, and moving bunny with tag 'ai_overlay'."""
        self.canvas.delete("ai_overlay")
        if self._phase == "idle":
            return

        maze_x, maze_y, cell_size = self.get_layout()
        pad = max(2, cell_size * 0.18)

        
        for cell in self._explored_cells:
            r, c = cell
            x1 = maze_x + c * cell_size + pad
            y1 = maze_y + r * cell_size + pad
            x2 = maze_x + (c + 1) * cell_size - pad
            y2 = maze_y + (r + 1) * cell_size - pad
            self.canvas.create_oval(
                x1, y1, x2, y2,
                fill="#C7DDB5", outline="#91A96E", width=1,
                tags="ai_overlay",
            )

    
        if self._current_cell is not None:
            r, c = self._current_cell
            cx = maze_x + c * cell_size + cell_size / 2
            cy = maze_y + r * cell_size + cell_size / 2
            rad = max(3, cell_size * 0.34)
            self.canvas.create_oval(
                cx - rad, cy - rad, cx + rad, cy + rad,
                fill="#EFC65C", outline="#A87943", width=1,
                tags="ai_overlay",
            )

        
        if self._path_cells:
            points = []
            for r, c in self._path_cells:
                cx = maze_x + c * cell_size + cell_size / 2
                cy = maze_y + r * cell_size + cell_size / 2
                points.extend((cx, cy))

            if len(points) >= 4:
                self.canvas.create_line(
                    *points,
                    fill="#E98A91",
                    width=max(3, cell_size // 4),
                    capstyle="round",
                    joinstyle="round",
                    tags="ai_overlay",
                )

            dot_r = max(2, cell_size * 0.22)
            for r, c in self._path_cells:
                cx = maze_x + c * cell_size + cell_size / 2
                cy = maze_y + r * cell_size + cell_size / 2
                self.canvas.create_oval(
                    cx - dot_r, cy - dot_r, cx + dot_r, cy + dot_r,
                    fill="#F4D06F", outline="#A87943", width=1,
                    tags="ai_overlay",
                )

        
        if self._bunny_cell is not None:
            bx, by, _ = self._cell_center(self._bunny_cell)
            self.canvas.create_image(
                bx, by,
                image=self.bunny_image,
                anchor="center",
                tags="ai_overlay",
            )
