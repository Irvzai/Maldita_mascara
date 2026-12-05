#include <math.h>
#include <string.h>
#include <raylib.h>
#include <raymath.h>
#define RAYGUI_IMPLEMENTATION
#include <raygui.h>
#define RLIGHTS_IMPLEMENTATION
#include "rlights.h"

#define MAX_PROYECTILES 24
#define RUTA_TEXTURA_CARA "cara.png"

// variables globales
static Camera3D camara = {0};
float cameraYaw = 0.0f;
float cameraPitch = 0.3f;
float sensibilidad = 0.003f;
float cameraDistance = 10.0f;

// Structs

// Datos del jugador
typedef struct Jugador {
  Vector3 pos_es;
  Vector3 ult_pos;
  Vector3 tam;
  float vel;
  float velocidadVertical;
  bool enSuelo;
  int vida;
  float giro;
} Jugador;

// Datos de los enemido
typedef struct Enemigo {
  Vector3 pos_ene;
  Vector3 tam;
  float vel;
  int vida;
} Enemigo;

// Datos de los proyectiles
typedef struct Proyectil {
  Vector3 pos_pro;
  Vector3 dir;
  bool estado;
  float tiempoRestante;
} Proyectil;

// Estados del juego
typedef enum { MENU, JUGANDO, GAME_OVER } Estado;

typedef struct Juego {
  Model mascara;
  Model maya;
  ModelAnimation *animacionesMaya;
  int cantidadAnimaciones;
  int animacionWalk;
  float fotogramaWalk;
  float alturaSuelo;
  Vector3 centroMascaraLocal;
  float anchoMascara;
  float altoMascara;
  float profundidadMascara;
  float radioMascara;
  float centroJugadorY;
  float radioJugador;
  Proyectil proyectiles[MAX_PROYECTILES];
  float temporizadorDisparo;
  float temporizadorDanoContacto;
  Texture2D texturaCara;
  bool tieneTexturaCara;
  Shader shader;
  Light luz;
  int maskModeLoc;
  int maskTextureLoc;
  int maskCenterLoc;
  int maskForwardLoc;
  int maskRightLoc;
  int maskWidthLoc;
  int maskHeightLoc;
  Music musicaFondo;
  Music musicaGameOver;
  Estado estado;
  bool pausado;
} Juego;

// Inicializacion del jugador
Jugador jugador = {.pos_es = {1.5f, 1.5f, 1.5f},
                   .ult_pos = {0.0f, 0.0f, -1.0f},
                   .tam = {1.5f, 1.5f, 1.5f},
                   .vel = 5.0f,
                   .vida = 100,
                   .giro = 0.0f};

// Inicializacion de la cara
Enemigo enemigo = {
    .pos_ene = {0.0f, 2.0f, 0.0f}, .tam = {3.0f, 3.0f, 3.0f}, .vida = 1000};

void Reseteo(Jugador *jug, Enemigo *ene, int maxHp, Music *mus_fond,
             Music *mus_over);
bool movJugador(Jugador *jug);
void Cam(Jugador *jug);
float Rotacion(float actual, float objetivo, float factor);
static void cargarJuego(Juego *juego);
static void actualizarJuego(Juego *juego);
static void actualizarFisica(Jugador *jug, float alturaSuelo, float delta);
static float calcularGiroMascara(void);
static Vector3 calcularCentroMascara(Juego *juego, float giro);
static bool dispararMascara(Juego *juego, float giro);
static void actualizarProyectiles(Juego *juego, float delta);
static void causarDano(Juego *juego, int cantidad);
static void dibujarJuego(Juego *juego);
static void descargarJuego(Juego *juego);

// Funcion principal
int main(void) {
  InitWindow(1000, 900, "maldita mascara");
  SetTargetFPS(120);
  InitAudioDevice();
  Juego juego = {0};
  cargarJuego(&juego);
  DisableCursor();
  Cam(&jugador);

  while (!WindowShouldClose()) {
    actualizarJuego(&juego);
    BeginDrawing();
    ClearBackground(BLUE);
    dibujarJuego(&juego);
    EndDrawing();
  }

  descargarJuego(&juego);
  CloseAudioDevice();
  CloseWindow();
  return 0;
}

