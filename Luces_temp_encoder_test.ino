#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <RTClib.h>
#include <Preferences.h>
#include <math.h>
#include "CicloLuz.h"

// ==================== PINOUT ====================

#define DS_PIN     0
#define ENC_A      1
#define ENC_B      3
#define ENC_SW     4
#define SDA_PIN    5
#define SCL_PIN    6
#define BUZZER    10

#define OLED_ADDR 0x3C
#define PASOS_ENCODER 4
#define FREQ_ENCODER      800  // Frecuencia del pitido (Hz)
#define DURACION_ENCODER   50  // Duracion del pitido (ms)
// ==================== CONFIGURACION ====================

Preferences preferencias;

float TEMP_MIN = 20.0;
float TEMP_MAX = 26.0;

#define PASO_TEMP 0.5
#define LIMITE_INFERIOR 0.0
#define LIMITE_SUPERIOR 40.0

bool modoEdicion = false;

#define FREQ_BUZZER 2000
#define DURACION_BUZZER 100
#define PAUSA_NOTAS 30
// ==================== PERIFERICOS ====================

Adafruit_SSD1306 display(128, 64, &Wire, -1);

OneWire oneWire(DS_PIN);
DallasTemperature sensor(&oneWire);

RTC_DS3231 rtc;

bool oledOK = false;
bool rtcOK = false;

// ==================== PANTALLAS ====================

enum Pantalla {
    TEMPERATURA,
    CONFIGURACION
};

Pantalla pantallaActual = TEMPERATURA;

unsigned long ultimaActualizacionHora = 0;
// ==================== MENU ====================

enum OpcionMenu {
    MENU_TEMP_MIN,
    MENU_TEMP_MAX,
    MENU_APAGADO,
    MENU_ENCENDIDO,
    MENU_HORA_ACTUAL,
    MENU_VOLVER
};

const int CANT_OPCIONES = 6;
const int FILAS_VISIBLES = 4;

int opcionActual = 0;
int scrollMenu = 0;

bool dentroMenu = false;

// Horarios expresados en minutos desde medianoche
int horaEncendido = 8 * 60;   // 08:00
int horaApagado = 20 * 60;    // 20:00

#define PASO_HORA 15

int horaEdicion = 0;
int minutoEdicion = 0;
bool editandoMinutos = false;

const char* opcionesMenu[] = {
    "Temp. min.",
    "Temp. max.",
    "Apagado",
    "Encendido",
    "Hora actual",
    "Volver"
};
// ==================== TEMPERATURA ====================

float temperatura = DEVICE_DISCONNECTED_C;

bool midiendo = false;
bool emitirMelodia = false;

unsigned long inicioMedicion = 0;

// ==================== BUZZER ====================

bool buzzerEncendido = false;
unsigned long inicioBuzzer = 0;

// ==================== MELODIAS ====================

// Vivaldi - La Primavera (Allegro)
// Do mayor, adaptacion para buzzer

const int melodiaAlegre[] = {
    659, 659, 698, 784,
    784, 659
};

const int duracionAlegre[] = {
    100, 100, 100, 100,
    100, 100, 200
};

// Vivaldi - El Invierno (Largo)
// Adaptacion lenta para buzzer

const int melodiaTriste[] = {
    440, 523, 494,
    494, 440
};

const int duracionTriste[] = {
    400, 150, 150,
    400, 600
};

// Error del sensor

const int melodiaError[] = {
    500, 500, 500
};

const int duracionError[] = {
    100, 100, 100
};
// Variables del reproductor

const int* notas = nullptr;
const int* duraciones = nullptr;

int cantidadNotas = 0;
int notaActual = 0;

bool reproduciendo = false;
bool pausaNota = false;

unsigned long inicioNota = 0;

// ==================== ENCODER ====================

uint8_t estadoAnterior = 0;
int pasosEncoder = 0;

const int8_t tablaEncoder[16] = {
     0, -1,  1,  0,
     1,  0,  0, -1,
    -1,  0,  0,  1,
     0,  1, -1,  0
};

// Pulsador
bool estadoSW = HIGH;
bool anteriorSW = HIGH;

