import sys
import glob
import struct
import numpy as np
import cv2
import serial

# Packet contract matching config.h
# 16-byte packed frame: B (1), I (4), H (2), f (4), f (4), B (1), B (1), B (1)
PACKET_FORMAT = "<BIHffBBB"
PACKET_SIZE = struct.calcsize(PACKET_FORMAT)
SYNC_BYTE = b'\xAA'

def find_serial_port():
    """Auto-detect available USB serial COM port."""
    if sys.platform.startswith('win'):
        ports = [f'COM{i + 1}' for i in range(256)]
    elif sys.platform.startswith('linux') or sys.platform.startswith('cygwin'):
        ports = glob.glob('/dev/tty[A-Za-z]*')
    elif sys.platform.startswith('darwin'):
        ports = glob.glob('/dev/tty.*')
    else:
        return 'COM3'

    for port in ports:
        try:
            s = serial.Serial(port)
            s.close()
            return port
        except (OSError, serial.SerialException):
            pass
    return 'COM3'

def run_tactical_gui():
    com_port = find_serial_port()
    print(f"Connecting to Gateway on: {com_port}")

    try:
        ser = serial.Serial(com_port, 115200, timeout=0.5)
    except Exception as e:
        print(f"[ERROR] Could not connect to {com_port}: {e}")
        print("Running in DEMO SIMULATION mode...")
        ser = None

    cv2.namedWindow("Tactical UGS Base Station HUD", cv2.WINDOW_AUTOSIZE)

    # Persistent heat model
    ambient_baseline = 24.0
    display_grid = np.full((8, 8), ambient_baseline, dtype=np.float32)

    kurtosis_val = 3.0
    peak_temp = 24.0
    status_str = "MONITORING (QUIET)"
    hud_color = (0, 255, 0) # Green

    while True:
        # Read from Hardware Gateway
        if ser and ser.in_waiting > 0:
            header = ser.read(1)
            if header == SYNC_BYTE:
                raw_payload = ser.read(PACKET_SIZE)
                if len(raw_payload) == PACKET_SIZE:
                    node_id, ts, adc_peak, kurtosis_val, peak_temp, cx, cy, flags = struct.unpack(PACKET_FORMAT, raw_payload)

                    # Update internal heat matrix
                    display_grid = np.full((8, 8), ambient_baseline, dtype=np.float32)
                    if 0 <= cx < 8 and 0 <= cy < 8:
                        display_grid[cy, cx] = peak_temp
                        # Heat dispersion to neighbors
                        for dy in [-1, 0, 1]:
                            for dx in [-1, 0, 1]:
                                ny, nx = cy + dy, cx + dx
                                if 0 <= ny < 8 and 0 <= nx < 8 and (dy != 0 or dx != 0):
                                    display_grid[ny, nx] = max(ambient_baseline, peak_temp - 5.0)

                    # Status Evaluation
                    is_tamper = bool(flags & 0x01)
                    is_footfall = bool(flags & 0x02)
                    is_thermal = bool(flags & 0x04)

                    if is_tamper:
                        status_str = "TAMPER DETECTED! KEY ZEROIZATION TRIPPED"
                        hud_color = (0, 0, 255) # Red
                    elif is_footfall and is_thermal:
                        status_str = "TACTICAL INTRUSION CONFIRMED"
                        hud_color = (0, 0, 255) # Red
                    elif is_footfall:
                        status_str = "SEISMIC FOOTFALL (NO THERMAL)"
                        hud_color = (0, 165, 255) # Orange
                    else:
                        status_str = "NORMAL PERIMETER SCAN"
                        hud_color = (0, 255, 0) # Green

        # 2D Bicubic Spatial Interpolation (8x8 -> 512x512)
        upscaled = cv2.resize(display_grid, (512, 512), interpolation=cv2.INTER_CUBIC)
        norm_img = cv2.normalize(upscaled, None, 0, 255, cv2.NORM_MINMAX, dtype=cv2.CV_8U)
        heatmap = cv2.applyColorMap(norm_img, cv2.COLORMAP_INFERNO)

        # Draw HUD Overlays
        cv2.putText(heatmap, f"STATUS: {status_str}", (20, 35), 
                    cv2.FONT_HERSHEY_DUPLEX, 0.55, hud_color, 2)
        cv2.putText(heatmap, f"Seismic Kurtosis: {kurtosis_val:.2f} (Threshold: 5.50)", (20, 65), 
                    cv2.FONT_HERSHEY_SIMPLEX, 0.5, (255, 255, 255), 1)
        cv2.putText(heatmap, f"Peak Thermal: {peak_temp:.1f} C", (20, 85), 
                    cv2.FONT_HERSHEY_SIMPLEX, 0.5, (255, 255, 255), 1)
        cv2.putText(heatmap, "Sub-surface Gated Node [Active]", (20, 490), 
                    cv2.FONT_HERSHEY_SIMPLEX, 0.45, (180, 180, 180), 1)

        cv2.imshow("Tactical UGS Base Station HUD", heatmap)

        key = cv2.waitKey(30) & 0xFF
        if key == ord('q'):
            break
        # Press 't' to simulate a live test injection if no hardware connected
        elif key == ord('t'):
            kurtosis_val = 6.8
            peak_temp = 36.4
            display_grid[3, 4] = peak_temp
            status_str = "[TEST INJECTION] TACTICAL INTRUSION CONFIRMED"
            hud_color = (0, 0, 255)

    if ser:
        ser.close()
    cv2.destroyAllWindows()

if __name__ == "__main__":
    run_tactical_gui()