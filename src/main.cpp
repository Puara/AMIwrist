/* GuitarAMI M5StickC - Main file
 * Edu Meneses
 * IDMIL - McGill University (2022)
 * Société des Arts Technologiques (SAT) - 2025 
 *
 * Info on the M5StickC: 
 *    https://shop.m5stack.com/products/stick-c
 *    https://github.com/m5stack/M5StickC
 */

#include <Arduino.h>
#include <puara.h>
#include <puara_device.hpp> // have to include this to use reboot_with_delay()
#include "puara_defaults.h"
#include <atomic>
#include <iostream>
#include <M5Unified.h>
#include <puara/gestures.h>
#include <puara/utils.h>

Puara puara;
puara_gestures::Jab3D jab;
puara_gestures::Shake3D shake;
puara_gestures::Tilt_Roll tilt_roll;

// Orientation for /ypr. The filter follows fast turns with the gyroscope and
// corrects its tilt and roll with the accelerometer.
puara_gestures::MahonyQuaternionFilter orientation;
puara_gestures::Tilt_Roll orientation_tilt_roll;
// Rate that the gyroscope reads at rest, averaged over 25 samples (2 seconds).
puara_gestures::utils::GyroCalibration gyro_calibration(25, 1.0);

int m5button = 0;
puara_gestures::Button button(&m5button);

struct Discretizers {
    struct Axes {
        puara_gestures::utils::Discretizer<double> x;
        puara_gestures::utils::Discretizer<double> y;
        puara_gestures::utils::Discretizer<double> z;

        // True when at least one axis changed. Every axis is read each time, so
        // that each of them remembers its last value.
        bool isNew(double newX, double newY, double newZ) {
            bool changed = x.isNew(newX);
            changed |= y.isNew(newY);
            changed |= z.isNew(newZ);
            return changed;
        }
    };
    Axes jab;
    Axes shake;
    puara_gestures::utils::Discretizer<unsigned int> count;
    puara_gestures::utils::Discretizer<unsigned int> tap;
    puara_gestures::utils::Discretizer<unsigned int> dtap;
    puara_gestures::utils::Discretizer<unsigned int> ttap;
    puara_gestures::utils::Discretizer<unsigned int> time;
} discretizer;

byte led_pin = 10;
bool lcd_on = false;

#include <WiFiUdp.h>
#include <OSCBundle.h>

WiFiUDP Udp;
OSCBundle oscBundle;

// Where the OSC messages go. An empty address or 0.0.0.0 turns a destination off.
struct OSCDestination {
    std::string ip;
    uint16_t port = 0;

    bool ready() const { return !ip.empty() && ip != "0.0.0.0"; }
};
OSCDestination destination1, destination2;

// The web server saves the settings from its own task, so it only raises this
// flag, and loop() reads the new values.
std::atomic<bool> settingsChanged{false};

struct OSCNamespace {
    OSCNamespace() {}

    OSCNamespace(const std::string& prefix) :
        accl(prefix + "/accl"),
        gyro(prefix + "/gyro"),
        jab(prefix + "/jab"),
        shake(prefix + "/shake"),
        ypr(prefix + "/ypr"),
        roll(prefix + "/roll"),
        tilt(prefix + "/tilt"),
        button(prefix + "/button"),
        count(prefix + "/count"),
        tap(prefix + "/tap"),
        dtap(prefix + "/dtap"),
        ttap(prefix + "/ttap"),
        time(prefix + "/time")
    {}

    std::string accl;
    std::string gyro;
    std::string jab;
    std::string shake;
    std::string ypr;
    std::string roll;
    std::string tilt;
    std::string button;
    std::string count;
    std::string tap;
    std::string dtap;
    std::string ttap;
    std::string time;
} OSCnamespace;


///////////
// Extra //
///////////

void printFloatArray(float* myArray, int arraySize) {
    Serial.print("[");
    for (int i = 0; i < arraySize; i++) {
        Serial.print(myArray[i]);
        if (i < arraySize - 1) {
            Serial.print(", ");
        }
    }
    Serial.println("]");
}

void readSettings() {
    destination1.ip = puara.getVarText("oscIP1");
    destination1.port = puara.getVarNumber("oscPORT1");
    destination2.ip = puara.getVarText("oscIP2");
    destination2.port = puara.getVarNumber("oscPORT2");
    Udp.begin(puara.getVarNumber("localPORT"));

    jab.threshold(puara.getVarNumber("jabThreshold"));
    shake.threshold(puara.getVarNumber("shakeThreshold"));
}

