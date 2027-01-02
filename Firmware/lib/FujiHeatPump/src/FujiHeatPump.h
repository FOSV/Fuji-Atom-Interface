#include <HardwareSerial.h>
#include <Arduino.h>


const byte kModeIndex = 3;
const byte kModeMask = 0b00001110;
const byte kModeOffset = 1;

const byte kFanIndex = 3;
const byte kFanMask = 0b01110000;
const byte kFanOffset = 4;

const byte kEnabledIndex = 3;
const byte kEnabledMask = 0b00000001;
const byte kEnabledOffset = 0;

const byte kErrorIndex = 3;
const byte kErrorMask = 0b10000000;
const byte kErrorOffset = 7;

const byte kEconomyIndex = 4;
const byte kEconomyMask = 0b10000000;
const byte kEconomyOffset = 7;

const byte kTemperatureIndex = 4;
const byte kTemperatureMask = 0b01111111;
const byte kTemperatureOffset = 0;

const byte kUpdateMagicIndex = 5;
const byte kUpdateMagicMask = 0b11110000;
const byte kUpdateMagicOffset = 4;

// [Fuji-Atom] two bits of the four above, which a write must send as they were read: a write with
// zero turns them off. Bit 7: the sensor of the wired remote is in use. Bit 4: horizontal swing.
const byte kRemoteSensorMagic    = 0b1000;
const byte kHorizontalSwingMagic = 0b0001;

const byte kSwingIndex = 5;
const byte kSwingMask = 0b00000100;
const byte kSwingOffset = 2;

const byte kSwingStepIndex = 5;
const byte kSwingStepMask = 0b00000010;
const byte kSwingStepOffset = 1;

const byte kControllerPresentIndex = 6;
const byte kControllerPresentMask = 0b00000001;
const byte kControllerPresentOffset = 0;

const byte kControllerTempIndex = 6;
const byte kControllerTempMask = 0b01111110;
const byte kControllerTempOffset = 1;


typedef struct FujiFrames  {
    byte onOff = 0;
    byte temperature = 16;
    byte acMode = 0;
    byte fanMode = 0;
    byte acError = 0;
    byte economyMode = 0;
    byte swingMode = 0;
    byte swingStep = 0;
    byte controllerPresent = 0;
    byte updateMagic = 0; // unsure what this value indicates
    byte controllerTemp = 16;

    bool writeBit = false;
    bool loginBit = false;
    bool unknownBit = false; // unsure what this bit indicates

    byte messageType = 0;
    byte messageSource = 0;
    byte messageDest = 0;
} FujiFrame;

// [Fuji-Atom] the unit reports a change a few seconds after receiving it. For this
// time (ms) a new write also repeats the fields sent before and not reported yet.
const unsigned long kSentFieldsTimeout = 6000;

// [Fuji-Atom] silence (ms) that marks the end of a frame: inside one, a byte arrives every 22 ms.
const unsigned long kFrameGap = 40;

class FujiHeatPump
{
  private:
    HardwareSerial *_serial;
    byte            readBuf[8];
    byte            writeBuf[8];
    
    byte            controllerAddress;  
    bool            controllerIsPrimary = true;  
    bool            seenSecondaryController = false;  
    bool            controllerLoggedIn = false; 
    unsigned long   lastFrameReceived = 0;
    bool            frameSeen = false;     // [Fuji-Atom] a frame for this controller was received: 0 above is not a time
    bool            synced = false;        // [Fuji-Atom] the next byte is the first one of a frame
    unsigned long   lastByteAt = 0;
    
    byte            updateFields = 0;      // [Fuji-Atom] was not initialized: random writes after power on
    byte            sentFields = 0;        // [Fuji-Atom] fields sent and not yet reported by the unit
    byte            resentFields = 0;      // [Fuji-Atom] of these, the ones sent again before the unit reported them
    unsigned long   sentAt = 0;
    byte            heldWrites = 0;        // [Fuji-Atom] writes put off because of a frame without a mode
    bool            holdWrite = false;
    FujiFrame       updateState;
    FujiFrame       currentState;

    bool atFrameStart();
    FujiFrame decodeFrame();
    void encodeFrame(FujiFrame ff);
    void printFrame(byte buf[8], FujiFrame ff);
    void checkSentFields(const FujiFrame &ff);
    
    bool pendingFrame = false;
  public:
    void connect(HardwareSerial *serial, bool secondary);
    void connect(HardwareSerial *serial, bool secondary, int rxPin, int txPin);

    bool waitForFrame();
    void sendPendingFrame();
    bool isBound();
    bool updatePending();
    
    void setOnOff(bool o);
    void setTemp(byte t);
    void setMode(byte m);
    void setFanMode(byte fm);
    void setEconomyMode(byte em);
    void setSwingMode(byte sm);
    void setSwingStep(byte ss);
    
    bool getOnOff();
    byte getTemp();
    byte getMode();
    byte getFanMode();
    byte getEconomyMode();
    byte getSwingMode();
    byte getSwingStep();
    byte getControllerTemp();
    
    FujiFrame *getCurrentState();
    FujiFrame *getUpdateState();
    byte getUpdateFields();
    
    bool debugPrint = false;

    // [Fuji-Atom] called for every complete frame read from the bus
    // (raw bytes already inverted, plus the decoded frame), before it is handled.
    typedef void (*FrameCallback)(const byte raw[8], const FujiFrame &ff);
    FrameCallback onFrame = nullptr;
    
};

enum class FujiMode : byte {
  UNKNOWN=0,
  FAN=1,
  DRY=2,
  COOL=3,
  HEAT=4,
  AUTO=5
};

enum class FujiMessageType : byte {
  STATUS  = 0,
  ERROR   = 1,
  LOGIN   = 2,
  UNKNOWN = 3,
};

enum class FujiAddress : byte {
  START       = 0,
  UNIT        = 1,
  PRIMARY     = 32,
  SECONDARY   = 33,
};

enum class FujiFanMode : byte {
  FAN_AUTO      = 0,
  FAN_QUIET     = 1,
  FAN_LOW       = 2,
  FAN_MEDIUM    = 3,
  FAN_HIGH      = 4
};

const byte kOnOffUpdateMask       = 0b10000000;
const byte kTempUpdateMask        = 0b01000000;
const byte kModeUpdateMask        = 0b00100000;
const byte kFanModeUpdateMask     = 0b00010000;
const byte kEconomyModeUpdateMask = 0b00001000;
const byte kSwingModeUpdateMask   = 0b00000100;
const byte kSwingStepUpdateMask   = 0b00000010;
