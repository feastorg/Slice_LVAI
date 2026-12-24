// The e-stop on D2: read without a pull-up, and reported on the status LED
// and on serial, between channels too. Also the serial commands, the FFT's
// sampling rate and the watchdog.
#include <Arduino.h>
#include "check.h"
#include "../../LVAI.ino"

static const int ESTOP = 2;

static bool ledRed() { return bsc_host_led_frame[1] == 50 && bsc_host_led_frame[0] == 0; }
static bool ledGreen() { return bsc_host_led_frame[1] == 0 && bsc_host_led_frame[0] == 25; }
static bool printed(const char *s) { return Serial.out.find(s) != std::string::npos; }

static void boot(int level)
{
    hostLevel[ESTOP] = level;
    Serial.out.clear();
    hostMsStep = 1;
    setup();
    hostMsStep = 0;
}
static void run(int ms)
{
    while (ms--)
    {
        hostMs++;
        loop();
    }
}
// Presses the e-stop while CH0 is being read, and releases it while the last
// channel is.
static void tap(uint8_t pin)
{
    hostLevel[ESTOP] = pin == A3 ? LOW : HIGH;
}

static uint32_t conversionUs;
static void convert(uint8_t) { hostUs += conversionUs; }

static int disables, enables;
static unsigned long enabledAt;
static void onDisable()
{
    disables++;
    CHECK(!hostWdtOn);
    CHECK(hostMode[ESTOP] == -1); // before anything else in setup()
}
static void onEnable()
{
    enables++;
    enabledAt = hostMs;
}

int main()
{
    hostWdtOn = true;
    hostOnWdtDisable = onDisable;
    hostOnWdtEnable = onEnable;
    // Held at power-up: reported before loop() runs.
    boot(LOW);
    CHECK(hostMode[ESTOP] == INPUT);
    CHECK(ledRed());
    CHECK(Serial.out == "\r\nRESET,watchdog\r\nESTOP,1\r\n");
    CHECK(MCUSR == 0);

    // The watchdog, still on after its own reset, goes off first and comes on
    // after the boot second. Each pass resets it once.
    CHECK(disables == 1 && enables == 1);
    CHECK(enabledAt >= 1000);
    CHECK(hostWdtOn && hostWdtTimeout == WDTO_1S);
    CHECK(hostWdtResets == 0);
    run(10);
    CHECK(hostWdtResets == 10);
    hostOnWdtDisable = nullptr;

    // A release needs 25 ms HIGH, and is reported once.
    Serial.out.clear();
    hostLevel[ESTOP] = HIGH;
    run(20);
    CHECK(Serial.out.empty());
    CHECK(ledRed());
    run(20);
    CHECK(Serial.out == "ESTOP,0\r\n");
    CHECK(ledGreen());

    // One LOW sample is a stop.
    Serial.out.clear();
    hostLevel[ESTOP] = LOW;
    run(1);
    CHECK(Serial.out == "ESTOP,1\r\n");
    CHECK(ledRed());
    hostLevel[ESTOP] = HIGH;
    run(40);

    // A tap that starts and ends inside one pass over the channels.
    CH5.EN = 1;
    for (int m = 2; m <= 3; m++)
    {
        mode = m;
        Serial.out.clear();
        hostOnAnalogRead = tap;
        run(1);
        hostOnAnalogRead = nullptr;
        CHECK(printed("ESTOP,1\r\n"));
        mode = 0;
        run(40);
        CHECK(printed("ESTOP,0\r\n"));
    }

    // Released at power-up.
    boot(HIGH);
    CHECK(ledGreen());
    CHECK(Serial.out == "\r\nRESET,unknown\r\nESTOP,0\r\n");
    // The FFT gets the rate the samples really had, also when micros() wraps
    // inside them. Here a conversion takes 112 us, or 100 us.
    mode = 3;
    CH5.EN = 0;
    hostUsStep = 0;
    hostOnAnalogRead = convert;
    for (uint32_t us : {112, 100})
        for (uint32_t before : {4000000u, 5000u, 1u, 0u})
        {
            conversionUs = us;
            hostUs = 0 - before;
            hostFftRate = 0;
            loop();
            CHECK(fabs(hostFftRate - 1e6 / us) < 0.01);
        }
    hostOnAnalogRead = nullptr;
    mode = 0;
    // Two lines at once are two commands, one per pass.
    Serial.in = "2,3\n2,0\n";
    serialEvent();
    CHECK(mode == 3 && Serial.in == "2,0\n");
    loop();
    serialEvent();
    CHECK(mode == 0 && Serial.in.empty());
    loop();
    return checkReport("test_estop");
}