unsigned long tiempoRebote = 0;

// ==================== DISPLAY ====================

void textoCentrado(String texto, int y, int tamano) {

    int16_t x1, y1;
    uint16_t w, h;

    display.setTextSize(tamano);

    display.getTextBounds(
        texto, 0, y,
        &x1, &y1, &w, &h
    );

    display.setCursor((128 - w) / 2, y);
    display.print(texto);
}
String formatearHora(int minutos) {

    char texto[6];

    snprintf(
        texto,
        sizeof(texto),
        "%02d:%02d",
        minutos / 60,
        minutos % 60
    );

    return String(texto);
}


String valorOpcion(int opcion) {

    switch (opcion) {

        case MENU_TEMP_MIN:
            return String(TEMP_MIN, 1) + (char)248 + "C";

        case MENU_TEMP_MAX:
            return String(TEMP_MAX, 1) + (char)248 + "C";

        case MENU_APAGADO:
            return formatearHora(horaApagado);

        case MENU_ENCENDIDO:
            return formatearHora(horaEncendido);

        case MENU_HORA_ACTUAL: {
            if (!rtcOK) return "Error";
            if (modoEdicion && opcionActual == MENU_HORA_ACTUAL) {
                return formatearHora(horaEdicion * 60 + minutoEdicion);
            }
            DateTime ahora = rtc.now();
            return formatearHora(ahora.hour() * 60 + ahora.minute());
        }

        default:
            return "";
    }
}


void dibujarMenu() {

    display.setTextSize(1);
    display.setTextWrap(false);

    for (int fila = 0; fila < FILAS_VISIBLES; fila++) {

        int opcion = scrollMenu + fila;

        if (opcion >= CANT_OPCIONES) break;

        int y = 16 + fila * 12;

        bool seleccionada = opcion == opcionActual;

        if (seleccionada) {

            if (modoEdicion) {

                // Marco durante la edicion
                display.drawRect(
                    0, y, 122, 12, SSD1306_WHITE
                );

                display.setTextColor(SSD1306_WHITE);
            }

            else {

                // Resaltado durante la navegacion
                display.fillRect(
                    0, y, 122, 12, SSD1306_WHITE
                );

                display.setTextColor(SSD1306_BLACK);
            }
        }

        else {

            display.setTextColor(SSD1306_WHITE);
        }

        // Nombre de la opcion
        display.setCursor(3, y + 2);
        display.print(opcionesMenu[opcion]);

        // Valor alineado a la derecha
        String valor = valorOpcion(opcion);

        display.setCursor(
            119 - valor.length() * 6,
            y + 2
        );

        display.print(valor);

        if (seleccionada && modoEdicion && opcion == MENU_HORA_ACTUAL) {
            int x = 119 - 5 * 6 + (editandoMinutos ? 18 : 0);
            display.drawFastHLine(x, y + 10, 11, SSD1306_WHITE);
        }
    }

    display.setTextColor(SSD1306_WHITE);

    // Barra de desplazamiento
    display.drawRect(125, 16, 3, 48, SSD1306_WHITE);

    int alturaBarra =
        46 * FILAS_VISIBLES / CANT_OPCIONES;

    int posicionBarra =
        (46 - alturaBarra) * scrollMenu /
        (CANT_OPCIONES - FILAS_VISIBLES);

    display.fillRect(
        126,
        17 + posicionBarra,
        1,
        alturaBarra,
        SSD1306_WHITE
    );
}
// ==================== CICLO DE LUZ ====================

