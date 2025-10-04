
import tkinter as tk
from tkinter import ttk, messagebox
import serial.tools.list_ports
import threading
import time
from datetime import datetime
import json

class SensorGUI:
    def init(self, root):
        self.root = root
        self.root.title("Чтение данных с датчиков")
        self.root.geometry("600x400")
        
        self.reader = SensorReader()
        self.is_reading = False
        
        self.setup_ui()
    
    def setup_ui(self):
        # Фрейм подключения
        connection_frame = ttk.LabelFrame(self.root, text="Подключение", padding=10)
        connection_frame.pack(fill="x", padx=10, pady=5)
        
        ttk.Label(connection_frame, text="Порт:").grid(row=0, column=0, sticky="w")
        self.port_var = tk.StringVar()
        self.port_combo = ttk.Combobox(connection_frame, textvariable=self.port_var)
        self.port_combo.grid(row=0, column=1, padx=5)
        
        ttk.Label(connection_frame, text="Скорость:").grid(row=0, column=2, padx=(20,0))
        self.baud_var = tk.StringVar(value="9600")
        baud_combo = ttk.Combobox(connection_frame, textvariable=self.baud_var, 
                                 values=["9600", "19200", "38400", "57600", "115200"])
        baud_combo.grid(row=0, column=3, padx=5)
        
        self.refresh_btn = ttk.Button(connection_frame, text="Обновить порты", 
                                     command=self.refresh_ports)
        self.refresh_btn.grid(row=0, column=4, padx=5)
        
        self.connect_btn = ttk.Button(connection_frame, text="Подключить", 
                                     command=self.toggle_connection)
        self.connect_btn.grid(row=0, column=5, padx=5)
        
        # Фрейм данных
        data_frame = ttk.LabelFrame(self.root, text="Данные с датчиков", padding=10)
        data_frame.pack(fill="both", expand=True, padx=10, pady=5)
        
        self.data_text = tk.Text(data_frame, height=15, width=70)
        scrollbar = ttk.Scrollbar(data_frame, orient="vertical", command=self.data_text.yview)
        self.data_text.configure(yscrollcommand=scrollbar.set)
        
        self.data_text.pack(side="left", fill="both", expand=True)
        scrollbar.pack(side="right", fill="y")
        
        # Фрейм управления
        control_frame = ttk.Frame(self.root)
        control_frame.pack(fill="x", padx=10, pady=5)
        
        self.start_btn = ttk.Button(control_frame, text="Начать чтение", 
                                   command=self.toggle_reading, state="disabled")
        self.start_btn.pack(side="left", padx=5)
        
        ttk.Button(control_frame, text="Очистить", 
                  command=self.clear_data).pack(side="left", padx=5)
        ttk.Button(control_frame, text="Сохранить в файл", 
                  command=self.save_data).pack(side="left", padx=5)
        
        self.status_var = tk.StringVar(value="Не подключено")
        status_label = ttk.Label(control_frame, textvariable=self.status_var)
        status_label.pack(side="right", padx=5)
        
        self.refresh_ports()
    
    def refresh_ports(self):
        ports = self.reader.list_ports()
        self.port_combo['values'] = ports
        if ports:
            self.port_var.set(ports[0])
    
    def toggle_connection(self):
        if not self.reader.is_connected:
            # Подключение
            port = self.port_var.get()
            baudrate = int(self.baud_var.get())
            
            if self.reader.connect(port, baudrate):
                self.connect_btn.config(text="Отключить")
                self.start_btn.config(state="normal")
                self.status_var.set(f"Подключено: {port}")
                self.log_message(f"Подключено к {port}")
            else:
                messagebox.showerror("Ошибка", "Не удалось подключиться к порту")


else:
            # Отключение
            self.stop_reading()
            self.reader.disconnect()
            self.connect_btn.config(text="Подключить")
            self.start_btn.config(state="disabled")
            self.status_var.set("Не подключено")
            self.log_message("Отключено от датчика")
    
    def toggle_reading(self):
        if not self.is_reading:
            self.start_reading()
        else:
            self.stop_reading()
    
    def start_reading(self):
        self.is_reading = True
        self.start_btn.config(text="Остановить чтение")
        self.thread = threading.Thread(target=self.reading_loop, daemon=True)
        self.thread.start()
        self.log_message("Начато чтение данных")
    
    def stop_reading(self):
        self.is_reading = False
        self.start_btn.config(text="Начать чтение")
        self.log_message("Остановлено чтение данных")
    
    def reading_loop(self):
        while self.is_reading and self.reader.is_connected:
            data = self.reader.read_data()
            if data:
                timestamp = datetime.now().strftime("%H:%M:%S")
                self.log_message(f"[{timestamp}] {data}")
            time.sleep(1)
    
    def log_message(self, message):
        self.root.after(0, self._add_to_log, message)
    
    def _add_to_log(self, message):
        self.data_text.insert("end", f"{message}\n")
        self.data_text.see("end")
    
    def clear_data(self):
        self.data_text.delete(1.0, "end")
    
    def save_data(self):
        try:
            filename = f"sensor_data_{datetime.now().strftime('%Y%m%d_%H%M%S')}.txt"
            with open(filename, 'w', encoding='utf-8') as f:
                f.write(self.data_text.get(1.0, "end"))
            messagebox.showinfo("Успех", f"Данные сохранены в {filename}")
        except Exception as e:
            messagebox.showerror("Ошибка", f"Не удалось сохранить файл: {e}")

# Класс SensorReader из предыдущего примера
class SensorReader:
    def init(self):
        self.ser = None
        self.is_connected = False
        
    def list_ports(self):
        ports = serial.tools.list_ports.comports()
        return [port.device for port in ports]
    
    def connect(self, port, baudrate=9600):
        try:
            self.ser = serial.Serial(
                port=port,
                baudrate=baudrate,
                timeout=1
            )
            self.is_connected = True
            return True
        except Exception as e:
            print(f"Ошибка подключения: {e}")
            return False
    
    def read_data(self):
        if not self.is_connected or not self.ser:
            return None
            
        try:
            if self.ser.in_waiting > 0:
                data = self.ser.readline().decode('utf-8').strip()
                return self.parse_data(data)
            return None
        except Exception as e:
            print(f"Ошибка чтения: {e}")
            return None
    
    def parse_data(self, raw_data):
        try:
            if ',' in raw_data:
                data_dict = {}
                pairs = raw_data.split(',')
                for pair in pairs:
                    if ':' in pair:
                        key, value = pair.split(':')
                        data_dict[key.strip()] = float(value.strip())
                return data_dict
            else:
                return {'raw_data': raw_data}
        except:
            return {'raw_data': raw_data}
    
    def disconnect(self):
        if self.ser and self.is_connected:
            self.ser.close()
            self.is_connected = False

if name == "main":
    root = tk.Tk()
    app = SensorGUI(root)
    root.mainloop()