static void cargarJuego(Juego *juego) {
  juego->mascara = LoadModel("rostro.obj");
  juego->maya = LoadModel("exported-model.glb");
  juego->animacionesMaya =
      LoadModelAnimations("exported-model.glb", &juego->cantidadAnimaciones);
  juego->animacionWalk = -1;

  for (int i = 0; i < juego->cantidadAnimaciones; i++) {
    if (strcmp(juego->animacionesMaya[i].name, "Walk") == 0) {
      juego->animacionWalk = i;
      break;
    }
  }

  if (juego->animacionWalk < 0) {
    TraceLog(LOG_ERROR, "No se encontro el clip de animacion Walk");
  } else if (juego->animacionesMaya[juego->animacionWalk].keyframeCount <= 0 ||
             !IsModelAnimationValid(
                 juego->maya, juego->animacionesMaya[juego->animacionWalk])) {
    TraceLog(LOG_ERROR,
             "El clip Walk no es valido para el esqueleto de exported-model.glb");
    juego->animacionWalk = -1;
  } else {
    UpdateModelAnimation(
        juego->maya, juego->animacionesMaya[juego->animacionWalk], 0.0f);
  }

  juego->musicaFondo = LoadMusicStream("Fondo.mp3");
  juego->musicaGameOver = LoadMusicStream("perder.mp3");
  PlayMusicStream(juego->musicaFondo);
  juego->estado = JUGANDO;

  BoundingBox cajaMascara = GetModelBoundingBox(juego->mascara);
  Vector3 tamMascara =
      Vector3Subtract(cajaMascara.max, cajaMascara.min);
  juego->centroMascaraLocal =
      Vector3Scale(Vector3Add(cajaMascara.min, cajaMascara.max), 0.5f);
  juego->anchoMascara = tamMascara.x * enemigo.tam.x;
  juego->altoMascara = tamMascara.y * enemigo.tam.y;
  juego->profundidadMascara = tamMascara.z * enemigo.tam.z;
  juego->radioMascara =
      0.5f * sqrtf(juego->anchoMascara * juego->anchoMascara +
                   juego->profundidadMascara * juego->profundidadMascara);

  BoundingBox cajaMaya = GetModelBoundingBox(juego->maya);
  juego->alturaSuelo = -cajaMaya.min.y * jugador.tam.y;
  juego->centroJugadorY =
      (cajaMaya.min.y + cajaMaya.max.y) * 0.5f * jugador.tam.y;
  float anchoJugador = (cajaMaya.max.x - cajaMaya.min.x) * jugador.tam.x;
  float profundidadJugador =
      (cajaMaya.max.z - cajaMaya.min.z) * jugador.tam.z;
  juego->radioJugador =
      0.5f * sqrtf(anchoJugador * anchoJugador +
                   profundidadJugador * profundidadJugador);

  juego->shader = LoadShader("lighting.vs", "lighting.fs");
  juego->shader.locs[SHADER_LOC_VECTOR_VIEW] =
      GetShaderLocation(juego->shader, "viewPos");
  juego->maskModeLoc = GetShaderLocation(juego->shader, "maskMode");
  juego->maskTextureLoc =
      GetShaderLocation(juego->shader, "maskTextureEnabled");
  juego->maskCenterLoc = GetShaderLocation(juego->shader, "maskCenter");
  juego->maskForwardLoc = GetShaderLocation(juego->shader, "maskForward");
  juego->maskRightLoc = GetShaderLocation(juego->shader, "maskRight");
  juego->maskWidthLoc = GetShaderLocation(juego->shader, "maskWidth");
  juego->maskHeightLoc = GetShaderLocation(juego->shader, "maskHeight");
  int ambientLoc = GetShaderLocation(juego->shader, "ambient");
  float ambientColor[4] = {0.2f, 0.2f, 0.2f, 1.0f};
  SetShaderValue(juego->shader, ambientLoc, ambientColor, SHADER_UNIFORM_VEC4);

  if (FileExists(RUTA_TEXTURA_CARA)) {
    juego->texturaCara = LoadTexture(RUTA_TEXTURA_CARA);
    if (juego->texturaCara.id != 0) {
      juego->tieneTexturaCara = true;
    } else {
      TraceLog(LOG_WARNING, "No se pudo cargar %s", RUTA_TEXTURA_CARA);
    }
  }

  for (int i = 0; i < juego->mascara.materialCount; i++) {
    juego->mascara.materials[i].shader = juego->shader;
    if (juego->tieneTexturaCara) {
      SetMaterialTexture(&juego->mascara.materials[i], MATERIAL_MAP_DIFFUSE,
                         juego->texturaCara);
    }
  }
  for (int i = 0; i < juego->maya.materialCount; i++) {
    juego->maya.materials[i].shader = juego->shader;
  }

  juego->luz =
      CreateLight(LIGHT_POINT, (Vector3){0.0f, 10.0f, 5.0f}, Vector3Zero(),
                  WHITE, juego->shader);
}