CicloLuz calcularCicloLuz(int horaActual) {

    CicloLuz ciclo = {};

    // Duracion del periodo diurno
    int duracionDia =
        (horaApagado - horaEncendido + 1440) % 1440;

    // Horarios iguales: ciclo deshabilitado
    if (duracionDia == 0) {

        ciclo.valido = false;
        return ciclo;
    }

    ciclo.valido = true;

    int duracionNoche = 1440 - duracionDia;

    int tiempoDesdeEncendido =
        (horaActual - horaEncendido + 1440) % 1440;

    ciclo.encendido =
        tiempoDesdeEncendido < duracionDia;

    if (ciclo.encendido) {

        ciclo.progreso =
            (float)tiempoDesdeEncendido / duracionDia;

        ciclo.minutosRestantes =
            duracionDia - tiempoDesdeEncendido;
    }

    else {

        int tiempoDesdeApagado =
            (horaActual - horaApagado + 1440) % 1440;

        ciclo.progreso =
            (float)tiempoDesdeApagado / duracionNoche;

        ciclo.minutosRestantes =
            duracionNoche - tiempoDesdeApagado;
    }

    return ciclo;
}// ==================== ICONOS ====================

void dibujarSol(int x, int y) {

    display.fillCircle(
        x, y, 3, SSD1306_WHITE
    );

    // Ocho rayos
    for (int i = 0; i < 8; i++) {

        float angulo = i * PI / 4.0;

        int x1 = x + round(4 * cos(angulo));
        int y1 = y + round(4 * sin(angulo));

        int x2 = x + round(6 * cos(angulo));
        int y2 = y + round(6 * sin(angulo));

        display.drawLine(
            x1, y1, x2, y2, SSD1306_WHITE
        );
    }
}


void dibujarLuna(int x, int y) {

    // Circulo principal
    display.fillCircle(
        x, y, 5, SSD1306_WHITE
    );

    // Recorte para formar la media luna
    display.fillCircle(
        x + 3, y - 2, 4, SSD1306_BLACK
    );
}


void dibujarSemicirculo() {

    const int centroX = 64;
    const int centroY = 56;
    const int radio = 34;

    // Semicirculo punteado
    for (int grados = 0; grados <= 180; grados += 5) {

        float angulo = grados * PI / 180.0;

        int x = centroX + round(radio * cos(angulo));
        int y = centroY - round(radio * sin(angulo));

        display.drawPixel(
            x, y, SSD1306_WHITE
        );
    }
}// ==================== PANTALLA PRINCIPAL ====================


void dibujarPantallaPrincipal() {

    // Temperatura en la zona amarilla
    if (midiendo) {

        textoCentrado("Midiendo...", 4, 1);
    }

    else if (temperatura == DEVICE_DISCONNECTED_C) {

        textoCentrado("Error sensor", 4, 1);
    }

    else {

        String texto = String(temperatura, 1);

        texto += (char)248;
        texto += "C";

        textoCentrado(texto, 0, 2);
    }

    // Verificar RTC
    if (!rtcOK) {

        textoCentrado("Error RTC", 35, 2);
        return;
    }

    DateTime ahora = rtc.now();

    int minutosActuales =
        ahora.hour() * 60 + ahora.minute();

    CicloLuz ciclo =
        calcularCicloLuz(minutosActuales);

    // Dibujar arco
    dibujarSemicirculo();

    if (ciclo.valido) {

        // Calcular posicion angular
        float angulo = PI * (1.0 - ciclo.progreso);

        const int centroX = 64;
        const int centroY = 56;
        const int radio = 34;

        int x = centroX + round(radio * cos(angulo));
        int y = centroY - round(radio * sin(angulo));

        // Borrar el arco debajo del icono
        display.fillCircle(
            x, y, 6, SSD1306_BLACK
        );

        // Dibujar sol o luna
        if (ciclo.encendido) {

            dibujarSol(x, y);
        }

        else {

            dibujarLuna(x, y);
        }
    }

    // Hora actual debajo del arco
    textoCentrado(
        formatearHora(minutosActuales),
        45,
        1
    );
}

void actualizarDisplay() {

    if (!oledOK) return;

    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);

    switch (pantallaActual) {

        case TEMPERATURA:

            dibujarPantallaPrincipal();

            break;

        case CONFIGURACION:

            textoCentrado("Config.", 0, 2);

            if (dentroMenu) {

                dibujarMenu();
            }

            else {

                display.drawLine(
                    0, 18, 127, 18, SSD1306_WHITE
                );

                textoCentrado("Configuracion", 27, 1);
                textoCentrado("MENU", 38, 2);
                textoCentrado("Pulsar para entrar", 56, 1);
            }

            break;
    }

    display.display();
}
// ==================== REPRODUCTOR DE MELODIAS ====================

