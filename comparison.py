
import tkinter as tk
from tkinter import ttk
from PIL import Image, ImageDraw, ImageTk


class ComparisonWindow:

    def __init__(self, root, results, maze_data, start, goal):

        self.root = root
        self.results = results
        self.maze = maze_data
        self.start = start
        self.goal = goal

        self.window = tk.Toplevel(root)
        self.window.title("Algorithm Comparison")
        self.window.geometry("1000x650")
        self.window.configure(bg="#F8F3E7")

        
        self.scroll_container = tk.Frame(
            self.window,
            bg="#F8F3E7"
        )
        self.scroll_container.pack(
            fill="both",
            expand=True
        )

        self.scroll_canvas = tk.Canvas(
            self.scroll_container,
            bg="#F8F3E7",
            highlightthickness=0
        )

        self.scrollbar = ttk.Scrollbar(
            self.scroll_container,
            orient="vertical",
            command=self.scroll_canvas.yview
        )

        self.scroll_canvas.configure(
            yscrollcommand=self.scrollbar.set
        )

        self.scrollbar.pack(
            side="right",
            fill="y"
        )

        self.scroll_canvas.pack(
            side="left",
            fill="both",
            expand=True
        )

        self.content_frame = tk.Frame(
            self.scroll_canvas,
            bg="#F8F3E7"
        )

        self.canvas_window = self.scroll_canvas.create_window(
            (0, 0),
            window=self.content_frame,
            anchor="nw"
        )

        self.content_frame.bind(
            "<Configure>",
            lambda event: self.scroll_canvas.configure(
                scrollregion=self.scroll_canvas.bbox("all")
            )
        )

        self.scroll_canvas.bind(
            "<Configure>",
            lambda event: self.scroll_canvas.itemconfigure(
                self.canvas_window,
                width=event.width
            )
        )

       
        self.scroll_canvas.bind(
        "<Enter>",
        self.bind_mousewheel
)

        self.scroll_canvas.bind(
    "<Leave>",
        self.unbind_mousewheel
)
        self.create_widgets()


    def bind_mousewheel(self, event):
      self.scroll_canvas.bind_all(
        "<MouseWheel>",
        self.on_mousewheel
    )


    def unbind_mousewheel(self, event):
      self.scroll_canvas.unbind_all("<MouseWheel>")


    def on_mousewheel(self, event):
      self.scroll_canvas.yview_scroll(
        int(-event.delta / 120),
        "units"
    )
    
    def create_widgets(self):

    
        title = tk.Label(
        self.content_frame,
        text="Algorithm Performance Comparison",
        font=("Times New Roman", 24, "bold"),
        bg="#F8F3E7",
        fg="#526B3F"
    )
        title.pack(pady=25)

   
        subtitle = tk.Label(
        self.content_frame,
        text="Compare the performance of four search algorithms",
        font=("Times New Roman", 13),
        bg="#F8F3E7",
        fg="#718B50"
    )
        subtitle.pack(pady=5)

    
        self.create_charts()

    
        self.create_algorithm_guide()

    
        self.create_exploration_visualization()

    
        self.create_winner_section()

    
    def create_charts(self):

        chart_title = tk.Label(
            self.content_frame,
            text="Visual Performance Comparison",
            font=("Times New Roman", 19, "bold"),
            bg="#F8F3E7",
            fg="#526B3F"
        )
        chart_title.pack(pady=(12, 5))

        charts_frame = tk.Frame(
            self.content_frame,
            bg="#F8F3E7"
        )
        charts_frame.pack(fill="x", padx=15)

        chart_data = [
            ("Path Length", "path_length"),
            ("Visited Nodes", "visited_count"),
            ("Execution Time", "execution_time")
        ]

        algorithm_colors = {
            "BFS": "#718B50",
            "DFS": "#D69B55",
            "Greedy": "#6B9FA1",
            "A*": "#A4779B"
        }

        for title, key in chart_data:

            chart_frame = tk.Frame(
                charts_frame,
                bg="white",
                bd=1,
                relief="solid"
            )
            chart_frame.pack(
                side="left",
                expand=True,
                fill="both",
                padx=7
            )

            tk.Label(
                chart_frame,
                text=title,
                font=("Times New Roman", 14, "bold"),
                bg="white",
                fg="#526B3F"
            ).pack(pady=10)

            canvas = tk.Canvas(
                chart_frame,
                width=290,
                height=190,
                bg="white",
                highlightthickness=0
            )
            canvas.pack(padx=5, pady=5)

            values = [
                result[key]
                for result in self.results.values()
            ]

            max_value = max(values) if values else 1

            for i, (name, result) in enumerate(self.results.items()):

                value = result[key]

                y = 25 + i * 40

                bar_width = (value / max_value) * 125

                canvas.create_text(
                    35,
                    y + 10,
                    text=name,
                    font=("Times New Roman", 10, "bold"),
                    fill="#526B3F"
                )

                canvas.create_rectangle(
                    65,
                    y,
                    65 + bar_width,
                    y + 20,
                    fill=algorithm_colors[name],
                    outline=""
                )

                if key == "execution_time":
                    display_value = f"{value:.6f}"
                else:
                    display_value = str(value)

                canvas.create_text(
                    200,
                    y + 10,
                    text=display_value,
                    font=("Times New Roman", 9),
                    fill="#526B3F",
                    anchor="w"
                )

    def calculate_winners(self):

        shortest_path = min(
            result["path_length"]
            for result in self.results.values()
            if result["found"]
        )

        fewest_visited = min(
            result["visited_count"]
            for result in self.results.values()
            if result["found"]
        )

        fastest_time = min(
            result["execution_time"]
            for result in self.results.values()
            if result["found"]
        )

        winners = {
            "Shortest Path": [
                name for name, result in self.results.items()
                if result["found"]
                and result["path_length"] == shortest_path
            ],

            "Fewest Visited Nodes": [
                name for name, result in self.results.items()
                if result["found"]
                and result["visited_count"] == fewest_visited
            ],

            "Fastest Execution": [
                name for name, result in self.results.items()
                if result["found"]
                and result["execution_time"] == fastest_time
            ]
        }

        return winners


    

    def create_winner_section(self):

        winners = self.calculate_winners()

        section = tk.Frame(
           self.content_frame,
            bg="#E9E3D2",
            bd=1,
            relief="solid"
        )
        section.pack(fill="x", padx=30, pady=10)

        tk.Label(
            section,
            text="🏆 Algorithm Awards",
            font=("Times New Roman", 21, "bold"),
            bg="#E9E3D2",
            fg="#526B3F"
        ).pack(pady=15)

        for award, names in winners.items():

            winner_text = ", ".join(names)

            tk.Label(
                section,
                text=f"{award}: {winner_text}",
                font=("Times New Roman", 14, "bold"),
                bg="#E9E3D2",
                fg="#526B3F"
            ).pack(pady=7)
        
       
        

        tk.Label(
            section,
            text="👑 Best Overall Performance",
            font=("Times New Roman", 20, "bold"),
            bg="#E9E3D2",
            fg="#526B3F"
        ).pack(pady=(20, 10))

        tk.Label(
            section,
            text=(
                "Greedy performed best in this run.\n"
                "It achieved the shortest path (tied),\n"
                "visited the fewest nodes, and had the fastest execution time."
            ),
            font=("Times New Roman", 14),
            bg="#E9E3D2",
            fg="#526B3F",
            justify="center"
        ).pack(pady=10)




    def create_algorithm_guide(self):

        guide_title = tk.Label(
            self.content_frame,
            text="🌿 Understand the Algorithms",
            font=("Times New Roman", 22, "bold"),
            bg="#F8F3E7",
            fg="#526B3F"
        )
        guide_title.pack(pady=(20, 10))

        subtitle = tk.Label(
            self.content_frame,
            text="Select an algorithm to discover how it works",
            font=("Times New Roman", 13),
            bg="#F8F3E7",
            fg="#718B50"
        )
        subtitle.pack(pady=(0, 15))

        cards_frame = tk.Frame(
            self.content_frame,
            bg="#F8F3E7"
        )
        cards_frame.pack(padx=30, fill="x")

        algorithms = [
            ("BFS", "#718B50"),
            ("DFS", "#D69B55"),
            ("Greedy", "#6B9FA1"),
            ("A*", "#A4779B")
        ]

        for i, (name, color) in enumerate(algorithms):

            card = tk.Button(
                cards_frame,
                text=name,
                command=lambda algorithm=name:
                    self.show_algorithm_details(algorithm),
                font=("Times New Roman", 17, "bold"),
                bg=color,
                fg="white",
                activebackground=color,
                activeforeground="white",
                relief="flat",
                cursor="hand2",
                width=18,
                pady=15
            )

            card.grid(
                row=i // 2,
                column=i % 2,
                padx=10,
                pady=10,
                sticky="nsew"
            )

        cards_frame.grid_columnconfigure(0, weight=1)
        cards_frame.grid_columnconfigure(1, weight=1)

        
        self.details_frame = tk.Frame(
            self.content_frame,
            bg="#E9E3D2",
            bd=1,
            relief="solid"
        )
        self.details_frame.pack(
            fill="x",
            padx=30,
            pady=20
        )

        self.details_title = tk.Label(
            self.details_frame,
            text="Choose an Algorithm",
            font=("Times New Roman", 20, "bold"),
            bg="#E9E3D2",
            fg="#526B3F"
        )
        self.details_title.pack(pady=(20, 10))

        self.details_text = tk.Label(
            self.details_frame,
            text="Click on one of the four cards above to learn more.",
            font=("Times New Roman", 14),
            bg="#E9E3D2",
            fg="#526B3F",
            justify="left",
            wraplength=800
        )
        self.details_text.pack(
            padx=25,
            pady=(5, 20)
        )


    def show_algorithm_details(self, algorithm):

        details = {

            "BFS": {
                "title": "Breadth-First Search (BFS)",
                "description": (
                    "BFS explores the maze level by level.\n\n"
                    "How it works:\n"
                    "It visits all nearby cells before moving "
                    "to cells that are farther away. It uses a Queue "
                    "to decide which cell to explore next.\n\n"
                    "Advantages:\n"
                    "• Finds the shortest path in an unweighted maze.\n"
                    "• Complete for finite graphs.\n\n"
                    "Disadvantages:\n"
                    "• Can visit many nodes.\n"
                    "• Requires extra memory to store the frontier.\n\n"
                    "Shortest Path: YES, for an unweighted maze."
                )
            },

            "DFS": {
                "title": "Depth-First Search (DFS)",
                "description": (
                    "DFS explores one path as deeply as possible "
                    "before backtracking.\n\n"
                    "How it works:\n"
                    "It follows one direction until it reaches a dead end, "
                    "then goes back and tries another path. "
                    "It uses a Stack or recursion.\n\n"
                    "Advantages:\n"
                    "• Can use less memory than BFS in some cases.\n"
                    "• Simple to implement.\n\n"
                    "Disadvantages:\n"
                    "• Does not guarantee the shortest path.\n"
                    "• May explore a long path before finding the goal.\n\n"
                    "Shortest Path: NO."
                )
            },

            "Greedy": {
                "title": "Greedy Best-First Search",
                "description": (
                    "Greedy Search tries to move toward the goal "
                    "as directly as possible.\n\n"
                    "How it works:\n"
                    "It uses a Heuristic (h) to estimate how close "
                    "a cell is to the goal, then chooses the cell "
                    "with the smallest estimated distance.\n\n"
                    "Advantages:\n"
                    "• Often explores fewer nodes.\n"
                    "• Can reach the goal quickly.\n\n"
                    "Disadvantages:\n"
                    "• Does not guarantee the shortest path.\n"
                    "• Can be misled by obstacles.\n\n"
                    "Shortest Path: NO."
                )
            },

            "A*": {
                "title": "A* Search",
                "description": (
                    "A* combines the cost already traveled "
                    "with an estimate of the remaining distance.\n\n"
                    "How it works:\n"
                    "It calculates f(n) = g(n) + h(n).\n"
                    "g(n): Cost from the start to the current cell.\n"
                    "h(n): Estimated cost from the current cell to the goal.\n"
                    "It chooses the cell with the smallest f(n).\n\n"
                    "Advantages:\n"
                    "• Finds an optimal path with a suitable heuristic.\n"
                    "• Balances the traveled cost and estimated distance.\n\n"
                    "Disadvantages:\n"
                    "• Can require significant memory.\n"
                    "• Performance depends on the heuristic.\n\n"
                    "Shortest Path: YES, when the heuristic "
                    "and cost conditions guarantee optimality."
                )
            }
        }

        selected = details[algorithm]

        self.details_title.config(
            text=selected["title"]
        )

        self.details_text.config(
            text=selected["description"]
        )



    def create_exploration_visualization(self):

        title = tk.Label(
            self.content_frame,
            text="🧭 Maze Exploration Visualization",
            font=("Times New Roman", 22, "bold"),
            bg="#F8F3E7",
            fg="#526B3F"
        )
        title.pack(pady=(20, 5))

        subtitle = tk.Label(
            self.content_frame,
            text="See how each algorithm explores the same maze",
            font=("Times New Roman", 13),
            bg="#F8F3E7",
            fg="#718B50"
        )
        subtitle.pack(pady=(0, 15))

       
        legend = tk.Frame(
            self.content_frame,
            bg="#F8F3E7"
        )
        legend.pack(pady=10)

        legend_items = [
            ("Visited Nodes", "#DDE8CF"),
            ("Final Path", "#E5A65C"),
            ("Start", "#6B9FA1"),
            ("Goal", "#A4779B"),
            ("Wall", "#6B5948")
        ]

        for text, color in legend_items:

            item = tk.Frame(legend, bg="#F8F3E7")
            item.pack(side="left", padx=8)

            tk.Label(
                item,
                text="  ",
                bg=color,
                relief="solid",
                bd=1
            ).pack(side="left", padx=3)

            tk.Label(
                item,
                text=text,
                font=("Times New Roman", 10),
                bg="#F8F3E7",
                fg="#526B3F"
            ).pack(side="left")

        
        visual_frame = tk.Frame(
            self.content_frame,
            bg="#F8F3E7"
        )
        visual_frame.pack(
            fill="x",
            padx=20,
            pady=10
        )

        colors = {
            "BFS": "#718B50",
            "DFS": "#D69B55",
            "Greedy": "#6B9FA1",
            "A*": "#A4779B"
        }

        for index, (name, result) in enumerate(self.results.items()):

            card = tk.Frame(
                visual_frame,
                bg="white",
                bd=1,
                relief="solid"
            )

            card.grid(
                row=index // 2,
                column=index % 2,
                padx=10,
                pady=10,
                sticky="nsew"
            )

            tk.Label(
                card,
                text=name,
                font=("Times New Roman", 17, "bold"),
                bg="white",
                fg=colors[name]
            ).pack(pady=(10, 3))

            canvas = tk.Canvas(
                card,
                width=400,
                height=340,
                bg="white",
                highlightthickness=0
            )
            canvas.pack(padx=5, pady=5)

            
            self.draw_exploration_frame(
                canvas,
                result,
                visited_count=0,
                show_path=False
            )

            
            stats = (
                f"Visited Nodes: {result['visited_count']}    "
                f"Path Length: {result['path_length']}"
            )

            tk.Label(
                card,
                text=stats,
                font=("Times New Roman", 11, "bold"),
                bg="white",
                fg="#526B3F"
            ).pack(pady=(5, 12))

            
            play_button = tk.Button(
                card,
                text="▶ Play Exploration",
                command=lambda n=name, c=canvas, res=result:
                    self.play_exploration(n, c, res),
                font=("Times New Roman", 11, "bold"),
                bg=colors[name],
                fg="white",
                activebackground=colors[name],
                activeforeground="white",
                relief="flat",
                cursor="hand2",
                padx=15,
                pady=6
            )

            play_button.pack(pady=(0, 15))

        visual_frame.grid_columnconfigure(0, weight=1)
        visual_frame.grid_columnconfigure(1, weight=1)




    
    def draw_exploration_frame(
       self, canvas, result, visited_count, show_path
):

       rows = len(self.maze)
       cols = len(self.maze[0])

       width = 400
       height = 340
       margin = 10

       cell_size = min(
        (width - 2 * margin) / cols,
        (height - 2 * margin) / rows
    )

       offset_x = (width - cols * cell_size) / 2
       offset_y = (height - rows * cell_size) / 2

    
       image = Image.new(
        "RGB",
        (width, height),
        "white"
    )

       draw = ImageDraw.Draw(image)

       visited_order = result["visited_order"]
       visited = set(visited_order[:visited_count])
       path = set(result["path"]) if show_path else set()

       for r in range(rows):
        for c in range(cols):

            x1 = offset_x + c * cell_size
            y1 = offset_y + r * cell_size
            x2 = x1 + cell_size
            y2 = y1 + cell_size

            if self.maze[r][c] == 1:
                fill_color = "#6B5948"

            elif (r, c) in path:
                fill_color = "#E5A65C"

            elif (r, c) in visited:
                fill_color = "#DDE8CF"

            else:
                fill_color = "#FFFDF7"

            draw.rectangle(
                (x1, y1, x2, y2),
                fill=fill_color,
                outline="#D5D0C4",
                width=1
            )

    # Draw Start and Goal
       for point, color, symbol in [
        (self.start, "#6B9FA1", "S"),
        (self.goal, "#A4779B", "G")
    ]:

        r, c = point

        x = offset_x + c * cell_size
        y = offset_y + r * cell_size

        draw.rectangle(
            (
                x, y,
                x + cell_size,
                y + cell_size
            ),
            fill=color
        )

        draw.text(
            (x + cell_size / 2, y + cell_size / 2),
            symbol,
            fill="white",
            anchor="mm"
        )

    
       photo = ImageTk.PhotoImage(image)

       canvas.delete("all")
       canvas.create_image(
        0, 0,
        image=photo,
        anchor="nw"
    )

    
       canvas.image = photo




    def play_exploration(self, name, canvas, result):

        visited_order = result["visited_order"]

       
        self.draw_exploration_frame(
            canvas,
            result,
            visited_count=0,
            show_path=False
        )

        def animate_step(index):

            
            next_index = min(index + 8, len(visited_order))

            self.draw_exploration_frame(
                canvas,
                result,
                visited_count=next_index,
                show_path=False
            )

            if next_index < len(visited_order):

                self.window.after(
                    25,
                    lambda: animate_step(next_index)
                )

            else:
               
                self.window.after(
                    400,
                    lambda: show_final_path()
                )

        def show_final_path():

            self.draw_exploration_frame(
                canvas,
                result,
                visited_count=len(visited_order),
                show_path=True
            )

        animate_step(0)
