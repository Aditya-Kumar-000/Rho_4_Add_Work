"""
gui_app.py  - Il Matto Cyber-Physical Dashboard GUI
------------------------------------------------
Features:
1. Auto-detects COM ports.
2. Live Oscilloscope-style Graph (Matplotlib integration).
3. "Safe Threading" to prevent the window from freezing.
4. Bidirectional Control: Sliders update the board, board updates the graph.

Sources:
- GUI Framework: Tkinter (Standard Python Lib) [Manual Sec 2.1.2]
- Serial Comms: PySerial Library [Manual Ref 1]
- Plotting: Matplotlib 'FuncAnimation' for real-time updates.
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
MAX_DATA_POINTS = 200  # Width of the graph window

class IlMattoGUI:
    def __init__(self, root):
        self.root = root
        self.root.title("Il Matto Cyber-Physical Dashboard")
        self.root.geometry("1000x700")
        
        # --- Serial Connection Object ---
        self.ser = None
        self.is_connected = False
        self.read_thread = None
        
        # --- Data Buffers for Graphing ---
        # Deque is a high-speed list that automatically drops old data
        self.time_data = deque([0]*MAX_DATA_POINTS, maxlen=MAX_DATA_POINTS)
        self.target_data = deque([0]*MAX_DATA_POINTS, maxlen=MAX_DATA_POINTS)
        self.measured_data = deque([0]*MAX_DATA_POINTS, maxlen=MAX_DATA_POINTS)
        self.pwm_data = deque([0]*MAX_DATA_POINTS, maxlen=MAX_DATA_POINTS)
        
        self.setup_ui()
        self.scan_ports()

    def setup_ui(self):
        # 1. Top Control Bar (Connection & Settings)
        control_frame = ttk.LabelFrame(self.root, text="Connection Settings", padding=10)
        control_frame.pack(fill="x", padx=10, pady=5)
        
        ttk.Label(control_frame, text="COM Port:").pack(side="left")
        
        self.port_combo = ttk.Combobox(control_frame, width=15)
        self.port_combo.pack(side="left", padx=5)
        
        self.btn_refresh = ttk.Button(control_frame, text="↻", width=3, command=self.scan_ports)
        self.btn_refresh.pack(side="left")
        
        self.btn_connect = ttk.Button(control_frame, text="Connect", command=self.toggle_connection)
        self.btn_connect.pack(side="left", padx=10)
        
        self.lbl_status = ttk.Label(control_frame, text="Status: Disconnected", foreground="red")
        self.lbl_status.pack(side="left", padx=10)

        # 2. Main Dashboard Area (Left: Controls, Right: Graph)
        main_pane = ttk.PanedWindow(self.root, orient="horizontal")
        main_pane.pack(fill="both", expand=True, padx=10, pady=5)
        
        # --- Left Panel: Controls ---
        left_frame = ttk.Frame(main_pane, width=300)
        main_pane.add(left_frame)
        
        # Voltage Slider
        voltage_group = ttk.LabelFrame(left_frame, text="Voltage Control", padding=10)
        voltage_group.pack(fill="x", pady=5)
        
        self.lbl_voltage = ttk.Label(voltage_group, text="Target: 0.00 V (0)")
        self.lbl_voltage.pack()
        
        # Scale: 0 to 1023 (ADC Values)
        self.slider_voltage = ttk.Scale(voltage_group, from_=0, to=1023, orient="horizontal", command=self.on_slider_move)
        self.slider_voltage.set(512) # Default middle
        self.slider_voltage.pack(fill="x", pady=5)
        
        # PID Tuner (Distinction Feature)
        pid_group = ttk.LabelFrame(left_frame, text="PID Tuner", padding=10)
        pid_group.pack(fill="x", pady=5)
        
        self.create_pid_input(pid_group, "Kp (Proportional):", "P", "0.1")
        self.create_pid_input(pid_group, "Ki (Integral):", "I", "0.01")
        self.create_pid_input(pid_group, "Kd (Derivative):", "D", "0.0")

        # --- Right Panel: Live Graph ---
        right_frame = ttk.Frame(main_pane)
        main_pane.add(right_frame)
        
        # Embed Matplotlib Figure
        self.fig, self.ax = plt.subplots()
        self.line_target, = self.ax.plot([], [], label="Target", color="blue", linestyle="--")
        self.line_measured, = self.ax.plot([], [], label="Measured", color="green")
        
        self.ax.set_ylim(0, 1024)
        self.ax.set_xlim(0, MAX_DATA_POINTS)
        self.ax.set_title("Real-Time Voltage Monitor")
        self.ax.set_ylabel("ADC Value (0-1023)")
        self.ax.legend(loc="upper right")
        self.ax.grid(True)
        
        self.canvas = FigureCanvasTkAgg(self.fig, master=right_frame)
        self.canvas.draw()
        self.canvas.get_tk_widget().pack(fill="both", expand=True)
        
        # Start Graph Animation Loop
        self.root.after(50, self.update_graph)

    def create_pid_input(self, parent, label_text, cmd_char, default_val):
        """Helper to create nice labeled entry boxes for PID"""
        frame = ttk.Frame(parent)
        frame.pack(fill="x", pady=2)
        ttk.Label(frame, text=label_text).pack(side="left")
        entry = ttk.Entry(frame, width=8)
        entry.insert(0, default_val)
        entry.pack(side="right")
        
        # When user presses Enter, send the command
        entry.bind('<Return>', lambda event: self.send_pid(cmd_char, entry.get()))
        return entry

    def scan_ports(self):
        """Finds all plugged in devices"""
        ports = serial.tools.list_ports.comports()
        self.port_combo['values'] = [p.device for p in ports]
        if ports:
            self.port_combo.current(0)

    def toggle_connection(self):
        if not self.is_connected:
            try:
                port = self.port_combo.get()
                self.ser = serial.Serial(port, BAUD_RATE, timeout=0.1)
                self.is_connected = True
                self.btn_connect.config(text="Disconnect")
                self.lbl_status.config(text=f"Connected to {port}", foreground="green")
                
                # Start Background Thread
                self.read_thread = threading.Thread(target=self.read_serial_data)
                self.read_thread.daemon = True # Kills thread when app closes
                self.read_thread.start()
                
            except Exception as e:
                messagebox.showerror("Connection Error", str(e))
        else:
            self.is_connected = False
            if self.ser:
                self.ser.close()
            self.btn_connect.config(text="Connect")
            self.lbl_status.config(text="Disconnected", foreground="red")

    def send_command(self, cmd):
        """Sends a text command to the board (e.g., 'S 500')"""
        if self.is_connected and self.ser:
            full_cmd = cmd + "\n"
            self.ser.write(full_cmd.encode('utf-8'))
            print(f"Sent: {cmd}") # Debug to console

    def on_slider_move(self, value):
        """Called when user drags the slider"""
        val_int = int(float(value))
        voltage = (val_int / 1023.0) * 3.3
        self.lbl_voltage.config(text=f"Target: {voltage:.2f} V ({val_int})")
        # Optimization: Only send command if connected
        self.send_command(f"S {val_int}")

    def send_pid(self, char, value):
        self.send_command(f"{char} {value}")

    def read_serial_data(self):
        """Background Loop: Listens to the board 24/7"""
        while self.is_connected:
            try:
                if self.ser.in_waiting:
                    line = self.ser.readline().decode('utf-8', errors='ignore').strip()
                    
                    # Parse: DATA,Target,Measured,PWM
                    if line.startswith("DATA"):
                        parts = line.split(',')
                        if len(parts) == 4:
                            t = int(parts[1])
                            m = int(parts[2])
                            p = int(parts[3])
                            
                            # Add to buffers (Thread Safe Append)
                            self.target_data.append(t)
                            self.measured_data.append(m)
                            self.pwm_data.append(p)
                            
            except Exception as e:
                print(f"Read Error: {e}")
                break
            
            time.sleep(0.005) # Tiny sleep to save CPU

    def update_graph(self):
        """Called 20 times a second to redraw the lines"""
        if self.is_connected:
            # Update lines with new data from buffers
            self.line_target.set_ydata(list(self.target_data))
            self.line_target.set_xdata(range(len(self.target_data)))
            
            self.line_measured.set_ydata(list(self.measured_data))
            self.line_measured.set_xdata(range(len(self.measured_data)))
            
            self.canvas.draw()
            self.canvas.flush_events()
        
        # Schedule next update
        self.root.after(50, self.update_graph)

# --- Entry Point ---
if __name__ == "__main__":
    root = tk.Tk()
    app = IlMattoGUI(root)
    root.mainloop()