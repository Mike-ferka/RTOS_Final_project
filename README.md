# Lab 2: Audio Sine Wave Generator

## LM386  Wiring Instructions Amplifier Circuit
*Refer to LM386 Datasheet Figure 9-1 (Gain = 20)*

* **Pin 2 (- INPUT):** Connect to **GND**.
* **Pin 3 (+ INPUT):** Connect to **PA4** (DAC Output). 
    * *Note:* It is highly recommended to place a **10µF Capacitor** in series between PA4 and Pin 3 to block DC offset, and a **10k Potentiometer** for volume control (DAC -> Pot -> Amp).
* **Pin 4 (GND):** Connect to **GND** on Nucleo.
* **Pin 5 (Vout):** Output to speaker.
    * **Must** use a **250µF capacitor** in series (Positive leg to Pin 5, Negative leg to Speaker +).
    * Also add a **Snubber Circuit** (0.05µF cap + 10Ω resistor in series) from Pin 5 to GND to prevent oscillation.
* **Pin 6 (Vs):** Connect to **+5V** on Nucleo.
* **Speaker:** Connect positive wire to the output capacitor, negative wire to GND.




![alt text](images/LM386-pinout-configuration.png)
![alt text](images/LM386-schematic.png)
![alt text](images/nulceo-pinout-diagram.png)