void reproducirMelodia(
    const int* melodia,
    const int* tiempos,
    int cantidad
) {

    noTone(BUZZER);
    buzzerEncendido = false;

    notas = melodia;
    duraciones = tiempos;

    cantidadNotas = cantidad;
    notaActual = 0;

    reproduciendo = true;
    pausaNota = false;

    tone(BUZZER, notas[notaActual]);

    inicioNota = millis();
}

void actualizarMelodia() {

    if (!reproduciendo) return;

    unsigned long transcurrido =
        millis() - inicioNota;

    // Nota sonando
    if (!pausaNota) {

        if (transcurrido >= duraciones[notaActual]) {

            noTone(BUZZER);

            // Finalizar despues de la ultima nota
            if (notaActual + 1 >= cantidadNotas) {

                reproduciendo = false;
                return;
            }

            pausaNota = true;
            inicioNota = millis();
        }
    }

    // Silencio entre notas
    else if (transcurrido >= PAUSA_NOTAS) {

        notaActual++;

        tone(BUZZER, notas[notaActual]);

        pausaNota = false;
        inicioNota = millis();
    }
}

// Seleccionar melodia segun temperatura


void sonidoTemperatura() {

    if (temperatura == DEVICE_DISCONNECTED_C) {

        Serial.println("Estado: ERROR");

        reproducirMelodia(
            melodiaError,
            duracionError,
            sizeof(melodiaError) / sizeof(int)
        );
    }

    else if (temperatura >= TEMP_MIN &&
             temperatura <= TEMP_MAX) {

        Serial.println("Vivaldi: Primavera");

        reproducirMelodia(
            melodiaAlegre,
            duracionAlegre,
            sizeof(melodiaAlegre) / sizeof(int)
        );
    }

    else {

        Serial.println("Vivaldi: Invierno");

        reproducirMelodia(
            melodiaTriste,
            duracionTriste,
            sizeof(melodiaTriste) / sizeof(int)
        );
    }
}

// ==================== TEMPERATURA ====================

void solicitarTemperatura() {

    if (midiendo) return;

    sensor.requestTemperatures();

    inicioMedicion = millis();
    midiendo = true;

    actualizarDisplay();
}

void leerTemperatura() {

    if (!midiendo) return;

    if (millis() - inicioMedicion >= 750) {

        temperatura = sensor.getTempCByIndex(0);
        midiendo = false;

        if (temperatura == DEVICE_DISCONNECTED_C) {

            Serial.println("ERROR: DS18B20 desconectado");
        }

        else {

            Serial.print("Temperatura: ");
            Serial.print(temperatura, 2);
            Serial.println(" C");
        }

        if (pantallaActual == TEMPERATURA) {

            actualizarDisplay();
        }

        if (emitirMelodia) {

            sonidoTemperatura();
            emitirMelodia = false;
        }
    }
}

// ==================== RTC ====================

void actualizarHora() {

    if (pantallaActual != TEMPERATURA &&
        !(pantallaActual == CONFIGURACION && dentroMenu && !modoEdicion)) return;

    if (millis() - ultimaActualizacionHora >= 1000) {

        ultimaActualizacionHora = millis();

        actualizarDisplay();
    }
}

// ==================== BUZZER ====================

void activarBuzzer() {

    if (reproduciendo) return;

    tone(BUZZER, FREQ_ENCODER);

    inicioBuzzer = millis();
    buzzerEncendido = true;
}

void actualizarBuzzer() {

    if (buzzerEncendido &&
        millis() - inicioBuzzer >= DURACION_ENCODER) {

        noTone(BUZZER);
        buzzerEncendido = false;
    }
}

