#include "FujiHeatPump.h"



FujiFrame FujiHeatPump::decodeFrame() {
    FujiFrame ff;

    ff.messageSource       =  readBuf[0];
    ff.messageDest         =  readBuf[1] & 0b01111111;
    ff.messageType         = readBuf[2] >> 4;          // [Fuji-Atom] four bits, they were two

    ff.acError             = (readBuf[kErrorIndex] & kErrorMask) >> kErrorOffset;
    ff.temperature         = (readBuf[kTemperatureIndex] & kTemperatureMask) >> kTemperatureOffset;
    ff.acMode              = (readBuf[kModeIndex] & kModeMask) >> kModeOffset;
    ff.fanMode             = (readBuf[kFanIndex] & kFanMask) >> kFanOffset;
    ff.economyMode         = (readBuf[kEconomyIndex] & kEconomyMask) >> kEconomyOffset;
    ff.swingMode           = (readBuf[kSwingIndex] & kSwingMask) >> kSwingOffset;
    ff.swingStep           = (readBuf[kSwingStepIndex] & kSwingStepMask) >> kSwingStepOffset;
    ff.controllerPresent   = (readBuf[kControllerPresentIndex] & kControllerPresentMask) >> kControllerPresentOffset;
    ff.updateMagic         = (readBuf[kUpdateMagicIndex] & kUpdateMagicMask) >> kUpdateMagicOffset;
    ff.onOff               = (readBuf[kEnabledIndex] & kEnabledMask) >> kEnabledOffset;
    ff.controllerTemp      = (readBuf[kControllerTempIndex] & kControllerTempMask) >> kControllerTempOffset; // there is one leading bit here that is unknown - probably a sign bit for negative temps?

    ff.writeBit =   (readBuf[2] & 0b00001000) != 0;
    ff.loginBit =   (readBuf[1] & 0b00100000) != 0;
    ff.unknownBit = (readBuf[1] & 0b10000000)  > 0;

    return ff;
}

void FujiHeatPump::encodeFrame(FujiFrame ff){

    memset(writeBuf, 0, 8);

    writeBuf[0] = ff.messageSource;

    writeBuf[1] &= 0b10000000;
    writeBuf[1] |= ff.messageDest & 0b01111111;

    writeBuf[2] &= 0b00001111;
    writeBuf[2] |= ff.messageType << 4;

    if(ff.writeBit){
        writeBuf[2] |= 0b00001000;
    } else {
        writeBuf[2] &= 0b11110111;
    }

    writeBuf[1] &= 0b01111111;
    if(ff.unknownBit) {
        writeBuf[1] |= 0b10000000;
    }

    if(ff.loginBit){
        writeBuf[1] |= 0b00100000;
    } else {
        writeBuf[1] &= 0b11011111;
    }

    writeBuf[kModeIndex] =              (writeBuf[kModeIndex]              & ~kModeMask)              | (ff.acMode << kModeOffset);
    writeBuf[kModeIndex] =              (writeBuf[kEnabledIndex]           & ~kEnabledMask)           | (ff.onOff << kEnabledOffset);
    writeBuf[kFanIndex] =               (writeBuf[kFanIndex]               & ~kFanMask)               | (ff.fanMode << kFanOffset);
    writeBuf[kErrorIndex] =             (writeBuf[kErrorIndex]             & ~kErrorMask)             | (ff.acError << kErrorOffset);
    writeBuf[kEconomyIndex] =           (writeBuf[kEconomyIndex]           & ~kEconomyMask)           | (ff.economyMode << kEconomyOffset);
    writeBuf[kTemperatureIndex] =       (writeBuf[kTemperatureIndex]       & ~kTemperatureMask)       | (ff.temperature << kTemperatureOffset);
    writeBuf[kSwingIndex] =             (writeBuf[kSwingIndex]             & ~kSwingMask)             | (ff.swingMode << kSwingOffset);
    writeBuf[kSwingStepIndex] =         (writeBuf[kSwingStepIndex]         & ~kSwingStepMask)         | (ff.swingStep << kSwingStepOffset);
    writeBuf[kControllerPresentIndex] = (writeBuf[kControllerPresentIndex] & ~kControllerPresentMask) | (ff.controllerPresent << kControllerPresentOffset);
    writeBuf[kUpdateMagicIndex] =       (writeBuf[kUpdateMagicIndex]       & ~kUpdateMagicMask)       | (ff.updateMagic << kUpdateMagicOffset);
    writeBuf[kControllerTempIndex] =    (writeBuf[kControllerTempIndex]    & ~kControllerTempMask)    | (ff.controllerTemp << kControllerTempOffset);

}

