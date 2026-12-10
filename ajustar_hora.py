from pathlib import Path
p = Path('Luces_temp_encoder_test.ino')
s = p.read_bytes().decode('utf-8')
crlf = '\r\n' in s
s = s.replace('\r\n','\n')
def rep(a,b):
    global s
    if s.count(a)!=1: raise SystemExit('No se encontro un ancla unica: '+a)
    s=s.replace(a,b,1)
rep('    MENU_VOLVER\n','    MENU_HORA_ACTUAL,\n    MENU_VOLVER\n')
rep('const int CANT_OPCIONES = 5;','const int CANT_OPCIONES = 6;')
rep('    "Volver"\n','    "Hora actual",\n    "Volver"\n')
rep('#define PASO_HORA 15','#define PASO_HORA 15\n\nint horaEdicion = 0;\nint minutoEdicion = 0;\nbool editandoMinutos = false;')
rep('        default:\n            return "";','''        case MENU_HORA_ACTUAL: {
            if (!rtcOK) return "Error";
            if (modoEdicion && opcionActual == MENU_HORA_ACTUAL) {
                return formatearHora(horaEdicion * 60 + minutoEdicion);
            }
            DateTime ahora = rtc.now();
            return formatearHora(ahora.hour() * 60 + ahora.minute());
        }

        default:
            return "";''')
rep('        display.print(valor);\n','''        display.print(valor);

        if (seleccionada && modoEdicion && opcion == MENU_HORA_ACTUAL) {
            int x = 119 - 5 * 6 + (editandoMinutos ? 18 : 0);
            display.drawFastHLine(x, y + 10, 11, SSD1306_WHITE);
        }
''')
rep('    if (pantallaActual != TEMPERATURA) return;','''    if (pantallaActual != TEMPERATURA &&
        !(pantallaActual == CONFIGURACION && dentroMenu && !modoEdicion)) return;''')
rep('                    (horaEncendido +\n                     direccion * PASO_HORA + 1440) % 1440;\n\n                break;','''                    (horaEncendido +
                     direccion * PASO_HORA + 1440) % 1440;

                break;

            case MENU_HORA_ACTUAL:
                if (editandoMinutos) {
                    minutoEdicion = (minutoEdicion + direccion + 60) % 60;
                } else {
                    horaEdicion = (horaEdicion + direccion + 24) % 24;
                }
                break;''')
rep('                modoEdicion = false;\n\n                guardarConfiguracion();','''                if (opcionActual == MENU_HORA_ACTUAL) {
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
                }''')
rep('            else {\n\n                modoEdicion = true;\n            }','''            else if (opcionActual == MENU_HORA_ACTUAL) {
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
            }''')
p.write_bytes((s.replace('\n','\r\n') if crlf else s).encode('utf-8'))
print('Ajuste de hora incorporado correctamente.')
