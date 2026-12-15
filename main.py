import tkinter as tk
from tkinter import ttk
from PIL import Image, ImageTk, ImageOps
from maze import maze, start, goal
from Algov import bfs,dfs
from Algor import a_star_search, greedy_search
from ai_animation import AIAnimator
from manual_mode import ManualAnimator
from comparison import ComparisonWindow


root = tk.Tk()
root.title("Ai Maze Solver")

screen_w = root.winfo_screenwidth()
screen_h = root.winfo_screenheight()
win_w = min(1340, int(screen_w * 0.94))
win_h = min(1000, int(screen_h * 0.92))
root.geometry(f"{win_w}x{win_h}")
root.resizable(True, True) 

bg_base_color = (243, 229, 200)
root.configure(bg="#F3E5C8")

background_original = Image.open("assets/storybook_background5.jpg").convert("RGB")
bunny_img = tk.PhotoImage(file="assets/sleepy_bunny_no_background.png").subsample(18, 18)
victory_bunny_img = tk.PhotoImage(file="assets/sleepy_bunny_no_background.png").subsample(5, 5)

rows = len(maze)
cols = len(maze[0])

scene_canvas = tk.Canvas(
    root,
    width=win_w,
    height=win_h,
    highlightthickness=0,
    bd=0
)
scene_canvas.place(x=0, y=0, relwidth=1, relheight=1)

selected_mode = "AI"
remaining_seconds = 60
timer_running = False
timer_job = None
status_text = "Choose an algorithm to start"
status_color = "#4E663B"
path_text = "Path Length: -"
visited_text = "Visited Nodes: -"

bg_photo = None
bed_img = None
maze_x = 0
maze_y = 0
ctrl_x = 0
ctrl_w = 265
cell_size = 18
bg_offset_x = 0
bg_offset_y = 0
bg_fitted_w = win_w
bg_fitted_h = win_h
_resize_job = None
ai_animator = None
ai_btn = None
man_btn = None
start_btn = None
reset_btn = None
compare_btn = None
victory_job = None
victory_photo = None

algorithm_box = ttk.Combobox(
    scene_canvas,
    values=["BFS", "DFS", "Greedy", "A*"],
    state="readonly",
    width=18,
    justify="center"
)
algorithm_box.current(0)




def collect_comparison_results():

    algorithms = {
        "BFS": bfs,
        "DFS": dfs,
        "Greedy": greedy_search,
        "A*": a_star_search
    }

    all_results = {}

    for name, algorithm in algorithms.items():

        result = algorithm(maze, start, goal)

        all_results[name] = result

    return all_results




def compare_algorithms():

    if ai_animator is not None and ai_animator.is_running():
        status_text = "Wait until AI animation finishes!"
        update_stats(
            status_text=status_text,
            status_color="#E53935"
        )
        return

    results = collect_comparison_results()

    if not all(result["found"] for result in results.values()):
        update_stats(
            status_text="Some algorithms failed!",
            status_color="#E53935"
        )
        return

  
    ComparisonWindow(root, results, maze, start, goal)


