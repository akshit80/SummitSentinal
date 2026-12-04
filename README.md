# **SummitSentinel – Off-Grid Emergency Communication and Localization System**

SummitSentinel is an LoRa-based emergency communication and localization system designed for trekkers in remote mountainous regions where conventional mobile networks may be unavailable or unreliable.

The project aims to provide a way for trekkers to send emergency alerts and share their location with a ground station without depending on cellular connectivity.

## **Key Features**

- **Off-Grid Communication:** Uses LoRa technology to exchange messages without relying on cellular networks.
- **GPS-Based Localization:** Interfaces with a GPS module to obtain the trekker's geographical coordinates.
- **Manual SOS Alert:** A physical SOS button allows the trekker to trigger an emergency alert.
- **LoRa Relay Communication:** A separate Heltec board receives and retransmits messages.
- **Live Monitoring Dashboard:** Displays incoming trekker information and emergency incidents.
- **Incident Management:** Allows the operator to record dispatch actions, monitor elapsed time and mark incidents as resolved.
- **Incident History:** Stores emergency records using an SQLite database.

## **System Architecture**

The system consists of three main hardware components and a laptop-based ground station.

### **1. Trekker Unit (Sender)**

The sender unit is carried by the trekker and is built using the Heltec WiFi LoRa 32 V3 development board.

Its main functions include:

- Reading GPS data through UART communication.
- Monitoring the physical SOS button.
- Generating periodic status messages.
- Transmitting trekker identification, emergency status and GPS coordinates over LoRa.

### **2. LoRa Relay Node**

A third Heltec WiFi LoRa 32 V3 board acts as a basic relay node.

Its main functions include:

- Receiving packets transmitted by the sender.
- Retransmitting received packets over LoRa.
- Forwarding messages towards the receiver.

### **3. Receiver and Ground Station**

The receiver is another Heltec WiFi LoRa 32 V3 board connected to a laptop through USB serial communication.

The laptop runs a Python-based backend that:

- Reads incoming serial data.
- Parses received LoRa packets.
- Processes emergency alerts.
- Stores incident records in an SQLite database.
- Provides APIs for the monitoring dashboard.

### **4. Web Dashboard**

The browser-based dashboard provides a monitoring interface for the rescue operator.

It includes:

- Incoming trekker status and SOS alerts.
- Trekker identification and incident details.
- GPS location display using OpenStreetMap.
- Incident activation time and elapsed-time monitoring.
- Rescue-team dispatch logging.
- Incident resolution and historical records.

## **Technology Stack**

| Component | Technologies |
|---|---|
| Microcontroller | ESP32-S3 |
| LoRa Hardware | Heltec WiFi LoRa 32 V3 |
| Wireless Communication | LoRa |
| GPS Module | GY-GPS6MV2 (NEO-6M) |
| Backend | Python, FastAPI |
| Serial Communication | PySerial |
| Database | SQLite |
| Frontend | HTML, CSS, JavaScript |
| Map Integration | OpenStreetMap |
| Programming Languages | C++, Python |

## **Repository Structure**

```text
SummitSentinel/
│
├── FinalSender.ino
├── reciever_SOS_Gps.ino
│
├── main.py
├── parser.py
├── serial_reader.py
├── state.py
│
├── index.html
├── requirements.txt
│
└── README.md
```

## **How the System Works**

1. The trekker unit periodically generates a status packet containing its device ID, status and GPS coordinates when a valid GPS fix is available.
2. The trekker can manually trigger an SOS alert using the physical button.
3. The sender transmits the packet over LoRa.
4. The relay node can receive and retransmit the packet.
5. The receiver forwards the received packet to the laptop through USB serial communication.
6. The Python backend parses and processes the incoming message.
7. Emergency incidents are stored in the SQLite database.
8. The dashboard displays the received information to the rescue operator.
9. The operator can record a dispatch action, monitor the incident and mark it as resolved.

## **Example LoRa Packets**

**Normal Status Packet**