void FujiHeatPump::connect(HardwareSerial *serial, bool secondary){
    return this->connect(serial, secondary, -1, -1);
}

void FujiHeatPump::connect(HardwareSerial *serial, bool secondary, int rxPin=-1, int txPin=-1){
    _serial = serial;
    if(rxPin != -1 && txPin != -1) {
#ifdef ESP32
        _serial->begin(500, SERIAL_8E1, rxPin, txPin);
#else
        Serial.print("Setting RX/TX pin unsupported, using defaults.\n");
        _serial->begin(500, SERIAL_8E1);
#endif
    } else {
        _serial->begin(500, SERIAL_8E1);
    }
    _serial->setTimeout(200);
    
    if(secondary) {
        controllerIsPrimary = false;
        controllerAddress = static_cast<byte>(FujiAddress::SECONDARY);
    } else {
        controllerIsPrimary = true;
        controllerAddress = static_cast<byte>(FujiAddress::PRIMARY);
    }
    
    lastFrameReceived = 0;
    frameSeen = false;
    synced = false;
    lastByteAt = millis();
}

void FujiHeatPump::printFrame(byte buf[8], FujiFrame ff) {
  Serial.printf("%X %X %X %X %X %X %X %X  ", buf[0], buf[1], buf[2], buf[3], buf[4], buf[5], buf[6], buf[7]);
  Serial.printf(" mSrc: %d mDst: %d mType: %d write: %d login: %d unknown: %d onOff: %d temp: %d, mode: %d cP:%d uM:%d cTemp:%d acError:%d \n", ff.messageSource, ff.messageDest, ff.messageType, ff.writeBit, ff.loginBit, ff.unknownBit, ff.onOff, ff.temperature, ff.acMode, ff.controllerPresent, ff.updateMagic, ff.controllerTemp, ff.acError);

}

void FujiHeatPump::sendPendingFrame() {
    if(pendingFrame && (millis() - lastFrameReceived) > 50) {
        _serial->write(writeBuf, 8);
        _serial->flush();
        pendingFrame = false;
        if(!holdWrite) updateFields = 0;

        _serial->readBytes(writeBuf, 8); // read back our own frame so we dont process it again
    }
}

// [Fuji-Atom] forget the sent fields that the unit reports, or all of them after a while.
// A field sent again before being reported is only forgotten after a while: with "on" and then
// "off" to a unit that is off, the state read now is the old one, not the answer to "off".
void FujiHeatPump::checkSentFields(const FujiFrame &ff) {
    if(!sentFields) return;
    if(millis() - sentAt > kSentFieldsTimeout) {
        sentFields = 0;
        resentFields = 0;
        return;
    }
    byte reported = 0;
    if(ff.onOff       == updateState.onOff)       reported |= kOnOffUpdateMask;
    if(ff.temperature == updateState.temperature) reported |= kTempUpdateMask;
    if(ff.acMode      == updateState.acMode)      reported |= kModeUpdateMask;
    if(ff.fanMode     == updateState.fanMode)     reported |= kFanModeUpdateMask;
    if(ff.swingMode   == updateState.swingMode)   reported |= kSwingModeUpdateMask;
    if(ff.economyMode == updateState.economyMode) reported |= kEconomyModeUpdateMask;
    sentFields &= ~(reported & ~resentFields & ~updateFields);
}

// [Fuji-Atom] The Atom can start while a frame is being sent: read from its middle, it has the values
// in the wrong places and can even look like a call to this controller. Wait for a silence first.
bool FujiHeatPump::atFrameStart() {
    if(synced) return true;
    if(_serial->available()) {
        byte b;
        while(_serial->available()) _serial->readBytes(&b, 1);
        lastByteAt = millis();
    } else if(millis() - lastByteAt >= kFrameGap) {
        synced = true;
    }
    return false;
}

// [Fuji-Atom] units have addresses from 0, controllers from 32
static bool isAddress(byte a) { return a < 16 || (a >= 32 && a < 48); }

