# EEG-EMG-Based-Brain-Controlled-Robotic-Vehicle
Hybrid BCI robotic vehicle controlled via real-time EEG and EMG signals. Embedded C++ firmware on an ESP32-C6 uses FFT to detect concentration-related beta waves for forward drive and arm EMG signals for steering and reverse, transmitting commands over BLE to an ESP32-C3 and MX1508 motor driver.