def recompute_layout(w, h):
    global bg_photo, bed_img, maze_x, maze_y, ctrl_x, ctrl_w, cell_size
    global bg_offset_x, bg_offset_y, bg_fitted_w, bg_fitted_h

    w = max(800, w)
    h = max(600, h)

    fitted = ImageOps.fit(background_original, (w, h), Image.Resampling.LANCZOS)
    bg_fitted_w, bg_fitted_h = fitted.width, fitted.height

    full_img = Image.new("RGB", (w, h), bg_base_color)
    bg_offset_x = 0
    bg_offset_y = 0
    full_img.paste(fitted, (bg_offset_x, bg_offset_y))
    bg_photo = ImageTk.PhotoImage(fitted)

    play_area_h = max(480, bg_fitted_h - 145)
    play_area_w = max(480, bg_fitted_w - 330)

    cell_size = max(12, min(26, (play_area_h - 30) // rows, (play_area_w - 110) // cols))
    bed_scale = max(8, int(180 / max(1, cell_size)))
    bed_img = tk.PhotoImage(file="assets/leaf_bed_no_background.png").subsample(bed_scale, bed_scale)

    maze_pixel_w = cols * cell_size
    ctrl_w = max(240, min(300, int(w * 0.20)))
    gap_between = max(20, int(w * 0.02))
    left_margin = 75

    total_content_w = left_margin + maze_pixel_w + gap_between + ctrl_w
    content_start_x = (w - total_content_w) // 2

    maze_x = content_start_x + left_margin
    maze_y = max(125, bg_offset_y + int(bg_fitted_h * 0.145))
    ctrl_x = maze_x + maze_pixel_w + gap_between

    if hasattr(root, "victory_bg_label"):
        root.victory_bg_label.config(image=bg_photo)
        root.victory_bg_label.place(x=0, y=0, relwidth=1, relheight=1)


def choose_mode(mode):
    global selected_mode, status_text, status_color
    print("MODE BUTTON CLICKED:", mode)

    if ai_animator is not None:
        ai_animator.reset()
    if manual_animator is not None:
        manual_animator.reset()

    reset_timer()

    selected_mode = mode

    if mode == "AI":
        algorithm_box.configure(state="readonly")
        status_text = "AI Mode Selected"
    else:
        algorithm_box.configure(state="disabled")
        status_text = "Manual Mode Selected"

    status_color = "#4E663B"
    draw_scene()


def update_timer():
    global remaining_seconds, timer_running, timer_job, status_text, status_color
    if not timer_running:
        return

    remaining_seconds -= 1

    if remaining_seconds == 10:
        status_text = "Only 10 Seconds Left!"
        status_color = "#E53935"
        root.bell()

    if remaining_seconds <= 0:
        remaining_seconds = 0
        timer_running = False
        timer_job = None
        if ai_animator is not None:
            ai_animator.reset()
        if manual_animator is not None:
            manual_animator.stop()
        status_text = "Time's Up!"
        status_color = "#E53935"
        draw_scene()
        root.bell()
        return


    draw_scene()
    timer_job = root.after(1000, update_timer)


def start_timer():
    global timer_running, timer_job
    if not timer_running and remaining_seconds > 0:
        timer_running = True
        timer_job = root.after(1000, update_timer)


def stop_timer():
    global timer_running, timer_job
    timer_running = False
    if timer_job is not None:
        root.after_cancel(timer_job)
        timer_job = None

def update_stats(redraw=True, **kwargs):
    global status_text, status_color, path_text, visited_text

    if "status_text" in kwargs:
        status_text = kwargs["status_text"]

    if "status_color" in kwargs:
        status_color = kwargs["status_color"]

    if "path_text" in kwargs:
        path_text = kwargs["path_text"]

    if "visited_text" in kwargs:
        visited_text = kwargs["visited_text"]

    if redraw:
        draw_scene()


def reset_timer():
    global remaining_seconds
    stop_timer()
    remaining_seconds = 60


def start_solver():
    global status_text, status_color

    if selected_mode == "AI":

        if ai_animator.is_running():
            return

        start_timer()

        selected_algorithm = algorithm_box.get()

        ai_animator.start(selected_algorithm)

    else:
        start_timer()
        manual_animator.start()


def reset_maze():
    print("RESET BUTTON CLICKED")

    global status_text, status_color, path_text, visited_text
    global victory_job

    
    if victory_job is not None:
        root.after_cancel(victory_job)
        victory_job = None

    
    victory_bunny_label.place_forget()
    victory_title.place_forget()
    victory_message.place_forget()
    victory_subtitle.place_forget()
    play_again_btn.place_forget()

    for item, x, y in celebration_items:
        item.place_forget()

    
    victory_frame.place_forget()

    
    if ai_animator is not None:
        ai_animator.reset()

    if manual_animator is not None:
        manual_animator.reset()

    
    algorithm_box.current(0)

    status_text = "Maze Reset!"
    status_color = "#4E663B"
    path_text = "Path Length: -"
    visited_text = "Visited Nodes: -"

    reset_timer()

    scene_canvas.place(x=0, y=0, relwidth=1, relheight=1)

    recompute_layout(root.winfo_width(), root.winfo_height())
    draw_scene()



def show_victory():
    stop_timer()

    victory_frame.place(x=0, y=0, relwidth=1, relheight=1)
    victory_frame.tkraise()

    victory_bunny_label.config(image=victory_bunny_photo)
    victory_bunny_label.image = victory_bunny_photo

    victory_bunny_label.place(
        relx=0.5,
        rely=0.40,
        anchor="center"
    )

    victory_title.place(
        relx=0.5,
        rely=0.12,
        anchor="center"
    )

    victory_message.place(
        relx=0.5,
        rely=0.72,
        anchor="center"
    )

    victory_subtitle.place(
        relx=0.5,
        rely=0.78,
        anchor="center"
    )

    play_again_btn.place(
        relx=0.5,
        rely=0.88,
        anchor="center"
    )


ai_animator = AIAnimator(
    root,
    scene_canvas,
    lambda: (maze_x, maze_y, cell_size),
    update_stats,
    show_victory,
    bunny_img
)

manual_animator = ManualAnimator(
    root,
    scene_canvas,
    maze,
    start,
    goal,
    lambda: (maze_x, maze_y, cell_size),
    bunny_img,
    lambda: draw_scene(),
    update_stats,
    show_victory,
)

def draw_header_on_scene(w):
    banner_w = min(780, max(520, int(w * 0.58)))
    banner_h = 76
    bx1 = (w - banner_w) // 2
    by1 = max(12, bg_offset_y + int(bg_fitted_h * 0.02))
    bx2 = bx1 + banner_w
    by2 = by1 + banner_h
    mid_x = (bx1 + bx2) // 2
    mid_y = (by1 + by2) // 2

    scene_canvas.create_rectangle(bx1, by1, bx2, by2, fill="#D9AD70", outline="#A87943", width=3)
    scene_canvas.create_rectangle(bx1 + 8, by1 + 6, bx2 - 8, by2 - 6, fill="#F4D9A6", outline="#E8C58C", width=2)
    scene_canvas.create_line(bx1 + 28, by1 + 16, bx2 - 28, by1 + 16, fill="#E8C58C", width=2)
    scene_canvas.create_line(bx1 + 28, by2 - 16, bx2 - 28, by2 - 16, fill="#E8C58C", width=2)

    scene_canvas.create_text(bx1 + 50, mid_y + 2, text="♥", fill="#E98A91", font=("Arial", 20, "bold"))
    scene_canvas.create_text(bx2 - 50, mid_y + 2, text="♥", fill="#E98A91", font=("Arial", 20, "bold"))
    scene_canvas.create_text(bx1 - 24, mid_y - 6, text="★", fill="#EFC65C", font=("Arial", 20, "bold"))
    scene_canvas.create_text(bx2 + 24, mid_y - 6, text="★", fill="#EFC65C", font=("Arial", 20, "bold"))
    scene_canvas.create_oval(bx1 - 12, by1 - 4, bx1 + 18, by1 + 18, fill="#91A96E", outline="#718B50")
    scene_canvas.create_oval(bx2 - 18, by1 - 4, bx2 + 12, by1 + 18, fill="#91A96E", outline="#718B50")

    scene_canvas.create_text(mid_x, mid_y + 1, text="Help the Baby Bunny Find Bed", fill="#526B3F", font=("Times New Roman", 25, "bold"))


def draw_maze_on_scene():
    outer_w = max(4, cell_size // 3)
    inner_w = max(2, cell_size // 5)
    dot_outer = max(3, cell_size // 4)
    dot_inner = max(2, cell_size // 6)

    for r in range(rows):
        for c in range(cols):
            if maze[r][c] == 1:
                cx = maze_x + c * cell_size + cell_size / 2
                cy = maze_y + r * cell_size + cell_size / 2

                if c + 1 < cols and maze[r][c + 1] == 1:
                    scene_canvas.create_line(cx, cy, cx + cell_size, cy, fill="#718B50", width=outer_w, capstyle=tk.ROUND)

                if r + 1 < rows and maze[r + 1][c] == 1:
                    scene_canvas.create_line(cx, cy, cx, cy + cell_size, fill="#718B50", width=outer_w, capstyle=tk.ROUND)

    for r in range(rows):
        for c in range(cols):
            if maze[r][c] == 1:
                cx = maze_x + c * cell_size + cell_size / 2
                cy = maze_y + r * cell_size + cell_size / 2

                if c + 1 < cols and maze[r][c + 1] == 1:
                    scene_canvas.create_line(cx, cy, cx + cell_size, cy, fill="#91A96E", width=inner_w, capstyle=tk.ROUND)

                if r + 1 < rows and maze[r + 1][c] == 1:
                    scene_canvas.create_line(cx, cy, cx, cy + cell_size, fill="#91A96E", width=inner_w, capstyle=tk.ROUND)

    for r in range(rows):
        for c in range(cols):
            if maze[r][c] == 1:
                cx = maze_x + c * cell_size + cell_size / 2
                cy = maze_y + r * cell_size + cell_size / 2

                scene_canvas.create_oval(cx - dot_outer, cy - dot_outer, cx + dot_outer, cy + dot_outer, fill="#718B50", outline="#718B50")
                scene_canvas.create_oval(cx - dot_inner, cy - dot_inner, cx + dot_inner, cy + dot_inner, fill="#91A96E", outline="#91A96E")

            start_x = maze_x + start[1] * cell_size + cell_size / 2
    start_y = maze_y + start[0] * cell_size + cell_size / 2

    if selected_mode != "Manual" and not (
        selected_mode == "AI"
        and ai_animator is not None
        and ai_animator.is_bunny_moving()
    ):
        scene_canvas.create_image(
            maze_x - 12,
            start_y,
            image=bunny_img,
            anchor="e"
        )

    scene_canvas.create_line(
        maze_x - 8,
        start_y,
        start_x,
        start_y,
        fill="#718B50",
        width=3,
        arrow=tk.LAST
    )

    goal_x = maze_x + goal[1] * cell_size + cell_size / 2
    goal_y = maze_y + goal[0] * cell_size + cell_size / 2

    scene_canvas.create_image(
        goal_x,
        goal_y,
        image=bed_img,
        anchor="center"
    )



def draw_controls_on_scene():
    global ai_btn, man_btn, start_btn, reset_btn, compare_btn

    mid_x = ctrl_x + ctrl_w // 2
    y = maze_y + 28

    scene_canvas.create_text(
        mid_x, y,
        text="Game Controls",
        fill="#4E663B",
        font=("Times New Roman", 18, "bold")
    )

    y += 42
    scene_canvas.create_text(
        mid_x, y,
        text="Choose Search Algorithm:",
        fill="#4E663B",
        font=("Times New Roman", 12, "bold")
    )

    y += 26
    scene_canvas.create_window(mid_x, y, window=algorithm_box)

    y += 42
    scene_canvas.create_text(
        mid_x, y,
        text="Choose Game Mode:",
        fill="#4E663B",
        font=("Times New Roman", 12, "bold")
    )

    y += 32

    ai_bg = "#718B50" if selected_mode == "AI" else "#D9AD70"
    man_bg = "#718B50" if selected_mode == "Manual" else "#D9AD70"


    if ai_btn is None:
        ai_btn = tk.Button(
            scene_canvas,
            text="AI MODE",
            font=("Times New Roman", 10, "bold"),
            fg="white",
            width=10,
            relief="flat",
            cursor="hand2",
            command=lambda: choose_mode("AI")
        )

    if man_btn is None:
        man_btn = tk.Button(
            scene_canvas,
            text="MANUAL",
            font=("Times New Roman", 10, "bold"),
            fg="white",
            width=10,
            relief="flat",
            cursor="hand2",
            command=lambda: choose_mode("Manual")
        )

    ai_btn.configure(bg=ai_bg)
    man_btn.configure(bg=man_bg)

    scene_canvas.create_window(mid_x - 58, y, window=ai_btn)
    scene_canvas.create_window(mid_x + 58, y, window=man_btn)

    y += 42

    mins = remaining_seconds // 60
    secs = remaining_seconds % 60

    t_color = "#E53935" if remaining_seconds <= 10 else "#4E663B"
    t_font = (
        ("Times New Roman", 16, "bold")
        if remaining_seconds <= 10
        else ("Times New Roman", 15, "bold")
    )

    scene_canvas.create_text(
        mid_x, y,
        text=f"Time: {mins:02d}:{secs:02d}",
        fill=t_color,
        font=t_font
    )

    y += 32
    scene_canvas.create_text(
        mid_x, y,
        text=status_text,
        fill=status_color,
        font=("Times New Roman", 12, "bold")
    )

    y += 30
    scene_canvas.create_text(
        mid_x, y,
        text=path_text,
        fill="#526B3F",
        font=("Times New Roman", 12, "bold")
    )

    y += 28
    scene_canvas.create_text(
        mid_x, y,
        text=visited_text,
        fill="#526B3F",
        font=("Times New Roman", 12, "bold")
    )

    y += 46

    if start_btn is None:
        start_btn = tk.Button(
            scene_canvas,
            text="▶  START SOLVING",
            command=start_solver,
            bg="#91A96E",
            fg="white",
            activebackground="#718B50",
            activeforeground="white",
            font=("Times New Roman", 12, "bold"),
            width=19,
            relief="flat",
            cursor="hand2",
            pady=7
        )

    scene_canvas.create_window(mid_x, y, window=start_btn)

    y += 48

    if reset_btn is None:
        reset_btn = tk.Button(
            scene_canvas,
            text=" ↻  RESET MAZE ",
            command=reset_maze,
            bg="#91A96E",
            fg="white",
            activebackground="#718B50",
            activeforeground="white",
            font=("Times New Roman", 12, "bold"),
            width=19,
            relief="flat",
            cursor="hand2",
            pady=7
        )

    scene_canvas.create_window(mid_x, y, window=reset_btn)
    y += 48

    if compare_btn is None:
     compare_btn = tk.Button(
        scene_canvas,
        text="COMPARE ALGORITHMS",
        command=compare_algorithms,
        bg="#91A96E",
        fg="white",
        activebackground="#718B50",
        activeforeground="white",
        font=("Times New Roman", 12, "bold"),
        width=22,
        relief="flat",
        cursor="hand2",
        pady=8
    )

    scene_canvas.create_window(
        mid_x,
        y,
        window=compare_btn
    )



def draw_scene():
    w = max(800, root.winfo_width())

    scene_canvas.delete("all")

    scene_canvas.create_image(
        0, 0,
        image=bg_photo,
        anchor="nw"
    )

    draw_header_on_scene(w)
    draw_maze_on_scene()
    draw_controls_on_scene()

    if ai_animator is not None:
        ai_animator.draw_overlay()
    if manual_animator is not None and selected_mode == "Manual":
            manual_animator.draw_overlay()


def on_configure(event):
    global _resize_job
    if event.widget is not root:
        return
    if _resize_job is not None:
        root.after_cancel(_resize_job)

    def apply_resize():
        global _resize_job
        _resize_job = None
        recompute_layout(root.winfo_width(), root.winfo_height())
        draw_scene()

    _resize_job = root.after(80, apply_resize)




victory_frame = tk.Frame(root, bg="#F3E5C8")

root.victory_bg_label = tk.Label(victory_frame, bd=0)
root.victory_bg_label.place(x=0, y=0, relwidth=1, relheight=1)


victory_bunny_original = Image.open(
    "assets/sleepy_bunny_no_background.png"
).convert("RGBA")


victory_bunny_label = tk.Label(victory_frame, bg="#F4E8CE")
victory_bunny_photo = ImageTk.PhotoImage(
    victory_bunny_original.resize((260, 260), Image.Resampling.LANCZOS)
)

victory_bunny_label.config(image=victory_bunny_photo)
victory_bunny_label.image = victory_bunny_photo
victory_bunny_label.place(
    relx=0.5, rely=0.43, anchor="center"
)


celebration_items = []

for emoji, x, y in [
    ("⭐", 0.25, 0.30),
    ("💖", 0.75, 0.30),
    ("✨", 0.20, 0.52),
    ("🎉", 0.80, 0.52),
    ("🌟", 0.32, 0.65),
    ("💕", 0.68, 0.65),
]:
    item = tk.Label(
        victory_frame,
        text=emoji,
        font=("Arial", 28),
        bg="#F4E8CE"
    )
    celebration_items.append((item, x, y))


victory_title = tk.Label(
    victory_frame,
    text="🎉 Hooray! 🎉",
    font=("Times New Roman", 32, "bold"),
    bg="#F4E8CE",
    fg="#718B50"
)

victory_message = tk.Label(
    victory_frame,
    text="The Baby Bunny Found Its Bed!",
    font=("Times New Roman", 23, "bold"),
    bg="#F4E8CE",
    fg="#526B3F"
)

victory_subtitle = tk.Label(
    victory_frame,
    text="Sweet Dreams, Little Bunny! 🌙",
    font=("Times New Roman", 16),
    bg="#F4E8CE",
    fg="#A87943"
)

play_again_btn = tk.Button(
    victory_frame,
    text="↻ PLAY AGAIN",
    command=reset_maze,
    bg="#91A96E",
    fg="white",
    font=("Times New Roman", 14, "bold"),
    width=18,
    relief="flat",
    cursor="hand2",
    pady=10
)

recompute_layout(win_w, win_h)
draw_scene()
root.bind("<Configure>", on_configure)
root.bind_all("<KeyPress>", manual_animator.handle_key)
root.bind_all("<KeyRelease>", manual_animator.release_key)
root.bind("<F9>", lambda event: show_victory())
root.mainloop()