// Adds a message with three values. They are sent as 32-bit floats, because some
// OSC programs do not read doubles.
void addMessage(const std::string& address, float x, float y, float z) {
    oscBundle.add(address.c_str()).add(x).add(y).add(z);
}

void sendBundle(const OSCDestination& destination) {
    if (destination.ready()) {
        Udp.beginPacket(destination.ip.c_str(), destination.port);
        oscBundle.send(Udp);
        Udp.endPacket();
    }
}


///////////
// SETUP //
///////////

void setup() {
    #ifdef Arduino_h
        Serial.begin(115200);
    #endif

    // Initialize the M5StickC
    auto cfg = M5.config();
    M5.begin(cfg);
    M5.Lcd.fillScreen(BLACK);
    lcd_on = true;
    M5.Lcd.setCursor(0,0);
    M5.Lcd.setTextColor(ORANGE);
    M5.Lcd.setRotation(3);
    M5.Lcd.setTextSize(2);
    M5.Lcd.printf("Booting...\n\n");

    // Default configuration and settings of this device (see puara_defaults.h)
    puara.set_default_config_json(puara_default_config);
    puara.set_default_settings_json(puara_default_settings);
    puara.start();

    readSettings();
    puara.set_settings_changed_handler([] { settingsChanged = true; });

    std::cout << "\n"
    << "AMIwrist module - Puara framework\n"
    << "Edu Meneses\n"
    << "IDMIL - CIRMMT - McGill University\n"
    << "Societe des Arts Tecnologiques (SAT)\n"
    << "module ID: " << puara.dmi_name() << "\n"
    << "\n"
    << "Booting System...\n\n"
    << std::endl;

    new (&OSCnamespace) OSCNamespace(("/" + puara.dmi_name()).c_str());

    M5.Lcd.printf(puara.dmi_name().c_str());

    // Setting Deep sleep wake button
    //     esp_sleep_enable_ext0_wakeup(GPIO_NUM_15,0); // 1 = High, 0 = Low
        
    printf("\nBoot complete\n");

    delay(puara.getVarNumber("lcdDelay"));
    M5.Lcd.fillScreen(BLACK); lcd_on = true;
    M5.Lcd.setCursor(0,0);
    M5.Lcd.setTextSize(2);
    M5.Lcd.printf("Done!\n\n");
    M5.Lcd.setTextSize(3);
    M5.Lcd.printf("Have\n"); M5.Lcd.printf("Fun!\n");
    M5.Lcd.setCursor(0,0);
    M5.Lcd.setTextSize(3);
    delay(puara.getVarNumber("lcdDelay"));
    M5.Lcd.fillScreen(BLACK);
    M5.Power.Axp192.setLDO2(0);
    M5.Power.Axp192.setLDO3(0);
    lcd_on = false;
}


//////////
// LOOP //
//////////