bool FujiHeatPump::waitForFrame() {
    FujiFrame ff;

    if(!atFrameStart()) return false;
    
    if(_serial->available()) {

        memset(readBuf, 0, 8);
        int bytesRead = _serial->readBytes(readBuf,8);

        if(bytesRead < 8) {
            // skip incomplete frame
            return false;
        }
        
        for(int i=0;i<8;i++) {
            readBuf[i] ^= 0xFF;
        }
    
        ff = decodeFrame();

        if(!isAddress(ff.messageSource) || !isAddress(ff.messageDest)) {   // [Fuji-Atom] not a frame
            synced = false;
            lastByteAt = millis();
            return false;
        }

        if(onFrame) onFrame(readBuf, ff);   // [Fuji-Atom] frame hook

        if(debugPrint) {
            Serial.printf("<-- ");
            printFrame(readBuf, ff);
        }
        
        if(ff.messageDest == controllerAddress) {
            lastFrameReceived = millis();
            frameSeen = true;
            
            if(ff.messageType == static_cast<byte>(FujiMessageType::STATUS)){

                checkSentFields(ff);

                // [Fuji-Atom] bits to keep in a write. The bit of the sensor comes with the temperature (byte 6):
                // only the frames of a wired remote have it. An Atom that is the Master answers the unit and has
                // no sensor, so it must not say that its one is in use.
                byte keptMagic = ff.updateMagic & kHorizontalSwingMagic;
                if(ff.messageSource >= static_cast<byte>(FujiAddress::PRIMARY)) keptMagic |= ff.updateMagic & kRemoteSensorMagic;

                // [Fuji-Atom] a write is a copy of this frame with the changes: if the frame has no
                // valid mode (damaged reading), wait for the next one, up to three times
                bool validMode = ff.acMode >= static_cast<byte>(FujiMode::FAN) && ff.acMode <= static_cast<byte>(FujiMode::AUTO);
                holdWrite = updateFields && !validMode && heldWrites < 3;
                heldWrites = holdWrite ? heldWrites + 1 : 0;
                byte newFields = updateFields;
                if(holdWrite) updateFields = 0;

                if(ff.controllerPresent == 1) {
                    // we have logged into the indoor unit
                    // this is what most frames are
                    ff.messageSource     = controllerAddress;
                    
                    if(seenSecondaryController) {
                        ff.messageDest       = static_cast<byte>(FujiAddress::SECONDARY);
                        ff.loginBit          = true;
                        ff.controllerPresent = 0;
                    } else {
                        ff.messageDest       = static_cast<byte>(FujiAddress::UNIT);
                        ff.loginBit          = false;
                        ff.controllerPresent = 1;
                    }
                    
                    ff.updateMagic       = 0;
                    ff.unknownBit        = true;
                    ff.writeBit          = 0;
                    ff.messageType       = static_cast<byte>(FujiMessageType::STATUS);
                    
                } else {
                    if(controllerIsPrimary) {
                        // if this is the first message we have received, announce ourselves to the indoor unit
                        ff.messageSource     = controllerAddress;
                        ff.messageDest       = static_cast<byte>(FujiAddress::UNIT);
                        ff.loginBit          = false;
                        ff.controllerPresent = 0;
                        ff.updateMagic       = 0;
                        ff.unknownBit        = true;
                        ff.writeBit          = 0;
                        ff.messageType       = static_cast<byte>(FujiMessageType::LOGIN);
                        
                        ff.onOff             = 0;
                        ff.temperature       = 0;
                        ff.acMode            = 0;
                        ff.fanMode           = 0;
                        ff.swingMode         = 0;
                        ff.swingStep         = 0;
                        ff.acError           = 0;
                    } else {
                        // secondary controller never seems to get any other message types, only status with controllerPresent == 0
                        // the secondary controller seems to send the same flags no matter which message type
                        
                        ff.messageSource     = controllerAddress;
                        ff.messageDest       = static_cast<byte>(FujiAddress::UNIT);
                        ff.loginBit          = false;
                        ff.controllerPresent = 1;
                        ff.updateMagic       = 2;
                        ff.unknownBit        = true;
                        ff.writeBit          = 0;
                    }
                    
                }
                
                // if we have any updates, set the flags
                if(updateFields) {
                    ff.writeBit = 1;
                    ff.updateMagic |= keptMagic;
                    // [Fuji-Atom] a write carries every field: without the previous changes, not
                    // reported yet, it would undo them (for example "on" followed by a new temperature)
                    resentFields |= updateFields & sentFields;
                    updateFields |= sentFields;
                    sentFields = updateFields & ~kSwingStepUpdateMask;   // a step is sent only once
                    sentAt = millis();
                }
                
                if(updateFields & kOnOffUpdateMask) {
                    ff.onOff = updateState.onOff;
                }
                
                if(updateFields & kTempUpdateMask) {
                    ff.temperature = updateState.temperature;
                }
                
                if(updateFields & kModeUpdateMask) {
                    ff.acMode = updateState.acMode;
                }
                
                if(updateFields & kFanModeUpdateMask) {
                    ff.fanMode = updateState.fanMode;
                }
                
                if(updateFields & kSwingModeUpdateMask) {
                    ff.swingMode = updateState.swingMode;
                }
                
                if(updateFields & kSwingStepUpdateMask) {
                    ff.swingStep = updateState.swingStep;
                }

                if(updateFields & kEconomyModeUpdateMask) {
                    ff.economyMode = updateState.economyMode;
                }
                
                if(holdWrite) updateFields = newFields;

                memcpy(&currentState, &ff, sizeof(FujiFrame));

            }
            else if(ff.messageType == static_cast<byte>(FujiMessageType::LOGIN)){
                // received a login frame OK frame
                // the primary will send packet to a secondary controller to see if it exists
                ff.messageSource     = controllerAddress;
                ff.messageDest       = static_cast<byte>(FujiAddress::SECONDARY);
                ff.loginBit          = true;
                ff.controllerPresent = 1;
                ff.updateMagic       = 0;
                ff.unknownBit        = true;
                ff.writeBit          = 0;
                
                ff.onOff             = currentState.onOff;
                ff.temperature       = currentState.temperature;
                ff.acMode            = currentState.acMode;
                ff.fanMode           = currentState.fanMode;
                ff.swingMode         = currentState.swingMode;
                ff.swingStep         = currentState.swingStep;
                ff.acError           = currentState.acError;
            } else if(ff.messageType == static_cast<byte>(FujiMessageType::ERROR)) {
                Serial.printf("AC ERROR RECV: ");
                printFrame(readBuf, ff);
                // handle errors here
                return false;
            } else {
                return false;   // [Fuji-Atom] other types (functions, zones...): no answer
            }
            
            encodeFrame(ff);

            if(debugPrint) {
                Serial.printf("--> ");
                printFrame(writeBuf, ff);
            }

            for(int i=0;i<8;i++) {
                writeBuf[i] ^= 0xFF;
            }
                    
            pendingFrame = true;
                        

        } else if (ff.messageDest == static_cast<byte>(FujiAddress::SECONDARY)) {
            seenSecondaryController = true;
            currentState.controllerTemp = ff.controllerTemp; // we dont have a temp sensor, use the temp reading from the secondary controller
        }
        
        return true;
    }
    
    return false;
}

