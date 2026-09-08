
🚀 Accelerometer-Based Motion Detection using Zephyr RTOS

🔧 Implementation:

1️⃣ Hardware Interface
• LIS2DH connected to STM32 through I²C
• On-board LEDs used for direction indication

2️⃣ Zephyr Configuration
• Enabled I²C, GPIO and Sensor subsystems
• Enabled the LIS2DH sensor driver
• Used Zephyr's logging framework for debugging

3️⃣ DeviceTree
Configured the accelerometer and LEDs using DeviceTree aliases, avoiding hard-coded hardware configuration in the application.

4️⃣ Sensor Data
Used Zephyr's standard Sensor API to:
• Fetch accelerometer samples
• Read X, Y and Z acceleration
• Apply a threshold for tilt detection

5️⃣ Motion Detection
The application identifies:
➡️ LEFT / RIGHT based on X-axis
⬆️ FORWARD / BACKWARD based on Y-axis
⏺️ LEVEL when acceleration remains below the threshold

6️⃣ LED Indication
The detected direction is displayed using the four on-board LEDs.

📌 Zephyr hardware abstraction flow:

Application → Sensor API → LIS2DH Driver → I²C → Sensor

and

Application → GPIO API → DeviceTree → STM32
