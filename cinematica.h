#ifndef CINEMATICA_H
#define CINEMATICA_H

#include <raylib.h>

typedef struct Cinematica {
  float tiempo;
} Cinematica;

typedef struct CinematicaFrame {
  Camera3D camara;
  Vector3 posicionMaya;
  float giroMaya;
  Vector3 posicionMascara;
  float giroMascara;
  Vector3 posicionesGuardianes[2];
  float fotogramaWalk;
  bool mayaCaminando;
  float fotogramaAtaque;
  bool mayaAtacando;
  int expresionMascara;
  const char *narracion;
} CinematicaFrame;

void CinematicaIniciar(Cinematica *cinematica);
bool CinematicaActualizar(Cinematica *cinematica, float delta,
                          Vector3 posicionMaya, Vector3 posicionMascara,
                          const Vector3 posicionesGuardianes[2],
                          int cantidadFotogramasWalk,
                          int cantidadFotogramasAtaque, bool omitir,
                          CinematicaFrame *frame);

#endif
