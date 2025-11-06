# Save as main.py on the ESP32-CAM
import camera
import machine
import os
import time
import sys
import select

# SET UP
FLASH_PIN = 4
flash = machine.Pin(FLASH_PIN, machine.Pin.OUT)
flash_on = False
flash.value(flash_on) # Start with flash off

is_streaming = True

# Initialize SD Card
sd = None
try:
    sd = machine.SDCard(slot=1, width=1)
    os.mount(sd, '/sd')
    print("SD card mounted successfully at /sd")
except Exception as e:
    print(f"ERROR: Failed to mount SD card: {e}")
    print("'Capture' mode will not be able to save.")

# Initialize Camera
print("Initializing camera...")
try:
    camera.init()
    print("Camera initialized successfully.")
except Exception as e:
    if sd:
        os.umount('/sd')
    print(f"ERROR: Failed to initialize camera: {e}")
    raise

# Set up serial
poller = select.poll()
poller.register(sys.stdin, select.POLLIN)
print("Starting video loop...")

# The main brain...
while True:
    try:
        # Check if PC sent any commands
        if poller.poll(0):
            cmd = sys.stdin.read(1) # Read 1 byte
            
            if cmd == 'f':
                flash_on = not flash_on
                flash.value(flash_on)
            
            elif cmd == 's':
                is_streaming = not is_streaming # Toggle the state
                
                # If we just entered CAPTURE mode, take one picture
                if not is_streaming:
                    print("Capturing single frame...")
                    img = camera.capture()
                    if img:
                        # Save to SD card (if available)
                        if sd:
                            filename = f'/sd/capture_{time.time()}.jpg'
                            try:
                                with open(filename, 'wb') as f:
                                    f.write(img)
                                print(f"Image saved to {filename}")
                            except Exception as e:
                                print(f"Failed to save to SD: {e}")
                        else:
                            print("SD card not found. Skipping save.")
                        
                        # Send to PC
                        sys.stdout.buffer.write(img)
        
        # State checker
        if is_streaming:
            # If in STREAMING mode, capture and send frame
            img = camera.capture()
            if img:
                sys.stdout.buffer.write(img)

    except Exception as e:
        print(f"Loop error: {e}")