static void actualizarJuego(Juego *juego) {
  if (juego->estado == JUGANDO) {
    UpdateMusicStream(juego->musicaFondo);

    if (IsKeyPressed(KEY_P)) {
      juego->pausado = !juego->pausado;
      if (juego->pausado) {
        PauseMusicStream(juego->musicaFondo);
      } else {
        ResumeMusicStream(juego->musicaFondo);
      }
    }

    if (!juego->pausado) {
      float delta = GetFrameTime();
      actualizarFisica(&jugador, juego->alturaSuelo, delta);
      Cam(&jugador);
      bool moviendo = movJugador(&jugador);
      if (moviendo && juego->animacionWalk >= 0) {
        int cantidadFotogramas =
            juego->animacionesMaya[juego->animacionWalk].keyframeCount;
        juego->fotogramaWalk =
            fmodf(juego->fotogramaWalk + GetFrameTime() * 45.0f,
                  (float)cantidadFotogramas);
        UpdateModelAnimation(
            juego->maya, juego->animacionesMaya[juego->animacionWalk],
            (int)juego->fotogramaWalk);
      }

      float giroMascara = calcularGiroMascara();
      juego->temporizadorDisparo += delta;
      if (juego->temporizadorDisparo >= 1.5f &&
          dispararMascara(juego, giroMascara)) {
        juego->temporizadorDisparo = 0.0f;
      }

      actualizarProyectiles(juego, delta);

      if (juego->estado == JUGANDO) {
        Vector3 centroJugador =
            Vector3Add(jugador.pos_es, (Vector3){0.0f, juego->centroJugadorY,
                                                  0.0f});
        Vector3 centroMascara = calcularCentroMascara(juego, giroMascara);
        if (CheckCollisionSpheres(centroJugador, juego->radioJugador,
                                  centroMascara, juego->radioMascara)) {
          juego->temporizadorDanoContacto += delta;
          if (juego->temporizadorDanoContacto >= 0.5f) {
            juego->temporizadorDanoContacto = 0.0f;
            causarDano(juego, 10);
          }
        } else {
          juego->temporizadorDanoContacto = 0.0f;
        }
      }
    }
  } else if (juego->estado == GAME_OVER) {
    UpdateMusicStream(juego->musicaGameOver);
  }

  float cameraPos[3] = {camara.position.x, camara.position.y,
                        camara.position.z};
  SetShaderValue(juego->shader,
                 juego->shader.locs[SHADER_LOC_VECTOR_VIEW], cameraPos,
                 SHADER_UNIFORM_VEC3);
  UpdateLightValues(juego->shader, juego->luz);
}

