#pragma once
#include <Arduino.h>
#include "pins.h"
#include "storage.h"


namespace BtTx
{

constexpr int MAX_SCAN_DEVICES = 8;
constexpr uint32_t KCX_BAUD = 9600;
constexpr uint32_t SCAN_TIMEOUT_MS = 12000;
    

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
        bool connecting = false;
        String connectedName = "None";
        String connectedMac = "";
        ScannedDevice scanResults[MAX_SCAN_DEVICES];
        int ScanCount = 0;

        Transmitter(HardwareSerial* serialPort, uint8_t id)
            : port(serialPort), channelId(id) {}

        void begin(int rxPin, int txPin, const String& savedName){
            port->begin(KCX_BAUD, SERIAL_8N1, rxPin, txPin);
            if (savedName.length() > 0 && savedName != "Empty"){
                lastKnownName = savedName;
            }
        }

        void SendCommand(const String& cmd){
            port->print(cmd);
            port->print("\r\n");
        }
        
        void startScan(){
            ScanCount = 0;
            pendingMac = "";
            pendingName = "";
            scanning = true;
            connecting = false;
            scanStartMs = millis();
            SendCommand("AT+SCAN");
        }
        
        void stopScan(){
            scanning = false;
        }

        void connectDevice(int index){
            if (index < 0 || index >= ScanCount) return;
            pendingTargetName = scanResults[index].name;
            connectedName = "Connecting....";
            connectedMac = scanResults[index].mac;
            scanning = false;
            connecting = true;
            connected = false;
            SendCommand("AT+CONADD=" + connectedMac);
        }
        
        void disconnect(){
            SendCommand("AT+DISCON");
            connecting = false;
            connected = false;
            connectedName = "Empty";
        }

        void clearPaired(){
            SendCommand("AT+DELVMLINK");
            connected = false;
            connecting = false;
            connectedName = "Empty";
            lastKnownName = "Empty";
            saveChannelName("Empty");
        }
        
        void poll(){
            if(scanning && (millis() - scanStartMs) > SCAN_TIMEOUT_MS){
                scanning = false;
            }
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
        String pendingName = "";
        String pendingTargetName = "";
        String lastKnownName = "Paired";
        uint32_t scanStartMs = 0;

        void saveChannelName(const String& name){
            if(channelId == 1) Storage::data.ch1Name = name;
            else Storage::data.ch2Name = name;
            Storage::markDirty();
        }

        void addScannedDevice(const String& mac, const String& name){
            if(mac.length() == 0 || ScanCount >= MAX_SCAN_DEVICES) return;
            for (int i = 0; i < ScanCount; i++){
                if(scanResults[i].mac.equalsIgnoreCase(mac)){
                    if(name.length() > 0 && scanResults[i].name == mac){
                        scanResults[i].name = name;
                    }
                    return;
                }
            }
            scanResults[ScanCount].mac = mac;
            scanResults[ScanCount].name = (name.length() > 0 ? name : mac);
            ScanCount++;
        }

        void parseLine(const String& line){
            String upper = line;
            upper.toUpperCase();


            if(upper.indexOf("DISCONNECT") >= 0 || upper.indexOf("CON_FAIL") >= 0){
                connected = false;
                connecting = false;
                connectedName = "Empty";
                return;
            }

            if(upper.indexOf("SCAN_FINISH") >= 0 || upper.indexOf("SCAN END") >= 0){
                if(pendingMac.length() > 0){
                    addScannedDevice(pendingMac, pendingName);
                    pendingMac = "";
                    pendingName = "";
                }
                scanning = false;
                return;
            }

            if(upper.indexOf("CONNECT") >= 0 && upper.indexOf("CONNECTING") < 0){
                connected = true;
                scanning = false;
                connecting = false;
                if(pendingTargetName.length() > 0){
                    connectedName = pendingTargetName;
                    lastKnownName = pendingTargetName;
                    pendingTargetName = "";
                    saveChannelName(connectedName);
                } else{
                    connectedName = (lastKnownName.length() > 0 && lastKnownName != "Empty")
                    ? lastKnownName
                    : "Connected";
                }
                return;
            }
            
            int macIdx = line.indexOf("MacAdd:");
            if(macIdx >= 0){

                if(pendingMac.length() > 0){
                    addScannedDevice(pendingMac, pendingName);
                    pendingName = "";
                }
                pendingMac = line.substring(macIdx + 7);
                pendingMac.trim();
                if(pendingName.length() > 0){
                    addScannedDevice(pendingMac, pendingName);
                    pendingMac = "";
                    pendingName = "";
                }
                return;
            }
            
            int nameIdx = line.indexOf("Name:");
            if(nameIdx >= 0){
                String devName = line.substring(nameIdx + 5);
                devName.trim();
                if(pendingMac.length() > 0){
                    addScannedDevice(pendingMac, devName);
                    pendingMac = "";
                    pendingName = "";
                } else {
                    pendingName = devName;
                }
            }
        }


};

inline Transmitter ch1(&Serial2, 1);
inline Transmitter ch2(&Serial1, 2);

inline void begin(){
    ch1.begin(PIN_BT1_RX, PIN_BT1_TX, Storage::data.ch1Name);
    ch2.begin(PIN_BT2_RX, PIN_BT2_TX, Storage::data.ch2Name);
}
inline void update(){
    ch1.poll();
    ch2.poll();
}
} 
