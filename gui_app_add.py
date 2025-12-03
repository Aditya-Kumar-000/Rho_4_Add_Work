"""
gui_app.py - The Final Cyber-Physical Dashboard
-----------------------------------------------
Features:
1. Live Oscilloscope (Matplotlib)
2. PID Tuning & Voltage Control
3. "Draw Waveform" Mode (Additional Work) - Draw shapes to control voltage!

Dependencies: pip install pyserial matplotlib
"""

import tkinter as tk
from tkinter import ttk, messagebox
import serial
import serial.tools.list_ports
import threading
import time
import matplotlib.pyplot as plt
from matplotlib.backends.backend_tkagg import FigureCanvasTkAgg
from collections import deque

# --- Configuration ---
BAUD_RATE = 115200 
MAX_POINTS = 100 

# ==========================================
# CLASS 1: The Waveform Drawer (Additional Work)
# ==========================================
class WaveformDrawer(tk.Toplevel):
    def __init__(self, parent, send_callback):
        super().__init__(parent)
        self.title("Draw Arbitrary Waveform")
        self.geometry("600x400")
        self.send_callback = send_callback
        
        # Instructions
        ttk.Label(self, text="Draw a shape below and click 'Send' to replay it on the DAC", font=("Arial", 10, "bold")).pack(pady=5)

        # Canvas for drawing
        self.canvas = tk.Canvas(self, bg="white", height=300, cursor="pencil")
        self.canvas.pack(fill="both", expand=True, padx=10)
        self.canvas.bind("<B1-Motion>", self.paint)
        
        self.points = []
        
        # Buttons
        btn_frame = ttk.Frame(self)
        btn_frame.pack(fill="x", pady=10)
        ttk.Button(btn_frame, text="Clear Canvas", command=self.clear).pack(side="left", padx=10)
        ttk.Button(btn_frame, text="▶ Send Waveform", command=self.process_and_send).pack(side="right", padx=10)

    def paint(self, event):
        x, y = event.x, event.y
        # Draw visual feedback (black line)
        r = 2
        self.canvas.create_oval(x-r, y-r, x+r, y+r, fill="blue", outline="blue")
        self.points.append((x, y))

    def clear(self):
        self.canvas.delete("all")
        self.points = []

    def process_and_send(self):
        if not self.points: return
        
        # 1. Sort points by X (Time) so the wave plays left-to-right
        sorted_pts = sorted(self.points, key=lambda p: p[0])
        
        # 2. Map Y (Height) to Voltage (0-1023)
        # Canvas Y is 0 at top, 300 at bottom. We invert this logic.
        canvas_height = 300
        waveform_data = []
        
        # Downsample: Take 1 point every 5 pixels to prevent flooding
        last_x = -100
        for x, y in sorted_pts:
            if x > last_x + 5: 
                # Map 0-300 pixels -> 0-1023 ADC values
                adc_val = int(((canvas_height - y) / canvas_height) * 1023)
                adc_val = max(0, min(1023, adc_val)) # Clamp safety
                waveform_data.append(adc_val)
                last_x = x
                
        # Send data back to main app
        self.send_callback(waveform_data)
        self.destroy() # Close window