// ==================== CAMBIO DE PANTALLA ====================
void cambiarPantalla(int direccion) {

    if (!dentroMenu) {

        int nuevaPantalla =
            ((int)pantallaActual + direccion + 2) % 2;

        pantallaActual = (Pantalla)nuevaPantalla;
    }

    // Edicion de un parametro
    else if (modoEdicion) {

        switch (opcionActual) {

            case MENU_TEMP_MIN:

                TEMP_MIN = constrain(
                    TEMP_MIN + direccion * PASO_TEMP,
                    LIMITE_INFERIOR,
                    TEMP_MAX - PASO_TEMP
                );

                break;

            case MENU_TEMP_MAX:

                TEMP_MAX = constrain(
                    TEMP_MAX + direccion * PASO_TEMP,
                    TEMP_MIN + PASO_TEMP,
                    LIMITE_SUPERIOR
                );

                break;

            case MENU_APAGADO:

                horaApagado =
                    (horaApagado +
                     direccion * PASO_HORA + 1440) % 1440;

                break;

            case MENU_ENCENDIDO:

                horaEncendido =
                    (horaEncendido +
                     direccion * PASO_HORA + 1440) % 1440;

                break;

            case MENU_HORA_ACTUAL:
                if (editandoMinutos) {
                    minutoEdicion = (minutoEdicion + direccion + 60) % 60;
                } else {
                    horaEdicion = (horaEdicion + direccion + 24) % 24;
                }
                break;
        }
    }

    // Navegacion vertical dentro del menu
    else {

        opcionActual =
            (opcionActual + direccion + CANT_OPCIONES)
            % CANT_OPCIONES;

        // Scroll hacia arriba
        if (opcionActual < scrollMenu) {

            scrollMenu = opcionActual;
        }

        // Scroll hacia abajo
        if (opcionActual >= scrollMenu + FILAS_VISIBLES) {

            scrollMenu =
                opcionActual - FILAS_VISIBLES + 1;
        }
    }

    activarBuzzer();
    actualizarDisplay();
}

// ==================== ENCODER ====================

void leerEncoder() {

    uint8_t estadoActual =
        (digitalRead(ENC_A) << 1) |
         digitalRead(ENC_B);

    if (estadoActual == estadoAnterior)
        return;

    uint8_t indice =
        (estadoAnterior << 2) | estadoActual;

    pasosEncoder += tablaEncoder[indice];

    estadoAnterior = estadoActual;

    if (pasosEncoder >= PASOS_ENCODER) {

        pasosEncoder = 0;

        cambiarPantalla(1);
    }

    else if (pasosEncoder <= -PASOS_ENCODER) {

        pasosEncoder = 0;

        cambiarPantalla(-1);
    }
}

// ==================== PULSADOR ====================

void leerPulsador() {

    bool lectura = digitalRead(ENC_SW);

    if (lectura != anteriorSW) {

        tiempoRebote = millis();
        anteriorSW = lectura;
    }

    if (millis() - tiempoRebote < 30) return;

    if (lectura == estadoSW) return;

    estadoSW = lectura;

    if (estadoSW != LOW) return;

    switch (pantallaActual) {

        case TEMPERATURA:

            emitirMelodia = true;

            solicitarTemperatura();

            break;

        case CONFIGURACION:

            if (!dentroMenu) {

                dentroMenu = true;
                modoEdicion = false;

                opcionActual = 0;
                scrollMenu = 0;
            }

            else if (modoEdicion) {

                if (opcionActual == MENU_HORA_ACTUAL) {
                    if (!editandoMinutos) {
                        editandoMinutos = true;
                    } else {
                        DateTime ahora = rtc.now();
                        rtc.adjust(DateTime(ahora.year(), ahora.month(), ahora.day(),
                                            horaEdicion, minutoEdicion, 0));
                        modoEdicion = false;
                        editandoMinutos = false;
                        Serial.print("RTC: hora ajustada a ");
                        Serial.println(formatearHora(horaEdicion * 60 + minutoEdicion));
                    }
                } else {
                    modoEdicion = false;
                    guardarConfiguracion();
                }
            }

            else if (opcionActual == MENU_VOLVER) {

                dentroMenu = false;
                modoEdicion = false;

                pantallaActual = TEMPERATURA;
            }

            else if (opcionActual == MENU_HORA_ACTUAL) {
                if (rtcOK) {
                    DateTime ahora = rtc.now();
                    horaEdicion = ahora.hour();
                    minutoEdicion = ahora.minute();
                    editandoMinutos = false;
                    modoEdicion = true;
                }
            }

            else {

                modoEdicion = true;
            }

            activarBuzzer();

            break;
    }

    actualizarDisplay();
}
void guardarConfiguracion() {

    preferencias.putFloat("temp_min", TEMP_MIN);
    preferencias.putFloat("temp_max", TEMP_MAX);

    preferencias.putInt("encendido", horaEncendido);
    preferencias.putInt("apagado", horaApagado);

    Serial.println("Configuracion guardada");

    Serial.printf("Temp. minima: %.1f C\n", TEMP_MIN);
    Serial.printf("Temp. maxima: %.1f C\n", TEMP_MAX);

    Serial.print("Encendido: ");
    Serial.println(formatearHora(horaEncendido));

    Serial.print("Apagado: ");
    Serial.println(formatearHora(horaApagado));
}