static void actualizarFisica(Jugador *jug, float alturaSuelo, float delta) {
  if (!jug->enSuelo) {
    jug->velocidadVertical -= 9.81f * delta;
    jug->pos_es.y += jug->velocidadVertical * delta;
  }

  if (jug->pos_es.y <= alturaSuelo) {
    jug->pos_es.y = alturaSuelo;
    jug->velocidadVertical = 0.0f;
    jug->enSuelo = true;
  } else {
    jug->enSuelo = false;
  }
}

static float calcularGiroMascara(void) {
  Vector3 dir = Vector3Subtract(jugador.pos_es, enemigo.pos_ene);
  dir.y = 0.0f;
  if (Vector3LengthSqr(dir) <= 0.0001f) {
    return 0.0f;
  }
  return atan2f(dir.x, dir.z) * RAD2DEG;
}

static Vector3 calcularCentroMascara(Juego *juego, float giro) {
  Vector3 centro = Vector3Multiply(juego->centroMascaraLocal, enemigo.tam);
  float radianes = giro * DEG2RAD;
  float coseno = cosf(radianes);
  float seno = sinf(radianes);

  return (Vector3){enemigo.pos_ene.x + coseno * centro.x + seno * centro.z,
                   enemigo.pos_ene.y + centro.y,
                   enemigo.pos_ene.z - seno * centro.x + coseno * centro.z};
}

static bool dispararMascara(Juego *juego, float giro) {
  Proyectil *proyectil = NULL;
  for (int i = 0; i < MAX_PROYECTILES; i++) {
    if (!juego->proyectiles[i].estado) {
      proyectil = &juego->proyectiles[i];
      break;
    }
  }
  if (proyectil == NULL) {
    return false;
  }

  float radianes = giro * DEG2RAD;
  Vector3 frente = {sinf(radianes), 0.0f, cosf(radianes)};
  Vector3 centroMascara = calcularCentroMascara(juego, giro);
  proyectil->pos_pro =
      Vector3Add(centroMascara,
                 Vector3Scale(frente, juego->profundidadMascara * 0.5f));
  Vector3 centroJugador =
      Vector3Add(jugador.pos_es, (Vector3){0.0f, juego->centroJugadorY, 0.0f});
  proyectil->dir = Vector3Subtract(centroJugador, proyectil->pos_pro);
  if (Vector3LengthSqr(proyectil->dir) <= 0.0001f) {
    proyectil->dir = frente;
  } else {
    proyectil->dir = Vector3Normalize(proyectil->dir);
  }
  proyectil->estado = true;
  proyectil->tiempoRestante = 5.0f;
  return true;
}

static void actualizarProyectiles(Juego *juego, float delta) {
  Vector3 centroJugador =
      Vector3Add(jugador.pos_es, (Vector3){0.0f, juego->centroJugadorY, 0.0f});

  for (int i = 0; i < MAX_PROYECTILES; i++) {
    Proyectil *proyectil = &juego->proyectiles[i];
    if (!proyectil->estado) {
      continue;
    }

    proyectil->pos_pro =
        Vector3Add(proyectil->pos_pro,
                   Vector3Scale(proyectil->dir, 8.0f * delta));
    proyectil->tiempoRestante -= delta;

    if (proyectil->tiempoRestante <= 0.0f) {
      proyectil->estado = false;
    } else if (CheckCollisionSpheres(proyectil->pos_pro, 0.25f,
                                     centroJugador, juego->radioJugador)) {
      proyectil->estado = false;
      causarDano(juego, 10);
      if (juego->estado != JUGANDO) {
        break;
      }
    }
  }
}

static void causarDano(Juego *juego, int cantidad) {
  if (juego->estado != JUGANDO) {
    return;
  }

  jugador.vida -= cantidad;
  if (jugador.vida <= 0) {
    jugador.vida = 0;
    juego->estado = GAME_OVER;
    EnableCursor();
    StopMusicStream(juego->musicaFondo);
    PlayMusicStream(juego->musicaGameOver);
  }
}