# ==========================================
# CLASS 2: The Main Dashboard
# ==========================================
class IlMattoGUI:
    def __init__(self, root):
        self.root = root
        self.root.title("Il Matto Cyber-Physical Dashboard v2.0")
        self.root.geometry("1100x700")
        
        # Data Buffers
        self.target_data = deque([0]*MAX_POINTS, maxlen=MAX_POINTS)
        self.measured_data = deque([0]*MAX_POINTS, maxlen=MAX_POINTS)
        self.pwm_data = deque([0]*MAX_POINTS, maxlen=MAX_POINTS)
        
        self.ser = None
        self.is_running = True
        
        self.setup_ui()
        self.scan_ports()
        
        # Start Serial Listener Thread
        self.thread = threading.Thread(target=self.serial_loop)
        self.thread.daemon = True
        self.thread.start()

    def setup_ui(self):
        # 1. Connection Bar
        top_frame = ttk.LabelFrame(self.root, text="Connection", padding=5)
        top_frame.pack(fill="x", padx=10, pady=5)
        
        ttk.Label(top_frame, text="Port:").pack(side="left")
        self.combo_ports = ttk.Combobox(top_frame, width=15)
        self.combo_ports.pack(side="left", padx=5)
        
        ttk.Button(top_frame, text="↻", width=3, command=self.scan_ports).pack(side="left")
        self.btn_connect = ttk.Button(top_frame, text="Connect", command=self.toggle_connect)
        self.btn_connect.pack(side="left", padx=10)
        self.lbl_status = ttk.Label(top_frame, text="Disconnected", foreground="red")
        self.lbl_status.pack(side="left", padx=5)

        # 2. Split Panel
        content = ttk.PanedWindow(self.root, orient="horizontal")
        content.pack(fill="both", expand=True, padx=10, pady=5)
        left_panel = ttk.Frame(content, width=300)
        content.add(left_panel)
        
        # 3. Controls (Left)
        v_frame = ttk.LabelFrame(left_panel, text="Voltage Control", padding=10)
        v_frame.pack(fill="x", pady=5)
        self.lbl_voltage = ttk.Label(v_frame, text="Target: 0.00 V (0)")
        self.lbl_voltage.pack()
        self.slider = ttk.Scale(v_frame, from_=0, to=1023, command=self.on_slide)
        self.slider.set(512)
        self.slider.pack(fill="x", pady=5)

        pid_frame = ttk.LabelFrame(left_panel, text="PID Tuner", padding=10)
        pid_frame.pack(fill="x", pady=5)
        self.create_pid_entry(pid_frame, "Kp (Prop)", "P", "0.1")
        self.create_pid_entry(pid_frame, "Ki (Int)", "I", "0.01")
        self.create_pid_entry(pid_frame, "Kd (Deriv)", "D", "0.0")

        # --- Distinction Feature: Waveform Button ---
        wave_frame = ttk.LabelFrame(left_panel, text="Advanced", padding=10)
        wave_frame.pack(fill="x", pady=20)
        ttk.Button(wave_frame, text="✏ Draw Custom Waveform", command=self.open_drawer).pack(fill="x")

        # 4. Graph (Right)
        right_panel = ttk.Frame(content)
        content.add(right_panel)
        self.fig, self.ax = plt.subplots()
        self.ax.set_ylim(-10, 1050)
        self.ax.set_xlim(0, MAX_POINTS)
        self.ax.grid(True, linestyle='--', alpha=0.6)
        self.ax.set_title("Real-Time Voltage Response")
        self.line_target, = self.ax.plot([], [], 'b--', label='Target')
        self.line_measured, = self.ax.plot([], [], 'g-', linewidth=2, label='Measured')
        self.ax.legend(loc='upper right')
        
        self.canvas = FigureCanvasTkAgg(self.fig, master=right_panel)
        self.canvas.draw()
        self.canvas.get_tk_widget().pack(fill="both", expand=True)
        self.root.after(50, self.update_graph)

    # --- Helper Functions ---
    def create_pid_entry(self, parent, label, cmd, default):
        f = ttk.Frame(parent)
        f.pack(fill="x", pady=2)
        ttk.Label(f, text=label).pack(side="left")
        e = ttk.Entry(f, width=8)
        e.insert(0, default)
        e.pack(side="right")
        e.bind('<Return>', lambda event: self.send_cmd(f"{cmd} {e.get()}"))

    def scan_ports(self):
        ports = [p.device for p in serial.tools.list_ports.comports()]
        self.combo_ports['values'] = ports
        if ports: self.combo_ports.current(0)

    def toggle_connect(self):
        if self.ser and self.ser.is_open:
            self.ser.close()
            self.ser = None
            self.btn_connect.config(text="Connect")
            self.lbl_status.config(text="Disconnected", foreground="red")
        else:
            try:
                p = self.combo_ports.get()
                self.ser = serial.Serial(p, BAUD_RATE, timeout=0.1)
                self.btn_connect.config(text="Disconnect")
                self.lbl_status.config(text=f"Connected: {p}", foreground="green")
            except Exception as e:
                messagebox.showerror("Error", str(e))

    def send_cmd(self, cmd):
        if self.ser and self.ser.is_open:
            self.ser.write(f"{cmd}\n".encode())
            print(f"TX: {cmd}")

    def on_slide(self, val):
        adc_val = int(float(val))
        volts = (adc_val / 1023.0) * 3.3
        self.lbl_voltage.config(text=f"Target: {volts:.2f} V ({adc_val})")
        self.send_cmd(f"S {adc_val}")

    # --- Waveform Logic ---
    def open_drawer(self):
        WaveformDrawer(self.root, self.play_waveform)

    def play_waveform(self, data):
        print(f"Playing {len(data)} points...")
        def streamer():
            for val in data:
                if not self.ser or not self.ser.is_open: break
                self.send_cmd(f"S {val}")
                time.sleep(0.05) # 50ms per point
        threading.Thread(target=streamer, daemon=True).start()

    # --- Background Loops ---
    def serial_loop(self):
        while self.is_running:
            if self.ser and self.ser.is_open:
                try:
                    if self.ser.in_waiting:
                        line = self.ser.readline().decode(errors='ignore').strip()
                        if line.startswith("DATA"):
                            parts = line.split(',')
                            if len(parts) == 4:
                                self.target_data.append(int(parts[1]))
                                self.measured_data.append(int(parts[2]))
                except Exception: pass
            time.sleep(0.001)

    def update_graph(self):
        if self.ser and self.ser.is_open:
            self.line_target.set_ydata(self.target_data)
            self.line_target.set_xdata(range(len(self.target_data)))
            self.line_measured.set_ydata(self.measured_data)
            self.line_measured.set_xdata(range(len(self.measured_data)))
            self.canvas.draw()
            self.canvas.flush_events()
        self.root.after(50, self.update_graph)

if __name__ == "__main__":
    root = tk.Tk()
    app = IlMattoGUI(root)
    root.mainloop()