bool FujiHeatPump::isBound() {
    if(frameSeen && millis() - lastFrameReceived < 1000) {
        return true;
    }
    return false;
}

bool FujiHeatPump::updatePending() {
    if(updateFields) {
        return true;
    }
    return false;
}

void FujiHeatPump::setOnOff(bool o){
    updateFields |= kOnOffUpdateMask;
    updateState.onOff = o ? 1 : 0;   
}
void FujiHeatPump::setTemp(byte t){
    updateFields |= kTempUpdateMask;
    updateState.temperature = t;
}
void FujiHeatPump::setMode(byte m){
    updateFields |= kModeUpdateMask;
    updateState.acMode = m;
}
void FujiHeatPump::setFanMode(byte fm){
    updateFields |= kFanModeUpdateMask;
    updateState.fanMode = fm;
}
void FujiHeatPump::setEconomyMode(byte em){
    updateFields |= kEconomyModeUpdateMask;
    updateState.economyMode = em;
}
void FujiHeatPump::setSwingMode(byte sm){
    updateFields |= kSwingModeUpdateMask;
    updateState.swingMode = sm;
}
void FujiHeatPump::setSwingStep(byte ss){
    updateFields |= kSwingStepUpdateMask;
    updateState.swingStep = ss;  
}

bool FujiHeatPump::getOnOff(){
    return currentState.onOff == 1 ? true : false;
}
byte FujiHeatPump::getTemp(){
    return currentState.temperature;
}
byte FujiHeatPump::getMode(){
    return currentState.acMode;
}
byte FujiHeatPump::getFanMode(){
    return currentState.fanMode;
}
byte FujiHeatPump::getEconomyMode(){
    return currentState.economyMode;
}
byte FujiHeatPump::getSwingMode(){
    return currentState.swingMode;
}
byte FujiHeatPump::getSwingStep(){
    return currentState.swingStep;
}
byte FujiHeatPump::getControllerTemp(){
    return currentState.controllerTemp;
}

FujiFrame *FujiHeatPump::getCurrentState(){
    return &currentState;
}

FujiFrame *FujiHeatPump::getUpdateState(){
    return &updateState;
}

byte FujiHeatPump::getUpdateFields(){
    return updateFields;
}
 

