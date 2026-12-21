# Chloro-Guard: Electrochemical Chloride-Selective Smart Diverter

**Chloro-Guard** is a low-cost, bench-scale electrochemical water-monitoring and automatic diversion prototype developed by **Team IGNITE X5** at KPR Institute of Engineering and Technology, Coimbatore.

Unlike general-purpose TDS meters that only measure aggregate dissolved ions, Chloro-Guard uses an **Ag/AgCl electrode arrangement** to estimate chloride ($\text{Cl}^-$) concentration upstream and automatically divert high-chloride water away from the main storage tank.

---

## Key Features
* **Chloride-Selective Sensing:** Uses an Ag/AgCl indicator electrode and reference electrode modeled on the Nernst equation ($E = E^0 - 59.16\text{ mV} \times \log_{10}[\text{Cl}^-]$).
* **Signal Conditioning:** LM358 unity-gain buffer with a 1.65 V virtual-ground reference and RC filter (10 kΩ + 100 nF) to isolate and stabilize the electrode signal.
* **Embedded Processing:** ESP32 averages 60 ADC samples and applies a two-point logarithmic calibration (30 mg/L and 300 mg/L).
* **Automatic Diversion with Hysteresis:** Configured with a **250 mg/L** decision threshold (referencing BIS IS 10500) and a **30 mg/L** hysteresis band to prevent rapid valve chatter.
* **Live Status Indication:** 0.96-inch I2C OLED display for real-time mg/L and valve state, plus red/green LEDs.

---

## System Architecture
`Water Inlet (5V Pump)` → `Ag/AgCl + Reference Electrodes` → `LM358 Buffer + RC Stage` → `ESP32 (ADC + Nernst Calibration)` → `OLED + LEDs & MG996R Servo Diverter`

* **≤ 250 mg/L (Safe):** Green LED ON → Routed to **Main Tank**
* **> 250 mg/L (High Chloride):** Red LED ON → Servo rotates 90° → Routed to **Bypass Sump**

---

## Hardware & Pinout (ESP32)

| Module / Signal | ESP32 Pin | Function |
| :--- | :--- | :--- |
| **LM358 Buffer Output** | GPIO 34 | Chloride analog signal input (via 10 kΩ + 100 nF) |
| **0.96" I2C OLED** | GPIO 21 / GPIO 22 | Displays live mg/L and operating mode |
| **MG996R Servo** | GPIO 13 (Ext. 5 V) | Actuates diverter valve (90° on divert) |
| **Red / Green LEDs** | GPIO 12 / GPIO 14 | Bypass / Safe visual indicators (220 Ω resistors) |
| **Reference Arrangement** | LM358 Pin 7 (1.65 V) | Virtual-ground reference |

---

## Prototype Demonstration & Cost
During bench-top testing, clean water registered ~40 mg/L (Green LED, main tank). After adding salt, the OLED displayed **474 mg/L** with **`MODE: DIVERT (>250)`**, activating the red LED and bypass route.

| Cost Category | Amount (₹) |
| :--- | :--- |
| Electronics & Power | 1,350 |
| Probe Materials | 225 |
| Plumbing & Model | 210 |
| **Total** | **1,785** |

*Note: This is a proof-of-concept prototype. The displayed readings are demonstration observations rather than certified laboratory measurements.*

---

## Documentation
* [Full Project Report (PDF)](docs/Chloro_Guard_Project_Report-1.pdf)

## Future Scope
* Multi-point laboratory validation, temperature compensation, and long-term drift testing.
* Waterproof enclosure and upgrading the servo diverter to a 12 V motorized ball valve.
* Implementing true proportional-flow auto-blending and remote IoT data logging.

---

## Prototype Visualization
![Chloro-Guard Prototype Concept](images/prototype_concept.png)
*AI-generated concept visualization of the Chloro-Guard bench-top setup.*

---

## Team IGNITE X5
* **Gowshika T** (26CH015)
* **Godfrey Jude J** (26CH014)
* **Chandru S S** (26EC034)
* **Praveenkumar K** (26EE043)
* **Ram Charan A** (26IT125)

*Supervised by Mrs. R. Jagadeeshwari, Department of Chemical Engineering, KPR Institute of Engineering and Technology.*
