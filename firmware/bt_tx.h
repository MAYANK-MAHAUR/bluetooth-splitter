#pragma once
#include <Arduino.h>
#include "pins.h"


namespace BtTx
{

constexpr int MAX_SCAN_DEVICES = 6;
constexpr uint32_t KCX_BAUD = 9600;
    

struct ScannedDevice{
    String name;
    String mac;
};


class Transmitter{
    public:
        HardwareSerial* port;
        uint8_t channelId;
        bool connected = false;
        bool scanning = false;
        String connectedName = "None";
        String connectedMac = "";
        ScannedDevice scanResults[MAX_SCAN_DEVICES];
        int ScanCount = 0;

        Transmitter(HardwareSerial* serialPort, uint8_t id)
            : port(serialPort), channelId(id) {}

        void begin(int rxPin, int txPin){
            port->begin(KCX_BAUD, SERIAL_8N1, rxPin, txPin);
        }

        void SendCommand(const String& cmd){
            port->print(cmd);
            port->print("\r\n");
        }
        
        void startScan(){
            ScanCount = 0;
            pendingMac = "";
            scanning = true;
            SendCommand("AT+SCAN");
        }
        
        void connectDevice(int index){
            if (index < 0 || index >= ScanCount) return;
            connectedName = scanResults[index].name;
            connectedMac = scanResults[index].mac;
            scanning = false;
            SendCommand("AT+CONADD=" + connectedMac);
        }
        
        void disconnect(){
            SendCommand("AT+DISCON");
            connected = false;
            connectedName = "None";
        }

        void clearPaired(){
            SendCommand("AT+DELVMLINK");
            connected = false;
            connectedName = "None";
        }
        
        void poll(){
            while(port->available()){
                char c = static_cast<char>(port->read());
                if (c == '\n' || c == '\r'){
                    rxBuffer.trim();
                    if (rxBuffer.length() > 0){
                        parseLine(rxBuffer);
                        rxBuffer = "";
                    }
                } else if (rxBuffer.length() < 128){
                    rxBuffer += c;
                }
            }
        }

        private:
        String rxBuffer = "";
        String pendingMac = "";

        void parseLine(const String& line){
            if(line.indexOf("DISCONNECT") >= 0){
                connected = false;
                connectedName = "None";
                return;
            }
            if(line.indexOf("CONNECT") >= 0){
                connected = true;
                scanning = false;
                return;
            }
            
            int macIdx = line.indexOf("MacAdd:");
            if(macIdx >= 0){
                pendingMac = line.substring(macIdx + 7);
                pendingMac.trim();
                return;
            }
            
            int nameIdx = line.indexOf("Name:");
            if(nameIdx >= 0 && pendingMac.length() > 0 && ScanCount < MAX_SCAN_DEVICES){
                String devName = line.substring(nameIdx + 5);
                devName.trim();
                if(devName.length() == 0) devName = pendingMac;
                scanResults[ScanCount].name = devName;
                scanResults[ScanCount].mac = pendingMac;
                ScanCount++;
                pendingMac = "";
            }
        }


};

inline Transmitter ch1(&Serial2, 1);
inline Transmitter ch2(&Serial1, 2);

inline void begin(){
    ch1.begin(PIN_BT1_RX, PIN_BT1_TX);
    ch2.begin(PIN_BT2_RX, PIN_BT2_TX);
}
inline void update(){
    ch1.poll();
    ch2.poll();
}
} 