void loop() {

    if (settingsChanged.exchange(false)) {
        readSettings();
    }

    M5.update();
    auto imu_update = M5.Imu.update();
    button.update();

    if (imu_update){
        auto data = M5.Imu.getImuData();
        M5.Power.getBatteryLevel();

        jab.update(data.accel.x, data.accel.y, data.accel.z);
        shake.update(data.accel.x, data.accel.y, data.accel.z);

        tilt_roll.update(data.accel.x, data.accel.y, data.accel.z);

        // Time since the previous sample, in seconds (0 for the first one)
        static uint32_t lastSampleMicros = data.usec;
        const double period = (data.usec - lastSampleMicros) * 1.0e-6;
        lastSampleMicros = data.usec;

        const puara_gestures::Coord3D accel{data.accel.x, data.accel.y, data.accel.z};
        const puara_gestures::Coord3D gyro{data.gyro.x, data.gyro.y, data.gyro.z};
        // Nothing else corrects the yaw, so it would drift with the rate that the
        // gyroscope reads at rest. The first 2 seconds at rest measure this rate,
        // then the filter starts again and the yaw returns to 0.
        if (!gyro_calibration.calibrated && gyro_calibration.update(gyro)) {
            orientation.reset();
        }
        orientation.startOrUpdate({accel, gyro_calibration.apply(gyro), {}}, period, true);
        orientation_tilt_roll.update(orientation.up());
        double x_angle, y_angle, yaw;
        orientation.getEulerRadians(x_angle, y_angle, yaw);

        addMessage(OSCnamespace.accl, data.accel.x, data.accel.y, data.accel.z);
        addMessage(OSCnamespace.gyro, data.gyro.x, data.gyro.y, data.gyro.z);
        if (discretizer.jab.isNew(jab.x.current_value(),
                                  jab.y.current_value(),
                                  jab.z.current_value())) {
            addMessage(OSCnamespace.jab,
                       jab.x.current_value(),
                       jab.y.current_value(),
                       jab.z.current_value());
        }
        if (discretizer.shake.isNew(shake.x.current_value(),
                                    shake.y.current_value(),
                                    shake.z.current_value())) {
            addMessage(OSCnamespace.shake,
                       shake.x.current_value(),
                       shake.y.current_value(),
                       shake.z.current_value());
        }

        // The yaw grows clockwise. The two other angles are those of /tilt and
        // /roll, with less influence from the acceleration of the hand.
        addMessage(OSCnamespace.ypr,
                   -yaw,
                   orientation_tilt_roll.current_tilt_value(),
                   orientation_tilt_roll.current_roll_value());

        oscBundle.add(OSCnamespace.roll.c_str()).add(float(tilt_roll.current_roll_value()));
        oscBundle.add(OSCnamespace.tilt.c_str()).add(float(tilt_roll.current_tilt_value()));
    }

    if (M5.BtnA.wasChangePressed()) {
        if (M5.BtnA.wasPressed()) {
            m5button = 1;
            oscBundle.add(OSCnamespace.button.c_str()).add(int32_t{1});
        } else if (M5.BtnA.wasReleased()) {
            m5button = 0;
            oscBundle.add(OSCnamespace.button.c_str()).add(int32_t{0});
        } 
    }

    if (discretizer.count.isNew(button.count)) {
        oscBundle.add(OSCnamespace.count.c_str()).add(button.count);
    }
    if (discretizer.tap.isNew(button.tap)) {
        oscBundle.add(OSCnamespace.tap.c_str()).add(button.tap);
    }
    if (discretizer.dtap.isNew(button.doubleTap)) {
        oscBundle.add(OSCnamespace.dtap.c_str()).add(button.doubleTap);
    }
    if (discretizer.ttap.isNew(button.tripleTap)) {
        oscBundle.add(OSCnamespace.ttap.c_str()).add(button.tripleTap);
    }
    if (discretizer.time.isNew(button.pressTime)) {
        oscBundle.add(OSCnamespace.time.c_str()).add(button.pressTime);
    }

    sendBundle(destination1);
    sendBundle(destination2);
    oscBundle.empty();


    // Show LCD instructions
    if (M5.BtnB.wasPressed()) {
        M5.Power.Axp192.setLDO2(2800);
        M5.Power.Axp192.setLDO3(3000);
        M5.Lcd.fillScreen(BLACK); lcd_on = true;
        M5.Lcd.setCursor(0,0);
        M5.Lcd.setTextSize(1);
        M5.Lcd.printf("- Release for info\n\n"
                      "- Hold Power button to\n"
                      "  turn off");
    }

    // // Check if setup mode has been called
    // if (M5.BtnB.pressedFor(6000)) {
    //     printf("\nLong button B press, entering setup mode\n\n");
    //     M5.Lcd.fillScreen(BLACK); lcd_on = true;
    //     M5.Lcd.setCursor(0,0);
    //     M5.Lcd.setTextSize(2);
    //     M5.Lcd.printf("Entering\nsetup\nmode...");
    //     puara.set_persistentAP(true);
    //     puara.write_config_json();
    //     PuaraAPI::Device{}.reboot_with_delay();
    // }

    // LCD info
    if (M5.BtnB.wasReleased()) {
        M5.Lcd.fillScreen(BLACK); lcd_on = true;
        M5.Lcd.setCursor(0,0);
        M5.Lcd.setTextSize(1);
        M5.Lcd.printf("%s\n \n", puara.dmi_name().c_str());
        M5.Lcd.setTextSize(3);
        M5.Lcd.printf("Bat:%u%%\n", M5.Power.getBatteryLevel());
        M5.Lcd.setTextSize(1);
        M5.Lcd.printf("charging: %d\n\n", M5.Power.isCharging());
        M5.Lcd.printf("Setup | IP: ");
        M5.Lcd.printf("%s\n", puara.staIP().c_str());
        M5.Lcd.println("            192.168.4.1");
    }

    // turn LCD off after inactivity
    if (M5.BtnB.releasedFor(puara.getVarNumber("lcdDelay")) &&  lcd_on == true) {
        M5.Lcd.fillScreen(BLACK);
        M5.Power.Axp192.setLDO2(0);
        M5.Power.Axp192.setLDO3(0);
        lcd_on = false;
    }

    //Serial.println( esp_get_free_heap_size() );

    // run at 12.5 Hz since the ESP32-Pico-D4 is not very powerful
    vTaskDelay(80 / portTICK_PERIOD_MS);
}
