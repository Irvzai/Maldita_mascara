#ifndef EXPRESIONES_H
#define EXPRESIONES_H

#include <raylib.h>

typedef struct Expresiones {
  float **verticesBase;
  float **verticesActuales;
  float **normalesBase;
  int cantidadMallas;
  Vector3 centro;
  float mitadAncho;
  float mitadAlto;
} Expresiones;

bool ExpresionesIniciar(Expresiones *expresiones, Model modelo);
void ExpresionesActualizar(Expresiones *expresiones, Model modelo,
                           int expresion, float delta);
void ExpresionesLiberar(Expresiones *expresiones);
const char *ExpresionNombre(int expresion);

#endif
