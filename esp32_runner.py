import serial
import cv2
import numpy as np
import io
from PIL import Image

# --- CONFIGURATION ---
SERIAL_PORT = '/dev/cu.usbserial-140'  # <--- ****** CHANGE THIS TO YOUR PORT ******
BAUD_RATE = 115200
# ---------------------

SOI_MARKER = b'\xff\xd8'
EOI_MARKER = b'\xff\xd9'

try:
    ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=1)
    print(f"Opened port {SERIAL_PORT}. Waiting for video stream...")
except serial.SerialException as e:
    print(f"Error: Couldn't open {SERIAL_PORT}. {e}")
    exit()

frame_data = bytearray()
in_frame = False

try:
    while True:
        bytes_to_read = ser.in_waiting
        
        if bytes_to_read > 0:
            byte_chunk = ser.read(bytes_to_read)
            frame_data.extend(byte_chunk)

            if not in_frame:
                start_index = frame_data.find(SOI_MARKER)
                if start_index != -1:
                    frame_data = frame_data[start_index:]
                    in_frame = True
            
            if in_frame:
                end_index = frame_data.find(EOI_MARKER)
                if end_index != -1:
                    complete_frame = frame_data[:end_index + 2]
                    frame_data = frame_data[end_index + 2:]
                    in_frame = False
                    
                    try:
                        img_pil = Image.open(io.BytesIO(complete_frame))
                        img_numpy = np.array(img_pil)
                        img_cv2 = cv2.cvtColor(img_numpy, cv2.COLOR_RGB2BGR)

                        cv2.imshow('ESP32-CAM Stream', img_cv2)
                    
                    except Exception as e:
                        print(f"Decode Error: {e}")
            
            key = cv2.waitKey(1) & 0xFF
            if key == ord('q'):
                print("'q' pressed. Exiting...")
                break
            elif key == ord('f'):
                print("Sending 'f' to toggle flash...")
                ser.write(b'f')
            elif key == ord('s'):
                print("Sending 's' to toggle mode...")
                ser.write(b's')

        else:
            key = cv2.waitKey(1) & 0xFF
            if key == ord('q'):
                print("'q' pressed. Exiting...")
                break
            elif key == ord('f'):
                print("Sending 'f' to toggle flash...")
                ser.write(b'f')
            elif key == ord('s'):
                print("Sending 's' to toggle mode...")
                ser.write(b's')

except KeyboardInterrupt:
    print("\nScript stopped!")
finally:
    ser.close()
    cv2.destroyAllWindows()