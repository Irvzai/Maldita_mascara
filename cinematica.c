#include <math.h>
#include "cinematica.h"
#include <raymath.h>

#define DURACION_CINEMATICA 90.0f

static float suavizar(float valor) {
  valor = fminf(fmaxf(valor, 0.0f), 1.0f);
  return valor * valor * (3.0f - 2.0f * valor);
}

void CinematicaIniciar(Cinematica *cinematica) {
  cinematica->tiempo = 0.0f;
}

bool CinematicaActualizar(Cinematica *cinematica, float delta,
                          Vector3 posicionMaya, Vector3 posicionMascara,
                          const Vector3 posicionesGuardianes[2],
                          int cantidadFotogramasWalk,
                          int cantidadFotogramasAtaque, bool omitir,
                          CinematicaFrame *frame) {
  if (!omitir) {
    cinematica->tiempo += delta;
  } else {
    cinematica->tiempo = DURACION_CINEMATICA;
  }

  float tiempo = fminf(cinematica->tiempo, DURACION_CINEMATICA);
  float progreso = tiempo / DURACION_CINEMATICA;
  Vector3 alejamiento = Vector3Subtract(posicionMaya, posicionMascara);
  alejamiento.y = 0.0f;
  if (Vector3LengthSqr(alejamiento) > 0.0001f) {
    alejamiento = Vector3Normalize(alejamiento);
  } else {
    alejamiento = (Vector3){0.0f, 0.0f, 1.0f};
  }

  float entrada = 1.0f - suavizar(tiempo / 8.0f);
  float acercamiento = suavizar((tiempo - 45.0f) / 5.0f);
  float retroceso = suavizar((tiempo - 75.0f) / 5.0f);
  frame->posicionMaya = Vector3Add(
      posicionMaya,
      Vector3Scale(alejamiento, 4.0f * entrada - 2.0f * acercamiento +
                                     2.0f * retroceso));
  frame->posicionMascara = posicionMascara;
  float despertar = 0.0f;
  if (tiempo >= 15.0f && tiempo < 30.0f) {
    despertar = sinf((tiempo - 15.0f) / 15.0f * PI);
  } else if (tiempo >= 75.0f) {
    despertar = sinf((tiempo - 75.0f) / 15.0f * PI);
  }
  frame->posicionMascara.y += despertar * 0.8f;
  frame->giroMaya =
      atan2f(posicionMascara.x - frame->posicionMaya.x,
             posicionMascara.z - frame->posicionMaya.z) *
      RAD2DEG;
  frame->giroMaya += 180.0f * suavizar((tiempo - 75.0f) / 2.0f);
  frame->giroMascara =
      atan2f(frame->posicionMaya.x - frame->posicionMascara.x,
             frame->posicionMaya.z - frame->posicionMascara.z) *
          RAD2DEG +
      sinf(tiempo * 2.0f) * despertar * 18.0f;

  float radio = 22.0f - progreso * 10.0f;
  float angulo = -0.7f + progreso * PI * 3.0f;
  Vector3 centro = Vector3Lerp(
      Vector3Add(posicionMascara, (Vector3){0.0f, 1.0f, 0.0f}),
      Vector3Add(frame->posicionMaya, (Vector3){0.0f, 1.0f, 0.0f}),
      0.5f + 0.25f * sinf(progreso * 2.0f * PI));
  frame->camara.position =
      Vector3Add(centro, (Vector3){sinf(angulo) * radio,
                                   5.0f + 1.5f * sinf(progreso * 2.0f * PI),
                                   cosf(angulo) * radio});
  frame->camara.target = centro;
  frame->camara.up = (Vector3){0.0f, 1.0f, 0.0f};
  frame->camara.fovy = 45.0f;
  frame->camara.projection = CAMERA_PERSPECTIVE;

  float tiempoCaminando = -1.0f;
  if (tiempo < 8.0f) {
    tiempoCaminando = tiempo;
  } else if (tiempo >= 45.0f && tiempo < 50.0f) {
    tiempoCaminando = tiempo - 45.0f;
  } else if (tiempo >= 75.0f && tiempo < 80.0f) {
    tiempoCaminando = tiempo - 75.0f;
  }
  frame->mayaCaminando =
      tiempoCaminando >= 0.0f && cantidadFotogramasWalk > 0;
  frame->fotogramaWalk = 0.0f;
  if (frame->mayaCaminando) {
    frame->fotogramaWalk =
        fmodf(tiempoCaminando * 45.0f, (float)cantidadFotogramasWalk);
  }

  float duracionAtaque = cantidadFotogramasAtaque > 0
                             ? (float)cantidadFotogramasAtaque / 90.0f
                             : 0.0f;
  frame->mayaAtacando = tiempo >= 60.0f &&
                        tiempo < 60.0f + duracionAtaque;
  frame->fotogramaAtaque = 0.0f;
  if (frame->mayaAtacando) {
    frame->fotogramaAtaque =
        fminf((tiempo - 60.0f) * 90.0f,
              (float)(cantidadFotogramasAtaque - 1));
  }

  if (tiempo < 15.0f) {
    frame->expresionMascara = 1;
  } else if (tiempo < 30.0f) {
    frame->expresionMascara = 6;
  } else if (tiempo < 45.0f) {
    frame->expresionMascara = 5;
  } else if (tiempo < 60.0f) {
    frame->expresionMascara = 3;
  } else if (tiempo < 75.0f) {
    frame->expresionMascara = 6;
  } else {
    frame->expresionMascara = 5;
  }

  float guardianesAvance = suavizar((tiempo - 30.0f) / 30.0f);
  float repulsionGuardianes = suavizar((tiempo - 75.0f) / 15.0f);
  for (int i = 0; i < 2; i++) {
    Vector3 destino = frame->posicionMaya;
    destino.x += i == 0 ? -1.5f : 1.5f;
    destino.y = posicionesGuardianes[i].y;
    Vector3 guardianAcercandose =
        Vector3Lerp(posicionesGuardianes[i], destino, guardianesAvance);
    frame->posicionesGuardianes[i] =
        Vector3Lerp(guardianAcercandose, posicionesGuardianes[i],
                    repulsionGuardianes);
  }

  if (tiempo < 15.0f) {
    frame->narracion = "Maya llega a la plaza, donde algo antiguo la espera.";
  } else if (tiempo < 30.0f) {
    frame->narracion = "La mascara maldita despierta en el centro del poblado.";
  } else if (tiempo < 45.0f) {
    frame->narracion = "La maldicion alcanza a los guardianes de la plaza.";
  } else if (tiempo < 60.0f) {
    frame->narracion = "Los guardianes rodean a Maya y le cierran el paso.";
  } else if (tiempo < 75.0f) {
    frame->narracion = "Maya decide enfrentar a la mascara con su espada.";
  } else {
    frame->narracion = "La mascara libera su poder. La batalla comienza.";
  }

  return cinematica->tiempo >= DURACION_CINEMATICA;
}
