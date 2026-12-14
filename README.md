\# Estudos de Zephyr RTOS



Codigos dos meus estudos de Zephyr e C em sistemas embarcados (ESP32).



\## sumo-sensor-sharp

Sensor de distancia Sharp GP2Y0A41SK0F lido pelo ADC, com 3 LEDs que indicam a proximidade e um botao que troca o modo (desligado, barra e alerta). Usa threads e semaforos.



Ligacao (ESP32 DevKit V1):

\- Sensor Sharp: saida no GPIO 34, alimentacao em 5 V (VIN) e GND

\- LEDs: GPIO 25, 26 e 27 (cada um com resistor)

\- Botao: GPIO 32 ao GND