void cargarConfiguracion() {

    preferencias.begin("acuario", false);

    TEMP_MIN = preferencias.getFloat("temp_min", 20.0);
    TEMP_MAX = preferencias.getFloat("temp_max", 26.0);

    horaEncendido = preferencias.getInt("encendido", 480);
    horaApagado = preferencias.getInt("apagado", 1200);

    // Validacion de temperaturas
    if (!(TEMP_MIN >= LIMITE_INFERIOR &&
          TEMP_MAX <= LIMITE_SUPERIOR &&
          TEMP_MAX - TEMP_MIN >= PASO_TEMP)) {

        TEMP_MIN = 20.0;
        TEMP_MAX = 26.0;
    }

    // Validacion de horarios
    if (horaEncendido < 0 || horaEncendido >= 1440) {

        horaEncendido = 480;
    }

    if (horaApagado < 0 || horaApagado >= 1440) {

        horaApagado = 1200;
    }

    Serial.println("Configuracion cargada");
}
// ==================== SETUP ====================

void setup() {

    Serial.begin(115200);
    cargarConfiguracion();
    // Configuracion de GPIO
    pinMode(ENC_A, INPUT_PULLUP);
    pinMode(ENC_B, INPUT_PULLUP);
    pinMode(ENC_SW, INPUT_PULLUP);

    pinMode(BUZZER, OUTPUT);
    digitalWrite(BUZZER, LOW);

    estadoAnterior =
        (digitalRead(ENC_A) << 1) |
         digitalRead(ENC_B);

    // Inicializacion I2C
    Wire.begin(SDA_PIN, SCL_PIN);
    Wire.setClock(100000);

    // Inicializacion OLED
    Wire.beginTransmission(OLED_ADDR);

    if (Wire.endTransmission() == 0) {

        oledOK = display.begin(
            SSD1306_SWITCHCAPVCC,
            OLED_ADDR,
            true,
            false
        );
    }

    if (oledOK) {

        Serial.println("OLED: OK");

        display.cp437(true);
        display.setTextWrap(false);
    }

    else {

        Serial.println("OLED: ERROR");
    }

    // Inicializacion RTC
    rtcOK = rtc.begin(&Wire);

    if (rtcOK) {

        Serial.println("RTC: OK");

        if (rtc.lostPower()) {

            rtc.adjust(
                DateTime(F(__DATE__), F(__TIME__))
            );

            Serial.println("RTC: hora configurada");
        }
    }

    else {

        Serial.println("RTC: ERROR");
    }

    // Inicializacion DS18B20
    sensor.begin();
    sensor.setResolution(12);
    sensor.setWaitForConversion(false);

    Serial.print("Sensores encontrados: ");
    Serial.println(sensor.getDeviceCount());

    // Primera medicion sin melodia
    emitirMelodia = false;
    solicitarTemperatura();

    Serial.println("Sistema iniciado");
}

// ==================== LOOP ====================

void loop() {

    leerEncoder();
    leerPulsador();

    leerTemperatura();

    actualizarBuzzer();
    actualizarMelodia();

    actualizarHora();
}

