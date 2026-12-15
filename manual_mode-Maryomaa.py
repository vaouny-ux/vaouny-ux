class ManualAnimator:

    def __init__(self, root, canvas, maze_data, start, goal, layout_getter,
                 bunny_image, redraw, update_stats, on_victory):
        self.root = root
        self.canvas = canvas
        self.maze = maze_data
        self.start_cell = start
        self.goal = goal
        self.get_layout = layout_getter
        self.bunny_image = bunny_image
        self.redraw = redraw
        self.update_stats = update_stats
        self.on_victory = on_victory

        self._job = None
        self._active = False
        self._running = False
        self._won = False

        self._player_cell = start
        self._from_cell = start
        self._to_cell = start
        self._frame = 0
        self._frames_per_move = 3
        self._frame_delay = 2

        self._moves = 0
        self._visited_cells = {start}
        self._pressed_keys = set()

        self._directions = {
            "Up": (-1, 0), "w": (-1, 0), "W": (-1, 0),
            "Down": (1, 0), "s": (1, 0), "S": (1, 0),
            "Left": (0, -1), "a": (0, -1), "A": (0, -1),
            "Right": (0, 1), "d": (0, 1), "D": (0, 1),
        }

    def start(self):
        self.reset()
        self._active = True
        self._running = True
        self._player_cell = self.start_cell
        self._from_cell = self.start_cell
        self._to_cell = self.start_cell
        self._moves = 0
        self._visited_cells = {self.start_cell}

        self.update_stats(
            status_text="Manual Mode Started! Use Arrow Keys or WASD",
            status_color="#4E663B",
            path_text="Path Length: 0",
            visited_text="Visited Cells: 1",
            redraw=False,
        )
        self.canvas.focus_set()
        self.redraw()

    def stop(self):
        self._active = False
        self._running = False
        self._pressed_keys.clear()
        if self._job is not None:
            try:
                self.root.after_cancel(self._job)
            except Exception:
                pass
            self._job = None

    def reset(self):
        self.stop()
        self._won = False
        self._player_cell = self.start_cell
        self._from_cell = self.start_cell
        self._to_cell = self.start_cell
        self._frame = 0
        self._moves = 0
        self._visited_cells = {self.start_cell}
        self.canvas.delete("manual_overlay")

    def handle_key(self, event):
        if not self._active or not self._running:
            return

        key = event.keysym
        if key not in self._directions:
            return

        self._pressed_keys.clear()
        self._pressed_keys.add(key)

        if self._job is None:
            self._start_next_move()

        return "break"

    def _start_next_move(self):
        if not self._active or not self._running or self._job is not None:
            return

        if not self._pressed_keys:
            return

        key = next(iter(self._pressed_keys))
        dr, dc = self._directions[key]

        row, col = self._player_cell
        next_cell = (row + dr, col + dc)

        if not self._is_walkable(next_cell):
            return

        self._from_cell = self._player_cell
        self._to_cell = next_cell
        self._frame = 0
        self._moves += 1
        self._job = "starting"
        self._animate_step()

    def _continue_movement(self):
        self._job = None
        self._start_next_move()

    def release_key(self, event):
        self._pressed_keys.discard(event.keysym)

    def _is_walkable(self, cell):
        row, col = cell
        return (
            0 <= row < len(self.maze)
            and 0 <= col < len(self.maze[0])
            and self.maze[row][col] == 0
        )

    def _animate_step(self):
        if not self._active or not self._running:
            self._job = None
            return

        self._frame += 1

        if self._frame >= self._frames_per_move:
            self._player_cell = self._to_cell
            self._from_cell = self._player_cell
            self._to_cell = self._player_cell
            self._frame = self._frames_per_move
            self._visited_cells.add(self._player_cell)
            self._job = None

            self.update_stats(
                status_text=(
                    "Manual: Goal Reached!"
                    if self._player_cell == self.goal
                    else "Manual: Playing..."
                ),
                status_color="#4E663B",
                path_text=f"Path Length: {self._moves}",
                visited_text=f"Visited Cells: {len(self._visited_cells)}",
                redraw=False,
            )

            self.draw_overlay()

            if self._player_cell == self.goal:
                self._finish_game()

            return

        self.draw_overlay()
        self._job = self.root.after(self._frame_delay, self._animate_step)

    def _finish_game(self):
        self._running = False
        self._won = True
        self._job = self.root.after(450, self._show_victory)

    def _show_victory(self):
        self._job = None
        if self._won:
            self._active = False
            self.on_victory()

    def draw_overlay(self):
        self.canvas.delete("manual_overlay")

        maze_x, maze_y, cell_size = self.get_layout()
        old_row, old_col = self._from_cell
        new_row, new_col = self._to_cell
        progress = min(1.0, self._frame / self._frames_per_move)

        col = old_col + (new_col - old_col) * progress
        row = old_row + (new_row - old_row) * progress

        center_x = maze_x + col * cell_size + cell_size / 2
        center_y = maze_y + row * cell_size + cell_size / 2

        # Keep the bunny at the same starting position used in AI Mode.
        if self._player_cell == self.start_cell and self._frame == 0:
            center_x = maze_x - 12

        radius = max(4, cell_size * 0.43)

        self.canvas.create_oval(
            center_x - radius, center_y - radius,
            center_x + radius, center_y + radius,
            fill="#F4D06F", outline="#A87943", width=2,
            tags="manual_overlay",
        )
        self.canvas.create_image(
            center_x, center_y,
            image=self.bunny_image,
            anchor="center",
            tags="manual_overlay",
        )
