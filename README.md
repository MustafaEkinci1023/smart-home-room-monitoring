# Smart Home Room Monitoring and Lighting

**Student:** Mustafa Buğra Ekinci  
**Student ID:** 1003033

## Project overview
This project monitors room conditions and controls the room light using an ESP32 simulation, MQTT, and a Node-RED dashboard. It supports manual ON/OFF control and automatic lighting based on the light level.

## Technologies
- ESP32 simulated with Wokwi
- MQTT: `broker.hivemq.com`
- Node-RED dashboard
- Arduino/C++

## Repository files
- `sketch.ino` — ESP32 program
- `diagram.json` — Wokwi circuit and connections
- `libraries.txt` — project library list
- `node-red-flows.json` — exported Node-RED flow
- `smart_home_technical_report.pdf` — technical report

## Running the project
1. Open the Wokwi project and run the ESP32 simulation.
2. Import `node-red-flows.json` into Node-RED.
3. Deploy the flow and open the dashboard at `http://localhost:1880/ui`.
4. Confirm the MQTT connection, then test manual and automatic light control.
