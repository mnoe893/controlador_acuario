# Controlador de acuario

Sistema embebido basado en un ESP32-C3 SuperMini, diseñado para automatizar los ciclos de iluminación y monitorear la temperatura de un acuario.

## Funcionalidades

- Monitoreo de la temperatura del agua en tiempo real.
- Configuración de horarios de encendido y apagado de la iluminación, y temperaturas máximas y mínimas.
- Almacenamiento de los parámetros en memoria no volátil.

## Hardware

- ESP32-C3 SuperMini.
- Sensor de temperatura DS18B20.
- Pantalla OLED SSD1306.
- Módulo RTC DS3231.
- Encoder rotativo con pulsador.
- Buzzer.

## Software

Firmware desarrollado en C++ utilizando el framework Arduino, con comunicación I²C, OneWire y almacenamiento no volatil mediante Preferences.
