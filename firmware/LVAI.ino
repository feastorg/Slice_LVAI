#include <Wire.h>
#include <SPI.h>
#include <arduinoFFT.h> //import the fft library
#include <avr/wdt.h>
#include <bread_slice_core.h>
#include <bsc_status_led.h>
#define SAMPLES 64 //Must be a power of 2
#define SAMPLE_US 1000 //1 kHz, for the 159 Hz filter in front of the ADC
arduinoFFT FFT = arduinoFFT(); // create FFT object
double vReal[SAMPLES]; //Real part of FFT array
double vImag[SAMPLES]; //Imaginary part of FFT array
double data;
int mode;
int fftCount = 0; //samples taken for the FFT in hand

#define I2C_ADR 23 //Set this however you want

// Bus e-stop through the buffer U8, LOW = stop. No internal pull-up: U8 drives D2.
bsc::EStop estop(2, bsc::EStop::NoPullUp);
bsc::StatusLed statusLed; // D1 on D5

typedef union //Define a float that can be broken up and sent via I2C
{
 float number;
 uint8_t bytes[4];
} FLOATUNION_t;

// bunches of these
FLOATUNION_t RX_P1;
FLOATUNION_t RX_P2;
FLOATUNION_t RX_P3;
FLOATUNION_t RX_P4;
FLOATUNION_t RX_P5;
FLOATUNION_t RX_P6;

int Command, arg1, arg2, arg3, arg4, arg5, arg6;

// This board drives no outputs, so a stop is only reported: red or green on
// the status LED, and "ESTOP,1" or "ESTOP,0" on serial.
void reportEstop(){
  statusLed.set(bsc::StatusLed::stateFor(estop.asserted(), false));
  Serial.print(F("ESTOP,"));
  Serial.println(estop.asserted() ? 1 : 0);
}

void pollEstop(){
  if(estop.poll(millis()) != bsc::EStop::None){reportEstop();}
}

// Class for defining and using analog channels
class Channel {
  private:
      byte pin;
      double samples[16];
  public:
      Channel(byte pin){
        this->pin = pin;
        init();
      }  
      int EN; 
      void init(){
        pinMode(pin, INPUT);
      }
      void sample(){
        pollEstop();
        if(EN){
          for(int i=0; i<16; i++){ //Arbitrarily choose an amount of samples up to 16
            samples[i] = analogRead(pin);
          }
        }
      }
      void disp(){
        if(EN){
          for(int i=0; i<16; i++){ //Print the same amount of samples
            Serial.println(samples[i]);
          }
        }
      }
      // Takes one sample if it is due, so that loop() goes on in between. True
      // once the channel is done.
      bool freq(){
        static uint32_t start;
        if(fftCount == 0){start = micros();}
        // The elapsed time stays right when micros() wraps, every 71.6 minutes.
        uint32_t elapsed = micros() - start;
        if(elapsed < (uint32_t)fftCount * SAMPLE_US){return false;}
        vReal[fftCount] = analogRead(pin); //Full Spectrum Line. We can do different segments later.
        vImag[fftCount] = 0;
        if(++fftCount < SAMPLES){return false;}
        fftCount = 0;
        // The rate the samples really had, in Hz.
        double rate = (SAMPLES - 1) * 1e6 / elapsed;
        // MajorPeak() divides by SAMPLES - 1 where the FFT has SAMPLES steps.
        double peakRate = rate * (SAMPLES - 1) / SAMPLES;

        FFT.DCRemoval(vReal, SAMPLES);
        FFT.Windowing(vReal, SAMPLES, FFT_WIN_TYP_HAMMING, FFT_FORWARD);
        FFT.Compute(vReal, vImag, SAMPLES, FFT_FORWARD);
        FFT.ComplexToMagnitude(vReal, vImag, SAMPLES);
        double peak = FFT.MajorPeak(vReal, SAMPLES, peakRate);

        /*PRINT RESULTS*/
        Serial.println(peak); //Uncomment for Peak Frequency

        for(int i=2; i<(SAMPLES/2); i++)
        {
          /*View these three lines in serial terminal to see which frequencies have which amplitudes*/
          //Serial.print((i * rate) / SAMPLES, 1);
          //Serial.print(", ");
          //Serial.println(vReal[i], 1);    //View only this line in serial plotter to visualize the bins
        }
        return true;
      }
};

