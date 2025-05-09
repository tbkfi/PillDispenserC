# PillDispenserC
## SI-E Project
Group members: Matías Villa Lemes, Phoebe Kuusijärvi, Tuomo Björk.
[Project Report](https://metropoliafi-my.sharepoint.com/:w:/g/personal/tuomob_metropolia_fi/ESMGlAUy8MNKhtDYp2b70XUBBEPZKpSGK42q-b4K0jdYjQ?e=bbJPV0)

### Documentation
- Project description and value proposition.
- Software operation logic
    - Summary
    - Flowcharts
- Teamwork documentation (division of labour, review and evaluation)

## Project
### Description
An automated pill-dispenser with 8 slots (one reserved for calibration) with which to dispense daily medication to a patient. The dispenser is to turn at a set time daily, so the patient can receive their medication on time.

The device is controlled by an RP2040, the wheel compartment is advanced with a stepper motor and its alignment is validated using an optical fork under the wheel, dispension of pills is confirmed using a piezoelectric sensor below the dispension slot. Device state is stored in non-volatile memory on EEPROM (I2C), and logs are sent to a server using LoRaWAN (UART) for remote monitoring and logging.

### Value Proposition
Automatic and unattended daily delivery of medication guarantees timeliness even if staff are busy. This works to reduce human-borne errors during the delivery and the related administration of the medication by consolidating the work related to medication refills, reducing the workload of staff for this critical task on a continued basis. 

Remote logging via a LoRaWAN link to a central server makes remote monitoring possible. This reduces the administrative burden of logging, making it possible to verify remotely that medication was dispensed on time successfully from the machine to the patient in question. 

### Goals


#### Minimum

1. Uncalibrated
    - Begin with button press.
    - Turn one full revolution and align sensor-slot at drop.
    - Blink LEDs during calibration.
2. Ready/Operational
    - Keep LEDs on after calibration, to indicate readiness.
    - Pressing a button will begin dispension cycle (for testing: once every 30s).
    - Piezo-sensor is used to validated if a pill was actually dropped.
        - error-case: Blink LEDs 5 times.
3. Finished
    - Set device status as uncalibrated after 7 full turns.

#### Advanced
1. Track and update device-state using non-volatile memory.
    - Device can detect if it was reset mid-turn.
        - Automatic recalibration if reset during a turn, without dispensing pills during the process.
2. LoRaWAN connectivity and TX of updates to server.
    - Update points: boot, dispension, dispenser empty, power-off during operation.

### Build Instructions
The program is tested to be buildable as-is within CLion, or via CLI using cmake. Note that `CMakeLists.txt` expects to have pico-sdk available within the same directory as this projects root (`/../pico-sdk`). If this is an issue, you must modify the `CMakeLists.txt` to fit your needs!

### Software Logic
Working file for group members on flowcharts is [here](https://drive.google.com/file/d/1i0RLyp7xUHbSiGLMxyKmmjbEQw7UoNCl/view?usp=sharing).