```text
ID:T01,STATUS:NORMAL,LAT:31.000000,LON:76.000000
```

**Emergency SOS Packet**

```text
ID:T01,STATUS:SOS,LAT:31.000000,LON:76.000000
```

**When GPS Fix Is Unavailable**

```text
LAT:NA,LON:NA
```

*Note: The coordinates shown above are illustrative examples and do not represent actual test locations.*

## **Installation and Setup**

### **Prerequisites**

- Python 3.10 or later
- Arduino IDE
- Three Heltec WiFi LoRa 32 V3 boards
- Compatible GPS module
- USB cables for programming and serial communication

### **1. Clone the Repository**

```bash
git clone https://github.com/akshit80/SummitSentinel.git
cd SummitSentinel
```

### **2. Install Dependencies**

```bash
pip install -r requirements.txt
```

### **3. Configure the Hardware**

- Upload `FinalSender.ino` to the trekker unit.
- Upload `reciever_SOS_Gps.ino` to the receiver unit.
- Upload the relay firmware to the third Heltec board.
- Connect the GPS module to the sender using the configured UART pins.
- Connect the receiver board to the laptop through USB.

Ensure that the sender, receiver and relay use compatible LoRa configurations, including the configured frequency of 865 MHz.

### **4. Configure the Serial Port**

Identify the COM port assigned to the receiver board through the Arduino IDE or Windows Device Manager.

Update the serial port configuration in the backend if required.

### **5. Start the Backend**

Run the following command from the project directory:

```bash
uvicorn main:app --reload
```

The backend will be available at:

```text
http://127.0.0.1:8000
```

API documentation can be accessed at:

```text
http://127.0.0.1:8000/docs
```

### **6. Open the Dashboard**

Open `index.html` in a web browser to access the monitoring dashboard.

Make sure the backend is running and the receiver board is connected to the correct serial port.

## **Incident Management**

The system maintains emergency incident records in an SQLite database.

Incidents can move through the following states:

- **PENDING:** An emergency alert has been received.
- **TEAM_DISPATCHED:** The operator has recorded a rescue-team dispatch action.
- **RESOLVED:** The operator has marked the incident as resolved.

Incident records are retained in the database, allowing previous emergency events to be reviewed.

*Note: The dispatch functionality records the operator's action in the system. It does not automatically contact an external rescue service.*

## **Current Implementation and Testing**

The current prototype demonstrates the basic communication and incident-management workflow.

**Implemented and Bench-Tested:**

- Manual SOS alert generation and LoRa transmission.
- Periodic status packet transmission.
- LoRa packet reception through the receiver board.
- Basic relay packet reception and retransmission.
- Python-based packet processing and incident management.
- Dashboard-based incident monitoring and resolution.
- SQLite-based incident record storage.

**Further Testing Required:**

- Consistent acquisition of valid GPS coordinates.
- End-to-end communication through the relay with the direct sender-to-receiver path ruled out.
- Outdoor communication range and packet delivery measurements.
- Signal quality and battery endurance testing.
- Improved relay mechanisms and multi-hop communication.

## **Future Scope**

There are several areas in which the system can be improved:

- Automatic fall detection and emergency triggering.
- Multi-hop LoRa communication.
- Improved GPS reliability and location tracking.
- Power optimization for longer field operation.
- Outdoor testing across different terrain conditions.
- Integration with external rescue notification services.

## **Project Objective**

SummitSentinel explores how long-range wireless communication can be used to support emergency monitoring and localization in remote trekking environments.

By combining LoRa communication, GPS interfacing, relay-based packet forwarding and a centralized monitoring dashboard, the project provides a foundation for further development of off-grid emergency response systems.

---

## **Project Information**

- **Project Name:** SummitSentinel
- **Domain:** IoT, Embedded Systems, Wireless Communication and Emergency Localization
- **GitHub Repository:** [akshit80/SummitSentinel](https://github.com/akshit80/SummitSentinel)