static void dibujarJuego(Juego *juego) {
  float giro = calcularGiroMascara();
  float radianes = giro * DEG2RAD;
  Vector3 frente = {sinf(radianes), 0.0f, cosf(radianes)};
  Vector3 derecha = {cosf(radianes), 0.0f, -sinf(radianes)};
  Vector3 centroMascara = calcularCentroMascara(juego, giro);
  int maskMode = 0;

  BeginMode3D(camara);
  DrawPlane((Vector3){0, 0, 0}, (Vector2){1200, 1200}, GREEN);
  SetShaderValue(juego->shader, juego->maskModeLoc, &maskMode,
                 SHADER_UNIFORM_INT);
  DrawModelEx(juego->maya, jugador.pos_es, (Vector3){0, 1, 0}, jugador.giro,
              jugador.tam, WHITE);
  SetShaderValue(juego->shader, juego->maskCenterLoc, &centroMascara,
                 SHADER_UNIFORM_VEC3);
  SetShaderValue(juego->shader, juego->maskForwardLoc, &frente,
                 SHADER_UNIFORM_VEC3);
  SetShaderValue(juego->shader, juego->maskRightLoc, &derecha,
                 SHADER_UNIFORM_VEC3);
  SetShaderValue(juego->shader, juego->maskWidthLoc, &juego->anchoMascara,
                 SHADER_UNIFORM_FLOAT);
  SetShaderValue(juego->shader, juego->maskHeightLoc, &juego->altoMascara,
                 SHADER_UNIFORM_FLOAT);
  int textureEnabled = juego->tieneTexturaCara ? 1 : 0;
  SetShaderValue(juego->shader, juego->maskTextureLoc, &textureEnabled,
                 SHADER_UNIFORM_INT);
  maskMode = 1;
  SetShaderValue(juego->shader, juego->maskModeLoc, &maskMode,
                 SHADER_UNIFORM_INT);
  DrawModelEx(juego->mascara, enemigo.pos_ene, (Vector3){0, 1, 0}, giro,
              enemigo.tam, juego->tieneTexturaCara ? WHITE : YELLOW);
  maskMode = 0;
  SetShaderValue(juego->shader, juego->maskModeLoc, &maskMode,
                 SHADER_UNIFORM_INT);
  for (int i = 0; i < MAX_PROYECTILES; i++) {
    if (juego->proyectiles[i].estado) {
      DrawSphere(juego->proyectiles[i].pos_pro, 0.25f, RED);
    }
  }
  EndMode3D();

  if (juego->estado == JUGANDO) {
    DrawRectangle(1, 1, 120, 20, GRAY);
    DrawRectangle(1, 1, (jugador.vida * 120) / 100, 20, RED);
    DrawText(TextFormat("%d", jugador.vida), 1, 1, 15, BLACK);

    if (juego->pausado) {
      DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                    Fade(BLACK, 0.75f));
      DrawText("PAUSA", 430, 420, 40, WHITE);
    }
  } else if (juego->estado == GAME_OVER) {
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                  Fade(BLACK, 0.75f));
    DrawText("GAME OVER", 350, 320, 50, RED);

    if (GuiButton((Rectangle){400, 420, 200, 50}, "REINTENTAR") ||
        IsKeyPressed(KEY_P)) {
      Reseteo(&jugador, &enemigo, 100, &juego->musicaFondo,
              &juego->musicaGameOver);
      juego->estado = JUGANDO;
      juego->pausado = false;
      juego->temporizadorDisparo = 0.0f;
      juego->temporizadorDanoContacto = 0.0f;
      memset(juego->proyectiles, 0, sizeof(juego->proyectiles));
    }
  }
}

static void descargarJuego(Juego *juego) {
  UnloadMusicStream(juego->musicaFondo);
  UnloadMusicStream(juego->musicaGameOver);
  UnloadModel(juego->mascara);
  if (juego->tieneTexturaCara) {
    UnloadTexture(juego->texturaCara);
  }
  if (juego->cantidadAnimaciones > 0) {
    UnloadModelAnimations(juego->animacionesMaya,
                          juego->cantidadAnimaciones);
  }
  UnloadModel(juego->maya);
  UnloadShader(juego->shader);
}

