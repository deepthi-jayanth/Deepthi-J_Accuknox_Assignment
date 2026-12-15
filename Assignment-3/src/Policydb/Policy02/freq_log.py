import pyperclip
import time
import csv
import keyboard
import pygetwindow as gw
from datetime import datetime

# File to store clipboard logs
LOG_FILE = "clipboard_log.csv"

# Counters and timestamps
copy_count = 0
paste_count = 0
cut_count = 0
start_time = datetime.now()

# Function to get the active window's application name
def get_active_application():
    try:
        active_window = gw.getActiveWindow()
        if active_window:
            return active_window.title
        return "Unknown"
    except Exception:
        return "Unknown"

# Function to log clipboard events
def log_clipboard_event(access_type):
    timestamp = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
    app_name = get_active_application()

    # Save data to CSV
    with open(LOG_FILE, mode='a', newline='', encoding='utf-8') as file:
        writer = csv.writer(file)
        writer.writerow([timestamp, app_name, access_type])

    print(f"[{timestamp}] {app_name} - {access_type}")

# Create CSV file with headers if not present
try:
    with open(LOG_FILE, mode='x', newline='', encoding='utf-8') as file:
        writer = csv.writer(file)
        writer.writerow(["Timestamp", "Application", "Access Type"])
except FileExistsError:
    pass  # File already exists

# Monitor clipboard and keyboard
def on_copy():
    global copy_count
    try:
        copy_count += 1
        log_clipboard_event("Copy")
    except Exception as e:
        print(f"Error capturing copy: {e}")

def on_paste():
    global paste_count
    try:
        paste_count += 1
        log_clipboard_event("Paste")
    except Exception as e:
        print(f"Error capturing paste: {e}")

def on_cut():
    global cut_count
    try:
        cut_count += 1
        log_clipboard_event("Cut")
    except Exception as e:
        print(f"Error capturing cut: {e}")

print("Monitoring clipboard and keyboard activity...")
keyboard.add_hotkey("ctrl+c", on_copy)
keyboard.add_hotkey("ctrl+v", on_paste)
keyboard.add_hotkey("ctrl+x", on_cut)

try:
    keyboard.wait("esc")  # Press 'esc' to stop monitoring
except KeyboardInterrupt:
    print("\nClipboard monitoring stopped.")

# Display summary
end_time = datetime.now()
print("\nSummary:")
print(f"Start Time: {start_time.strftime('%Y-%m-%d %H:%M:%S')}")
print(f"End Time: {end_time.strftime('%Y-%m-%d %H:%M:%S')}")
print(f"Total Ctrl+C Usage: {copy_count}")
print(f"Total Ctrl+V Usage: {paste_count}")
print(f"Total Ctrl+X Usage: {cut_count}")