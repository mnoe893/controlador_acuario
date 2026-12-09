#ifndef CICLO_LUZ_H
#define CICLO_LUZ_H

struct CicloLuz {
    bool encendido;
    bool valido;
    float progreso;
    int minutosRestantes;
};

CicloLuz calcularCicloLuz(int horaActual);

#endif