// funcion para el reset del juego
void Reseteo(Jugador *jug, Enemigo *ene, int maxHp, Music *mus_fond,
             Music *mus_over) {
  jug->vida = maxHp;
  jug->pos_es = (Vector3){0.5f, 1.5f, 10.0f}; // Lejos de la mascara mala malosa
  jug->ult_pos = (Vector3){0.0f, 0.0f, -1.0f};
  jug->velocidadVertical = 0.0f;
  jug->enSuelo = false;
  jug->giro = 0.0f;

  ene->vida = 1000;

  cameraYaw = 0.0f;
  cameraPitch = 0.3f;

  StopMusicStream(*mus_over);
  PlayMusicStream(*mus_fond);
  DisableCursor(); // deshabilitar el cursor
}

// Movimiento del jugador con WASD
bool movJugador(Jugador *jug) {
  float delta = GetFrameTime();

  // Vector delante camara
  Vector3 frente = Vector3Subtract(camara.target, camara.position);
  frente.y = 0.0f; // pa que no se incline el jugador
  frente = Vector3Normalize(frente);

  // Vector hacia la derecha
  Vector3 derecha = Vector3CrossProduct(frente, (Vector3){0.0f, 1.0f, 0.0f});
  derecha = Vector3Normalize(derecha);

  Vector3 mov = {0.0f, 0.0f, 0.0f};
  if (IsKeyDown(KEY_W)) {
    mov = Vector3Add(mov, frente);
  } // Adelante
  if (IsKeyDown(KEY_S)) {
    mov = Vector3Subtract(mov, frente);
  } // Atras
  if (IsKeyDown(KEY_A)) {
    mov = Vector3Subtract(mov, derecha);
  } // Izquierda
  if (IsKeyDown(KEY_D)) {
    mov = Vector3Add(mov, derecha);
  } // Derecha

  // Normalizar para que no vaya rapido (tranquilo viejo)
  if (Vector3Length(mov) > 0) {
    mov = Vector3Normalize(mov);
    jug->pos_es = Vector3Add(jug->pos_es, Vector3Scale(mov, jug->vel * delta));

    // Se actualiza a donde se ve solo cuando nos movemos
    jug->ult_pos = mov;
    float giroObjetivo = atan2f(jug->ult_pos.x, jug->ult_pos.z) * RAD2DEG;

    float velGiro = 10.0f;
    float factor = Clamp(velGiro * delta, 0.0f, 1.0f);

    jug->giro = Rotacion(jug->giro, giroObjetivo, factor);
    return true;
  }
  return false;
}

// Spawneo de la camara
// Seguimiento de la camara a el jugador, movimiento usando el mouse
void Cam(Jugador *jug) {
  // deteccion de valores del mouse
  Vector2 mouseDelta = GetMouseDelta();
  cameraYaw -= mouseDelta.x * sensibilidad;
  cameraPitch += mouseDelta.y * sensibilidad;

  Vector3 offset = {sinf(cameraYaw) * cosf(cameraPitch) * cameraDistance,
                    sinf(cameraPitch) * cameraDistance,
                    cosf(cameraYaw) * cosf(cameraPitch) * cameraDistance};

  camara.position = Vector3Add(jug->pos_es, offset);
  camara.target = jug->pos_es;
  camara.up = (Vector3){0, 1, 0};
  camara.fovy = 45.0f;
  camara.projection = CAMERA_PERSPECTIVE;

  cameraPitch = Clamp(cameraPitch, 0.0f, 1.2f);
}

// Rotacion del juagdor, pa que no se vea tan tosco
float Rotacion(float actual, float objetivo, float factor) {
  float diferencia = fmodf(objetivo - actual, 360.0f);
  if (diferencia > 180.0f)
    diferencia -= 360.0f;
  if (diferencia < -180.0f)
    diferencia += 360.0f;
  return actual + diferencia * factor;
}