// CHn is the input on terminal CHn; each reads the Nano pin its channel is wired to.
Channel CH0(A3);
Channel CH1(A7);
Channel CH2(A2);
Channel CH3(A6);
Channel CH4(A1);
Channel CH5(A0);
Channel *const CHANNELS[6] = {&CH0, &CH1, &CH2, &CH3, &CH4, &CH5};
int fftChannel = 0; // the one being sampled

String inputString = "";         // a String to hold incoming data
boolean stringComplete = false;  // whether the string is complete

// What reset the Nano, from the flags in MCUSR. optiboot clears them before the
// sketch starts, so behind it this is usually "unknown".
const __FlashStringHelper *resetCause(uint8_t flags) {
  if (flags & _BV(WDRF)) return F("watchdog");
  if (flags & _BV(PORF)) return F("power-on");
  if (flags & _BV(BORF)) return F("brown-out");
  if (flags & _BV(EXTRF)) return F("reset pin");
  return F("unknown");
}

void setup() {
  // The flag of a watchdog reset keeps the watchdog on, at 16 ms, whatever
  // wdt_disable() does. Without a bootloader nothing else clears it.
  const uint8_t resetFlags = MCUSR;
  MCUSR = 0;
  wdt_disable();
  estop.begin();
  statusLed.begin();
  statusLed.set(bsc::StatusLed::Boot);

  Wire.begin(I2C_ADR);            // join i2c bus with address #8
  //Wire.onReceive(receiveEvent);   // register event
  //Wire.onRequest(requestEvent);   // register event

  // Init all channels as not enabled
  
  CH0.EN = 1;
  CH1.EN = 0;
  CH2.EN = 0;
  CH3.EN = 0;
  CH4.EN = 0;
  CH5.EN = 0;
  
  inputString.reserve(50);

  Serial.begin(115200);

  while (!Serial) delay(1); // wait for Serial on Leonardo/Zero, etc
  bsc::bootWait(estop, 1000, nullptr);
  Serial.println(); // ends a line that the reset cut short
  Serial.print(F("RESET,"));
  Serial.println(resetCause(resetFlags));
  reportEstop();
  // The longest loop pass is 57 ms in simulation: reading and printing six
  // channels in the time domain.
  wdt_enable(WDTO_1S);
}

void loop() {
  wdt_reset();
  pollEstop();

  switch(mode){
    case 1: //Config
      break;
    case 2: //Time Domain
      if(CH0.EN){CH0.sample(); CH0.disp();}
      if(CH1.EN){CH1.sample(); CH1.disp();}
      if(CH2.EN){CH2.sample(); CH2.disp();}
      if(CH3.EN){CH3.sample(); CH3.disp();}
      if(CH4.EN){CH4.sample(); CH4.disp();}
      if(CH5.EN){CH5.sample(); CH5.disp();}
      break;
    case 3: //Freq Domain
      if(!CHANNELS[fftChannel]->EN || CHANNELS[fftChannel]->freq()){
        fftChannel = (fftChannel + 1) % 6;
      }
      break;
    default://None
      break;
  }
  if (stringComplete) {
    // clear the string:
    inputString = "";
    stringComplete = false;
  }
}


void serialEvent() {
  while (Serial.available()) {
    // get the new byte:
    char inChar = (char)Serial.read();
    // add it to the inputString:
    inputString += inChar;
    // if the incoming character is a newline, set a flag so the main loop can
    // do something about it:
    if (inChar == '\n') {
      stringComplete = true;


      int result = sscanf(inputString.c_str(), "%d,%d,%d,%d,%d,%d,%d", &Command, &arg1, &arg2, &arg3, &arg4, &arg5, &arg6);

      Serial.print(Command);
      Serial.print(", ");
      Serial.print(arg1);
      Serial.print(", ");
      Serial.print(arg2);
      Serial.print(", ");
      Serial.print(arg3);
      Serial.print(", ");
      Serial.print(arg4);
      Serial.print(", ");
      Serial.print(arg5);
      Serial.print(", ");
      Serial.println(arg6);

      switch(Command){
        case 0:
          //standard comms configuration command
          break;

        case 1:
          
          CH0.EN = arg1;
          CH1.EN = arg2;
          CH2.EN = arg3;
          CH3.EN = arg4;
          CH4.EN = arg5;
          CH5.EN = arg6;
          
          break;
          
        case 2:
          mode = arg1;
      }

      // Replying takes longer than a sample, and the enables may have changed:
      // start the FFT again at the first channel.
      fftCount = 0;
      fftChannel = 0;

      // One line per loop pass: loop() clears the line, and a flood of lines
      // must not hold off the e-stop or the watchdog.
      return;
    }
  }
}
