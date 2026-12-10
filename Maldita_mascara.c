/*
 * Control principal del juego: carga recursos, actualiza estados y dibuja
 * escenario, personajes, combate e interfaces usando raylib.
 */
#include <float.h>
#include <math.h>
#include <string.h>
#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>
#include "cinematica.h"
#include "expresiones.h"
#define RAYGUI_IMPLEMENTATION
#include <raygui.h>
#define RLIGHTS_IMPLEMENTATION
#include "rlights.h"

/* Limites de memoria fija para elementos que aparecen durante el juego. */
#define MAX_PROYECTILES 24
#define MAX_PILA_ESTADOS 8

/* Rutas, area jugable y altura de la plataforma. */
#define RUTA_TEXTURA_CARA "cara.png"
#define RUTA_ESCENARIO "plaza_raylib.glb"
#define TAMANO_MAPA 80.0f
#define LIMITE_JUGADOR 37.0f
#define ALTURA_PLAZA 0.02f
#define CENTRO_PLAZA_Z 8.0f

/* Dano, alcance y cantidad de enemigos del combate. */
#define RANGO_ATAQUE_MAYA 5.0f
#define DANIO_ATAQUE_MAYA 100
#define CANTIDAD_GUARDIANES 2
#define VELOCIDAD_GUARDIAN 2.5f
#define RADIO_GUARDIAN 0.42f
#define ALTURA_GUARDIAN 1.8f
#define DISTANCIA_ATAQUE_GUARDIAN 1.7f
#define INTERVALO_ATAQUE_GUARDIAN 1.0f
#define INTERVALO_RESPAWN_GUARDIAN 10.0f
#define DANIO_ATAQUE_GUARDIAN 5
#define INTERVALO_DISPARO_MASCARA 2.8f
#define VELOCIDAD_PROYECTIL 6.0f

/* Duracion y capacidad de los efectos visuales de las dos cinemáticas. */
#define CANTIDAD_PARTICULAS_EXPLOSION 64
#define CANTIDAD_PARTICULAS_PODER 96
#define DURACION_CINEMATICA_VICTORIA 10.0f
#define DURACION_SONIDO_GRITO 4.1f
#define INTERVALO_PARTICULA_PODER 0.045f
#define DESPLAZAMIENTO_PALMA 0.14f // Ajuste local desde la muneca hacia la palma.

/* La camara sigue a Maya y conserva sus angulos entre fotogramas. */
static Camera3D camara = {0};
float cameraYaw = 0.0f;
float cameraPitch = 0.3f;
float sensibilidad = 0.003f;
float cameraDistance = 12.0f;

/* Estado y parametros de movimiento del personaje controlado por el usuario. */
typedef struct Jugador {
  Vector3 pos_es;         // Posicion de los pies en el mundo.
  Vector3 ult_pos;        // Ultima direccion de movimiento.
  Vector3 tam;            // Escala del modelo en cada eje.
  float vel;              // Velocidad horizontal.
  float velocidadVertical; // Velocidad acumulada por gravedad y salto.
  bool enSuelo;           // Indica si puede iniciar otro salto.
  int vida;               // Puntos de vida actuales.
  float giro;             // Orientacion horizontal en grados.
} Jugador;

/* Estado de la mascara: posicion, escala, velocidad y vida del jefe. */
typedef struct Enemigo {
  Vector3 pos_ene; // Origen del modelo de la mascara.
  Vector3 tam;     // Escala del jefe.
  float vel;       // Reservada para el movimiento del jefe.
  int vida;        // Puntos de vida restantes.
} Enemigo;

/* Un disparo activo tiene posicion, direccion y tiempo antes de desaparecer. */
typedef struct Proyectil {
  Vector3 pos_pro;       // Posicion del proyectil.
  Vector3 dir;           // Direccion normalizada de viaje.
  bool estado;            // false libera el espacio del arreglo.
  float tiempoRestante;  // Tiempo limite antes de eliminarlo.
} Proyectil;

/* Enemigo cercano que persigue a Maya, ataca y reaparece tras morir. */
typedef struct Guardian {
  Vector3 posicion;            // Origen de la capsula en el mundo.
  float temporizadorAtaque;    // Enfria el siguiente golpe a Maya.
  float temporizadorRespawn;   // Cuenta el tiempo para reaparecer.
  int vida;                    // Dos golpes de espada lo derrotan.
} Guardian;

/* Particula temporal usada en la explosion roja cuando Maya pierde. */
typedef struct ParticulaExplosiva {
  Vector3 posicion;     // Posicion actual de la particula.
  Vector3 velocidad;    // Impulso inicial, afectado por gravedad.
  float vida;            // Tiempo restante de dibujado.
  float vidaMaxima;      // Se usa para calcular el desvanecimiento.
  float radio;           // Radio de la esfera visible.
  Color color;           // Variacion roja de la explosion.
} ParticulaExplosiva;

/* Particula dirigida desde la mascara hasta Maya durante el final. */
typedef struct ParticulaPoder {
  Vector3 posicion;          // Punto actual del flujo de energia.
  Vector3 posicionAnterior;  // Extremo inicial del trazo luminoso.
  Vector3 velocidad;         // Impulso hacia Maya y correccion de trayectoria.
  float vida;                  // Tiempo restante de la particula.
  float vidaMaxima;            // Referencia para calcular su opacidad.
  float radio;                 // Tamano de la esfera luminosa.
  Color color;                 // Tono magenta o violeta del poder.
} ParticulaPoder;

/* Cada valor identifica el comportamiento y la interfaz activos. */
typedef enum {
  MENU,                // Pantalla inicial.
  CINEMATICA,          // Introduccion antes de la pelea.
  CINEMATICA_VICTORIA, // Maya absorbe el poder al vencer al jefe.
  JUGANDO,             // Control directo del personaje.
  PAUSA,               // Estado superpuesto al juego.
  VICTORIA,            // Resultado tras la transformacion.
  GAME_OVER            // Maya ha perdido toda su vida.
} Estado;

typedef struct Juego {
  /* La pila permite superponer pausa sobre juego y reemplazar escenas. */
  Estado pilaEstados[MAX_PILA_ESTADOS];
  int profundidadEstados;
  /* Modelos que se dibujan en el escenario. */
  Model mascara;
  Model reversoMascara;
  Model maya;
  Model espada;
  Model escenario;
  Model sueloCesped;
  /* Expresiones faciales y clips de animacion del modelo de Maya. */
  Expresiones expresionesMascara;
  ModelAnimation *animacionesMaya;
  int cantidadAnimaciones;
  int animacionWalk;
  int animacionAtaque;
  int fotogramaReposoWalk;
  float fotogramaWalk;
  float fotogramaAtaque;
  bool atacando;
  /* Dimensiones y puntos de referencia de las mallas en el mundo. */
  float alturaSuelo;
  Vector3 centroMascaraLocal;
  Vector3 centroReversoLocal;
  Vector3 escalaReverso;
  float anchoMascara;
  float altoMascara;
  float profundidadMascara;
  float alturaMaya;
  float radioMascara;
  float centroJugadorY;
  float radioJugador;
  /* Arreglos de capacidad fija para proyectiles, capsulas y particulas. */
  Proyectil proyectiles[MAX_PROYECTILES];
  Guardian guardianes[CANTIDAD_GUARDIANES];
  Vector3 posicionesGuardianesInicio[CANTIDAD_GUARDIANES];
  ParticulaExplosiva particulas[CANTIDAD_PARTICULAS_EXPLOSION];
  ParticulaPoder particulasPoder[CANTIDAD_PARTICULAS_PODER];
  Vector3 origenExplosion;
  float tiempoExplosion;
  bool explosionActiva;
  float tiempoCinematicaVictoria;
  float temporizadorParticulasPoder;
  /* Relojes de disparo, contacto, ataques y expresion facial actual. */
  float temporizadorDisparo;
  float temporizadorDanoContacto;
  float temporizadorAtaque;
  float temporizadorReaccionMascara;
  int expresionMascara;
  /* Modulo de introduccion y resultado calculado para el fotograma actual. */
  Cinematica cinematica;
  CinematicaFrame frameCinematica;
  bool cinematicaPausada;
  /* Texturas y banderas que indican que recursos opcionales estan listos. */
  Texture2D texturaCara;
  Texture2D texturaCesped;
  bool tieneTexturaCara;
  bool tieneTexturaCesped;
  bool tieneExpresiones;
  bool tieneEspada;
  bool tieneEscenario;
  int huesoManoDerecha;
  float escalaEspada;
  float escalaEscenario;
  Vector3 centroEmpunadura;
  /* Shader, luces y ubicaciones de sus parametros uniformes. */
  Shader shader;
  Light luz;
  Light luzDireccional;
  int maskModeLoc;
  int maskTextureLoc;
  /* Entrada global y recursos de audio de musica y efectos. */
  bool proyeccionOrtografica;
  bool salir;
  /* Los efectos son opcionales si sus archivos no pueden cargarse. */
  Sound sonidoCrack;
  Sound sonidoExplosion;
  Sound sonidoGrito;
  bool tieneSonidoCrack;
  bool tieneSonidoExplosion;
  bool tieneSonidoGrito;
  bool sonidoCrackReproducido;
  bool sonidoExplosionFinalReproducido;
  bool sonidoGritoFinalReproducido;
  Music musicaMenu;
  Music musicaFondo;
  Music musicaGameOver;
  Music musicaVictoria;
} Juego;

/* Estado inicial antes de que Reseteo coloque a Maya en la plaza. */
Jugador jugador = {.pos_es = {1.5f, 1.5f, 1.5f},
                   .ult_pos = {0.0f, 0.0f, -1.0f},
                   .tam = {1.5f, 1.5f, 1.5f},
                   .vel = 5.0f,
                   .vida = 100,
                   .giro = 0.0f};

/* La mascara comienza con vida completa y escala mayor que la de Maya. */
Enemigo enemigo = {
    .pos_ene = {0.0f, 2.0f, 0.0f}, .tam = {3.0f, 3.0f, 3.0f}, .vida = 1000};

/* API de control, camara y reinicio consumida por el bucle principal. */
void Reseteo(Jugador *jug, Enemigo *ene, int maxHp, Music *mus_fond,
             Music *mus_over);
bool movJugador(Jugador *jug);
void Cam(Jugador *jug, bool ortografica);
float Rotacion(float actual, float objetivo, float factor);
/* Prototipos de las rutinas privadas del controlador principal. */
static void cargarJuego(Juego *juego);
static void crearSueloCesped(Juego *juego);
static void actualizarJuego(Juego *juego);
static void dibujarMenu(Juego *juego);
static void dibujarPausa(Juego *juego);
static void dibujarFinPartida(Juego *juego);
static Rectangle rectanguloBotonCinematica(int indice);
static Rectangle rectanguloBotonFin(int indice, bool victoria);
static void cambiarEstado(Juego *juego, Estado estado);
static void apilarEstado(Juego *juego, Estado estado);
static void desapilarEstado(Juego *juego);
static Estado obtenerEstado(const Juego *juego);
static void iniciarPartida(Juego *juego);
static void iniciarIntroduccion(Juego *juego);
static void iniciarCinematicaVictoria(Juego *juego);
static void actualizarCinematicaVictoria(Juego *juego, float delta);
static void volverAlMenu(Juego *juego);
static void actualizarFisica(Jugador *jug, float alturaSuelo, float delta);
static float calcularGiroMascara(void);
static Vector3 transformarPuntoMascara(Vector3 puntoLocal,
                                       Vector3 posicionMascara, float giro);
static Vector3 calcularCentroMascara(Juego *juego, Vector3 posicionMascara,
                                     float giro);
static bool dispararMascara(Juego *juego, float giro);
static void actualizarProyectiles(Juego *juego, float delta);
static void causarDano(Juego *juego, int cantidad);
static void atacarMascara(Juego *juego);
static void limitarMapa(Jugador *jug);
static void centrarMascaraEnPlaza(Juego *juego);
static void reiniciarGuardianes(Juego *juego);
static void actualizarGuardianes(Juego *juego, float delta);
static void iniciarExplosion(Juego *juego);
static void actualizarExplosion(Juego *juego, float delta);
static void dibujarExplosion(const Juego *juego);
static void dibujarParticulasPoder(const Juego *juego);
static float suavizarCinematica(float progreso);
static int buscarHueso(Model modelo, const char *nombre);
static int buscarFotogramaReposo(Model modelo, ModelAnimation animacion);
static Vector3 obtenerCentroEmpunadura(Model espada);
static void dibujarEspada(Juego *juego, Vector3 posicionMaya,
                          float giroMaya, float escalaPersonaje);
static void dibujarJuego(Juego *juego);
static Vector3 transformarPuntoMascaraEscala(Vector3 puntoLocal,
                                              Vector3 posicionMascara,
                                              float giro, Vector3 escala);
static void dibujarModeloMascara(Juego *juego, Vector3 posicionMascara,
                                 float giro, Vector3 escala);
static void descargarJuego(Juego *juego);
static Rectangle rectanguloBotonMenu(int indice);

/* Inicializa raylib y ejecuta el ciclo de entrada, actualizacion y dibujo. */
int main(void) {
  InitWindow(1000, 900, "maldita mascara");
  rlSetClipPlanes(0.1, 150.0);
  SetTargetFPS(120);
  InitAudioDevice();
  Juego juego = {0};
  cargarJuego(&juego);
  EnableCursor();
  Cam(&jugador, juego.proyeccionOrtografica);

  /* Cada vuelta procesa un fotograma y luego presenta la escena. */
  while (!WindowShouldClose() && !juego.salir) {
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

/* Carga modelos, animaciones, audio, shaders, expresiones e iluminacion. */
static void cargarJuego(Juego *juego) {
  /* Carga las mallas antes de consultar sus esqueletos y cajas de limites. */
  juego->mascara = LoadModel("rostro.obj");
  juego->maya = LoadModel("exported-model.glb");
  juego->espada = LoadModel("sword.glb");
  juego->escenario = LoadModel(RUTA_ESCENARIO);
  juego->tieneEscenario = IsModelValid(juego->escenario);
  if (juego->tieneEscenario) {
    // Ajusta la plaza al area jugable; sus mallas se parten para conservar indices.
    juego->escalaEscenario = 0.5f;
  } else {
    TraceLog(LOG_ERROR, "No se pudo cargar el escenario %s", RUTA_ESCENARIO);
  }
  juego->animacionesMaya =
      LoadModelAnimations("exported-model.glb", &juego->cantidadAnimaciones);
  juego->animacionWalk = -1;
  juego->animacionAtaque = -1;
  juego->huesoManoDerecha = buscarHueso(juego->maya, "hand_r");

  /* Los indices de clips se resuelven por nombre, no por orden en el archivo. */
  for (int i = 0; i < juego->cantidadAnimaciones; i++) {
    if (strcmp(juego->animacionesMaya[i].name, "Walk") == 0) {
      juego->animacionWalk = i;
    } else if (strcmp(juego->animacionesMaya[i].name, "Sword_Attack") == 0) {
      juego->animacionAtaque = i;
    }
  }

  /* Ajusta el arma al tamano de Maya y localiza su empunadura. */
  if (!IsModelValid(juego->espada)) {
    TraceLog(LOG_ERROR, "No se pudo cargar el arma sword.glb");
  } else {
    BoundingBox cajaEspada = GetModelBoundingBox(juego->espada);
    float altoEspada = cajaEspada.max.y - cajaEspada.min.y;
    BoundingBox cajaMaya = GetModelBoundingBox(juego->maya);
    float altoMaya = cajaMaya.max.y - cajaMaya.min.y;
    juego->escalaEspada =
        altoEspada > 0.0f ? (altoMaya * jugador.tam.y * 0.4f) / altoEspada
                          : 1.0f;
    juego->centroEmpunadura = obtenerCentroEmpunadura(juego->espada);
    juego->tieneEspada = true;
    if (juego->huesoManoDerecha < 0) {
      TraceLog(LOG_WARNING,
               "No se encontro hand_r; la espada usara una posicion aproximada");
    }
  }

  /* Rechaza clips incompatibles con el esqueleto antes de reproducirlos. */
  if (juego->animacionWalk < 0) {
    TraceLog(LOG_ERROR, "No se encontro el clip de animacion Walk");
  } else if (juego->animacionesMaya[juego->animacionWalk].keyframeCount <= 0 ||
             !IsModelAnimationValid(
                 juego->maya, juego->animacionesMaya[juego->animacionWalk])) {
    TraceLog(LOG_ERROR,
             "El clip Walk no es valido para el esqueleto de exported-model.glb");
    juego->animacionWalk = -1;
  } else {
    juego->fotogramaReposoWalk =
        buscarFotogramaReposo(juego->maya,
                              juego->animacionesMaya[juego->animacionWalk]);
    UpdateModelAnimation(
        juego->maya, juego->animacionesMaya[juego->animacionWalk], 0.0f);
  }
  if (juego->animacionAtaque >= 0 &&
      (juego->animacionesMaya[juego->animacionAtaque].keyframeCount <= 0 ||
       !IsModelAnimationValid(
           juego->maya, juego->animacionesMaya[juego->animacionAtaque]))) {
    TraceLog(LOG_WARNING, "El clip Sword_Attack no es valido");
    juego->animacionAtaque = -1;
  }

  /* Las pistas largas se transmiten y los efectos cortos se cargan en memoria. */
  juego->musicaMenu = LoadMusicStream("fondo_menu.mp3");
  juego->musicaFondo = LoadMusicStream("Fondo.mp3");
  juego->musicaGameOver = LoadMusicStream("perder.mp3");
  juego->musicaVictoria = LoadMusicStream("final.mp3");
  // Los efectos cortos se mezclan con la musica sin detener las pistas.
  juego->sonidoCrack = LoadSound("crack.mp3");
  juego->sonidoExplosion = LoadSound("explosion.mp3");
  juego->sonidoGrito = LoadSound("grito.mp3");
  juego->tieneSonidoCrack = IsSoundValid(juego->sonidoCrack);
  juego->tieneSonidoExplosion = IsSoundValid(juego->sonidoExplosion);
  juego->tieneSonidoGrito = IsSoundValid(juego->sonidoGrito);
  if (!juego->tieneSonidoCrack) {
    TraceLog(LOG_ERROR, "No se pudo cargar el efecto crack.mp3");
  }
  if (!juego->tieneSonidoExplosion) {
    TraceLog(LOG_ERROR, "No se pudo cargar el efecto explosion.mp3");
  }
  if (!juego->tieneSonidoGrito) {
    TraceLog(LOG_ERROR, "No se pudo cargar el efecto grito.mp3");
  }
  PlayMusicStream(juego->musicaMenu);
  juego->pilaEstados[0] = MENU;
  juego->profundidadEstados = 1;

  /* Calcula los puntos de referencia usados por textura, colision y respaldo. */
  BoundingBox cajaMascara = GetModelBoundingBox(juego->mascara);
  juego->tieneExpresiones =
      ExpresionesIniciar(&juego->expresionesMascara, juego->mascara);
  if (!juego->tieneExpresiones) {
    TraceLog(LOG_ERROR,
             "No se pudieron inicializar las expresiones de la mascara");
  }
  juego->expresionMascara = 1;
  Vector3 tamMascara =
      Vector3Subtract(cajaMascara.max, cajaMascara.min);
  juego->centroMascaraLocal =
      Vector3Scale(Vector3Add(cajaMascara.min, cajaMascara.max), 0.5f);
  juego->centroReversoLocal = juego->centroMascaraLocal;
  juego->centroReversoLocal.z = cajaMascara.min.z - 0.02f;
  juego->escalaReverso =
      (Vector3){tamMascara.x * enemigo.tam.x * 0.5f,
                tamMascara.y * enemigo.tam.y * 0.5f,
                0.003f * enemigo.tam.z};
  juego->anchoMascara = tamMascara.x * enemigo.tam.x;
  juego->altoMascara = tamMascara.y * enemigo.tam.y;
  juego->profundidadMascara = tamMascara.z * enemigo.tam.z;
  juego->radioMascara =
      0.5f * sqrtf(juego->anchoMascara * juego->anchoMascara +
                   juego->profundidadMascara * juego->profundidadMascara);

  BoundingBox cajaMaya = GetModelBoundingBox(juego->maya);
  juego->alturaSuelo = -cajaMaya.min.y * jugador.tam.y;
  centrarMascaraEnPlaza(juego);
  juego->centroJugadorY =
      (cajaMaya.min.y + cajaMaya.max.y) * 0.5f * jugador.tam.y;
  juego->alturaMaya = (cajaMaya.max.y - cajaMaya.min.y) * jugador.tam.y;
  float anchoJugador = (cajaMaya.max.x - cajaMaya.min.x) * jugador.tam.x;
  float profundidadJugador =
      (cajaMaya.max.z - cajaMaya.min.z) * jugador.tam.z;
  juego->radioJugador =
      0.5f * sqrtf(anchoJugador * anchoJugador +
                   profundidadJugador * profundidadJugador);

  /* Un solo shader aplica iluminacion y la textura UV de la mascara. */
  juego->shader = LoadShader("lighting.vs", "lighting.fs");
  juego->reversoMascara =
      LoadModelFromMesh(GenMeshSphere(1.0f, 16, 24));
  for (int i = 0; i < juego->reversoMascara.materialCount; i++) {
    juego->reversoMascara.materials[i].shader = juego->shader;
  }
  juego->shader.locs[SHADER_LOC_VECTOR_VIEW] =
      GetShaderLocation(juego->shader, "viewPos");
  juego->maskModeLoc = GetShaderLocation(juego->shader, "maskMode");
  juego->maskTextureLoc =
      GetShaderLocation(juego->shader, "maskTextureEnabled");
  int ambientLoc = GetShaderLocation(juego->shader, "ambient");
  float ambientColor[4] = {0.45f, 0.45f, 0.5f, 1.0f};
  SetShaderValue(juego->shader, ambientLoc, ambientColor, SHADER_UNIFORM_VEC4);

  /* La cara es opcional; sin imagen se conserva el color base del modelo. */
  if (FileExists(RUTA_TEXTURA_CARA)) {
    juego->texturaCara = LoadTexture(RUTA_TEXTURA_CARA);
    if (juego->texturaCara.id != 0) {
      juego->tieneTexturaCara = true;
    } else {
      TraceLog(LOG_WARNING, "No se pudo cargar %s", RUTA_TEXTURA_CARA);
    }
  }

  /* Asigna shader/textura a cada material que participa en la escena. */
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
  for (int i = 0; i < juego->espada.materialCount; i++) {
    juego->espada.materials[i].shader = juego->shader;
  }
  for (int i = 0; i < juego->escenario.materialCount; i++) {
    juego->escenario.materials[i].shader = juego->shader;
  }
  /* Combina una luz puntual cercana con otra direccional para dar volumen. */
  juego->luz =
      CreateLight(LIGHT_POINT, (Vector3){0.0f, 10.0f, 5.0f}, Vector3Zero(),
                  (Color){155, 140, 115, 255}, juego->shader);
  juego->luzDireccional =
      CreateLight(LIGHT_DIRECTIONAL, (Vector3){-8.0f, 18.0f, -6.0f},
                  Vector3Zero(), (Color){135, 155, 205, 255}, juego->shader);
  crearSueloCesped(juego);
}

/* Generador determinista para que el detalle procedural sea reproducible. */
static unsigned int siguienteAleatorio(unsigned int *semilla) {
  *semilla ^= *semilla << 13;
  *semilla ^= *semilla >> 17;
  *semilla ^= *semilla << 5;
  return *semilla;
}

/* Construye una textura de hierba y repite sus UV sobre el plano del suelo. */
static void crearSueloCesped(Juego *juego) {
  /* El ruido de Perlin genera variaciones amplias en vez de un tablero. */
  Image imagen = GenImagePerlinNoise(256, 256, 0, 0, 12.0f);
  if (!IsImageValid(imagen)) {
    TraceLog(LOG_ERROR, "No se pudo crear la textura procedural del cesped");
    return;
  }

  ImageFormat(&imagen, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  Color *pixeles = (Color *)imagen.data;
  /* Convierte la intensidad en tonos verdes y luego agrega hojas individuales. */
  for (int i = 0; i < imagen.width * imagen.height; i++) {
    float intensidad = pixeles[i].r / 255.0f;
    pixeles[i] = (Color){(unsigned char)(28.0f + intensidad * 20.0f),
                         (unsigned char)(68.0f + intensidad * 52.0f),
                         (unsigned char)(24.0f + intensidad * 16.0f), 255};
  }

  unsigned int semilla = 90210u;
  for (int i = 0; i < 1600; i++) {
    int x = (int)(siguienteAleatorio(&semilla) % (unsigned int)imagen.width);
    int y = (int)(siguienteAleatorio(&semilla) % (unsigned int)imagen.height);
    int alto = 4 + (int)(siguienteAleatorio(&semilla) % 11u);
    int inclinacion = (int)(siguienteAleatorio(&semilla) % 7u) - 3;
    int yFinal = y - alto;
    if (yFinal < 0) {
      yFinal = 0;
    }
    int xFinal = Clamp(x + inclinacion, 0, imagen.width - 1);
    Color color = (i % 4 == 0) ? (Color){104, 145, 54, 255}
                               : (Color){24, 58, 20, 255};
    ImageDrawLine(&imagen, x, y, xFinal, yFinal, color);
  }

  /* Libera la imagen CPU tras subirla a GPU y aplica repeticion a las UV. */
  juego->texturaCesped = LoadTextureFromImage(imagen);
  UnloadImage(imagen);
  if (juego->texturaCesped.id == 0) {
    TraceLog(LOG_ERROR, "No se pudo cargar la textura procedural del cesped");
    return;
  }
  juego->tieneTexturaCesped = true;
  SetTextureWrap(juego->texturaCesped, TEXTURE_WRAP_REPEAT);
  SetTextureFilter(juego->texturaCesped, TEXTURE_FILTER_BILINEAR);

  Mesh malla = GenMeshPlane(TAMANO_MAPA, TAMANO_MAPA, 1, 1);
  juego->sueloCesped = LoadModelFromMesh(malla);
  if (!IsModelValid(juego->sueloCesped)) {
    TraceLog(LOG_ERROR, "No se pudo crear el modelo del suelo de cesped");
    UnloadTexture(juego->texturaCesped);
    juego->tieneTexturaCesped = false;
    return;
  }
  float repeticiones = TAMANO_MAPA / 4.0f;
  for (int i = 0; i < juego->sueloCesped.meshCount; i++) {
    Mesh *mallaSuelo = &juego->sueloCesped.meshes[i];
    if (mallaSuelo->texcoords == NULL) {
      continue;
    }
    for (int vertice = 0; vertice < mallaSuelo->vertexCount; vertice++) {
      mallaSuelo->texcoords[vertice * 2] *= repeticiones;
      mallaSuelo->texcoords[vertice * 2 + 1] *= repeticiones;
    }
    UpdateMeshBuffer(*mallaSuelo, 1, mallaSuelo->texcoords,
                     mallaSuelo->vertexCount * 2 *
                         (int)sizeof(*mallaSuelo->texcoords),
                     0);
  }
  for (int i = 0; i < juego->sueloCesped.materialCount; i++) {
    juego->sueloCesped.materials[i].shader = juego->shader;
    SetMaterialTexture(&juego->sueloCesped.materials[i],
                       MATERIAL_MAP_DIFFUSE, juego->texturaCesped);
  }
}

/* Actualiza musica, entradas, escenas, combate, expresiones y luces del frame. */
static void actualizarJuego(Juego *juego) {
  float delta = GetFrameTime();
  Estado estado = obtenerEstado(juego);

  /* El menu acepta raton, Enter para iniciar y Escape para salir. */
  if (estado == MENU) {
    UpdateMusicStream(juego->musicaMenu);
    Cam(&jugador, juego->proyeccionOrtografica);
    if (IsKeyPressed(KEY_ENTER) ||
        (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
         CheckCollisionPointRec(GetMousePosition(),
                                rectanguloBotonMenu(0)))) {
      iniciarIntroduccion(juego);
    } else if (IsKeyPressed(KEY_ESCAPE) ||
               (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
                CheckCollisionPointRec(GetMousePosition(),
                                       rectanguloBotonMenu(1)))) {
      juego->salir = true;
    }
  } else if (estado == CINEMATICA) {
    bool clic = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    bool omitir = IsKeyPressed(KEY_ENTER) ||
                  (clic && CheckCollisionPointRec(
                               GetMousePosition(),
                               rectanguloBotonCinematica(1)));
    bool alternarPausa =
        IsKeyPressed(KEY_P) ||
        (clic && CheckCollisionPointRec(
                     GetMousePosition(), rectanguloBotonCinematica(0)));
    if (omitir) {
      juego->cinematicaPausada = false;
      iniciarPartida(juego);
    } else if (alternarPausa) {
      juego->cinematicaPausada = !juego->cinematicaPausada;
      if (juego->cinematicaPausada) {
        PauseMusicStream(juego->musicaFondo);
      } else {
        ResumeMusicStream(juego->musicaFondo);
      }
    } else if (!juego->cinematicaPausada) {
      UpdateMusicStream(juego->musicaFondo);
      int fotogramasWalk =
          juego->animacionWalk >= 0
              ? juego->animacionesMaya[juego->animacionWalk].keyframeCount
              : 0;
      int fotogramasAtaque =
          juego->animacionAtaque >= 0
              ? juego->animacionesMaya[juego->animacionAtaque].keyframeCount
              : 0;
      bool terminada = CinematicaActualizar(
          &juego->cinematica, delta, jugador.pos_es, enemigo.pos_ene,
          juego->posicionesGuardianesInicio, fotogramasWalk, fotogramasAtaque,
          false, &juego->frameCinematica);
      camara = juego->frameCinematica.camara;
      for (int i = 0; i < CANTIDAD_GUARDIANES; i++) {
        juego->guardianes[i].posicion =
            juego->frameCinematica.posicionesGuardianes[i];
      }
      if (juego->frameCinematica.mayaAtacando &&
          juego->animacionAtaque >= 0) {
        UpdateModelAnimation(
            juego->maya, juego->animacionesMaya[juego->animacionAtaque],
            juego->frameCinematica.fotogramaAtaque);
      } else if (juego->frameCinematica.mayaCaminando) {
        UpdateModelAnimation(
            juego->maya, juego->animacionesMaya[juego->animacionWalk],
            juego->frameCinematica.fotogramaWalk);
      } else if (juego->animacionWalk >= 0) {
        UpdateModelAnimation(
            juego->maya, juego->animacionesMaya[juego->animacionWalk],
            (float)juego->fotogramaReposoWalk);
      }
      if (terminada) {
        juego->cinematicaPausada = false;
        iniciarPartida(juego);
      }
    }
  } else if (estado == CINEMATICA_VICTORIA) {
    UpdateMusicStream(juego->musicaVictoria);
    actualizarCinematicaVictoria(juego, delta);
  } else if (estado == JUGANDO) {
    UpdateMusicStream(juego->musicaFondo);

    /* Pausa detiene el control sin borrar el estado de juego apilado. */
    if (IsKeyPressed(KEY_P)) {
      apilarEstado(juego, PAUSA);
      PauseMusicStream(juego->musicaFondo);
      EnableCursor();
    } else {
      if (IsKeyPressed(KEY_O)) {
        juego->proyeccionOrtografica = !juego->proyeccionOrtografica;
      }

      /* Movimiento, limites, gravedad y camara se actualizan en ese orden. */
      bool moviendo = movJugador(&jugador);
      limitarMapa(&jugador);
      actualizarFisica(&jugador, juego->alturaSuelo, delta);
      Cam(&jugador, juego->proyeccionOrtografica);

      // No reiniciar el clip: se puede atacar de nuevo al terminar la animacion.
      if ((IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) ||
           IsKeyPressed(KEY_K)) &&
          !juego->atacando &&
          juego->temporizadorAtaque >= 0.35f) {
        juego->atacando = juego->animacionAtaque >= 0;
        juego->fotogramaAtaque = 0.0f;
        atacarMascara(juego);
        juego->temporizadorAtaque = 0.0f;
      } else {
        juego->temporizadorAtaque += delta;
      }

      if (juego->atacando && juego->animacionAtaque >= 0) {
        int cantidadFotogramas =
            juego->animacionesMaya[juego->animacionAtaque].keyframeCount;
        juego->fotogramaAtaque += delta * 90.0f;
        if (juego->fotogramaAtaque >= cantidadFotogramas) {
          juego->fotogramaAtaque = (float)(cantidadFotogramas - 1);
          juego->atacando = false;
        }
        UpdateModelAnimation(
            juego->maya, juego->animacionesMaya[juego->animacionAtaque],
            (int)juego->fotogramaAtaque);
      } else if (moviendo && juego->animacionWalk >= 0) {
        int cantidadFotogramas =
            juego->animacionesMaya[juego->animacionWalk].keyframeCount;
        juego->fotogramaWalk =
            fmodf(juego->fotogramaWalk + delta * 45.0f,
                  (float)cantidadFotogramas);
        UpdateModelAnimation(
            juego->maya, juego->animacionesMaya[juego->animacionWalk],
            (int)juego->fotogramaWalk);
      }

      /* Los enemigos y proyectiles dejan de actualizarse al salir del combate. */
      if (obtenerEstado(juego) == JUGANDO) {
        float giroMascara = calcularGiroMascara();
        juego->temporizadorDisparo += delta;
        if (juego->temporizadorDisparo >= INTERVALO_DISPARO_MASCARA &&
            dispararMascara(juego, giroMascara)) {
          juego->temporizadorDisparo = 0.0f;
        }
        actualizarProyectiles(juego, delta);

        if (obtenerEstado(juego) == JUGANDO) {
          Vector3 centroJugador =
              Vector3Add(jugador.pos_es, (Vector3){0.0f, juego->centroJugadorY,
                                                    0.0f});
          Vector3 centroMascara =
              calcularCentroMascara(juego, enemigo.pos_ene, giroMascara);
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
        if (obtenerEstado(juego) == JUGANDO) {
          actualizarGuardianes(juego, delta);
        }
      }
    }
  } else if (estado == PAUSA) {
    if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ENTER) ||
        (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
         CheckCollisionPointRec(GetMousePosition(),
                                (Rectangle){300, 400, 400, 60}))) {
      desapilarEstado(juego);
      ResumeMusicStream(juego->musicaFondo);
      DisableCursor();
    } else if (IsKeyPressed(KEY_ESCAPE) ||
               (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
                CheckCollisionPointRec(GetMousePosition(),
                                       (Rectangle){300, 480, 400, 60}))) {
      StopMusicStream(juego->musicaFondo);
      EnableCursor();
      volverAlMenu(juego);
    }
  } else if (estado == VICTORIA || estado == GAME_OVER) {
    if (estado == GAME_OVER) {
      UpdateMusicStream(juego->musicaGameOver);
      actualizarExplosion(juego, delta);
    } else {
      UpdateMusicStream(juego->musicaVictoria);
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
      Vector2 mouse = GetMousePosition();
      if (CheckCollisionPointRec(
              mouse, rectanguloBotonFin(0, estado == VICTORIA))) {
        iniciarPartida(juego);
      } else if (estado == GAME_OVER &&
                 CheckCollisionPointRec(mouse, rectanguloBotonFin(1, false))) {
        iniciarIntroduccion(juego);
      } else if (CheckCollisionPointRec(
                     mouse, rectanguloBotonFin(
                                estado == GAME_OVER ? 2 : 1,
                                estado == VICTORIA))) {
        volverAlMenu(juego);
      }
    }
  }

  /* Las expresiones responden a la fase narrativa o al estado del combate. */
  if (juego->tieneExpresiones && estado == CINEMATICA &&
      !juego->cinematicaPausada) {
    juego->expresionMascara = juego->frameCinematica.expresionMascara;
    ExpresionesActualizar(&juego->expresionesMascara, juego->mascara,
                          juego->expresionMascara, delta);
  } else if (juego->tieneExpresiones && estado == CINEMATICA_VICTORIA) {
    juego->expresionMascara = 6;
    ExpresionesActualizar(&juego->expresionesMascara, juego->mascara,
                          juego->expresionMascara, delta);
  } else if (juego->tieneExpresiones && estado == JUGANDO) {
    juego->temporizadorReaccionMascara =
        fmaxf(0.0f, juego->temporizadorReaccionMascara - delta);
    juego->expresionMascara = enemigo.vida < 500 ? 5 : 1;
    if (juego->temporizadorReaccionMascara > 0.0f) {
      juego->expresionMascara = 3;
    }
    ExpresionesActualizar(&juego->expresionesMascara, juego->mascara,
                          juego->expresionMascara, delta);
  }

  float cameraPos[3] = {camara.position.x, camara.position.y,
                        camara.position.z};
  SetShaderValue(juego->shader,
                 juego->shader.locs[SHADER_LOC_VECTOR_VIEW], cameraPos,
                 SHADER_UNIFORM_VEC3);
  UpdateLightValues(juego->shader, juego->luz);
  UpdateLightValues(juego->shader, juego->luzDireccional);
}

/* Reemplaza la pila por una escena nueva, descartando estados anteriores. */
static void cambiarEstado(Juego *juego, Estado estado) {
  juego->profundidadEstados = 1;
  juego->pilaEstados[0] = estado;
}

/* Agrega un estado superpuesto, usado por ejemplo para pausar el juego. */
static void apilarEstado(Juego *juego, Estado estado) {
  if (juego->profundidadEstados < MAX_PILA_ESTADOS) {
    juego->pilaEstados[juego->profundidadEstados++] = estado;
  }
}

/* Retira el estado superior y revela el que estaba activo anteriormente. */
static void desapilarEstado(Juego *juego) {
  if (juego->profundidadEstados > 1) {
    juego->profundidadEstados--;
  }
}

/* Devuelve el estado visible; usa el menu si la pila aun esta vacia. */
static Estado obtenerEstado(const Juego *juego) {
  if (juego->profundidadEstados <= 0) {
    return MENU;
  }
  return juego->pilaEstados[juego->profundidadEstados - 1];
}

/* Reinicia vida, enemigos y temporizadores y entra directamente al combate. */
static void iniciarPartida(Juego *juego) {
  StopMusicStream(juego->musicaMenu);
  StopMusicStream(juego->musicaVictoria);
  if (juego->tieneSonidoGrito) {
    StopSound(juego->sonidoGrito);
  }
  Reseteo(&jugador, &enemigo, 100, &juego->musicaFondo,
          &juego->musicaGameOver);
  centrarMascaraEnPlaza(juego);
  reiniciarGuardianes(juego);
  memset(juego->proyectiles, 0, sizeof(juego->proyectiles));
  memset(juego->particulas, 0, sizeof(juego->particulas));
  juego->explosionActiva = false;
  juego->temporizadorDisparo = 0.0f;
  juego->temporizadorDanoContacto = 0.0f;
  juego->temporizadorAtaque = 0.35f;
  juego->temporizadorReaccionMascara = 0.0f;
  juego->expresionMascara = 1;
  juego->fotogramaWalk = 0.0f;
  juego->fotogramaAtaque = 0.0f;
  juego->atacando = false;
  juego->cinematicaPausada = false;
  if (juego->animacionWalk >= 0) {
    UpdateModelAnimation(
        juego->maya, juego->animacionesMaya[juego->animacionWalk], 0);
  }
  cambiarEstado(juego, JUGANDO);
  DisableCursor();
  Cam(&jugador, juego->proyeccionOrtografica);
}

/* Prepara actores y camara, y lanza la introduccion que puede omitirse. */
static void iniciarIntroduccion(Juego *juego) {
  StopMusicStream(juego->musicaMenu);
  StopMusicStream(juego->musicaVictoria);
  if (juego->tieneSonidoGrito) {
    StopSound(juego->sonidoGrito);
  }
  Reseteo(&jugador, &enemigo, 100, &juego->musicaFondo,
          &juego->musicaGameOver);
  centrarMascaraEnPlaza(juego);
  reiniciarGuardianes(juego);
  memset(juego->particulas, 0, sizeof(juego->particulas));
  juego->explosionActiva = false;
  juego->temporizadorReaccionMascara = 0.0f;
  juego->expresionMascara = 1;
  juego->cinematicaPausada = false;
  CinematicaIniciar(&juego->cinematica);
  int fotogramasWalk =
      juego->animacionWalk >= 0
          ? juego->animacionesMaya[juego->animacionWalk].keyframeCount
          : 0;
  int fotogramasAtaque =
      juego->animacionAtaque >= 0
          ? juego->animacionesMaya[juego->animacionAtaque].keyframeCount
          : 0;
  CinematicaActualizar(&juego->cinematica, 0.0f, jugador.pos_es,
                       enemigo.pos_ene, juego->posicionesGuardianesInicio,
                       fotogramasWalk,
                       fotogramasAtaque, false,
                       &juego->frameCinematica);
  camara = juego->frameCinematica.camara;
  if (juego->animacionWalk >= 0) {
    UpdateModelAnimation(
        juego->maya, juego->animacionesMaya[juego->animacionWalk], 0);
  }
  cambiarEstado(juego, CINEMATICA);
  EnableCursor();
}

/* Detiene pistas de escena activa y restaura el menu con cursor visible. */
static void volverAlMenu(Juego *juego) {
  StopMusicStream(juego->musicaFondo);
  StopMusicStream(juego->musicaGameOver);
  StopMusicStream(juego->musicaVictoria);
  if (juego->tieneSonidoGrito) {
    StopSound(juego->sonidoGrito);
  }
  cambiarEstado(juego, MENU);
  PlayMusicStream(juego->musicaMenu);
  EnableCursor();
}

/* Integra gravedad vertical y fija los pies de Maya al tocar el suelo. */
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

/* Mantiene a Maya dentro del rectangulo de juego en el plano XZ. */
static void limitarMapa(Jugador *jug) {
  jug->pos_es.x = Clamp(jug->pos_es.x, -LIMITE_JUGADOR, LIMITE_JUGADOR);
  jug->pos_es.z = Clamp(jug->pos_es.z, -LIMITE_JUGADOR, LIMITE_JUGADOR);
}

/* Centra la mascara en la plaza y compensa su origen para apoyarla en el piso. */
static void centrarMascaraEnPlaza(Juego *juego) {
  float minMascaraY =
      juego->centroMascaraLocal.y -
      juego->altoMascara / (2.0f * enemigo.tam.y);
  enemigo.pos_ene =
      (Vector3){0.0f,
                ALTURA_PLAZA - minMascaraY * enemigo.tam.y,
                CENTRO_PLAZA_Z};
}

/* Restaura las dos capsulas y guarda sus posiciones para reaparecer despues. */
static void reiniciarGuardianes(Juego *juego) {
  float piso = ALTURA_PLAZA;
  juego->guardianes[0] =
      (Guardian){.posicion = {-5.0f, piso, CENTRO_PLAZA_Z - 2.0f},
                 .temporizadorAtaque = 0.0f,
                 .temporizadorRespawn = 0.0f,
                 .vida = 2};
  juego->guardianes[1] =
      (Guardian){.posicion = {5.0f, piso, CENTRO_PLAZA_Z - 2.0f},
                 .temporizadorAtaque = 0.0f,
                 .temporizadorRespawn = 0.0f,
                 .vida = 2};
  for (int i = 0; i < CANTIDAD_GUARDIANES; i++) {
    juego->posicionesGuardianesInicio[i] = juego->guardianes[i].posicion;
  }
}

/* Mueve las capsulas hacia Maya, les aplica enfriamiento y gestiona respawn. */
static void actualizarGuardianes(Juego *juego, float delta) {
  for (int i = 0; i < CANTIDAD_GUARDIANES; i++) {
    Guardian *guardian = &juego->guardianes[i];
    if (guardian->vida <= 0) {
      /* Los guardianes derrotados esperan su intervalo antes de reaparecer. */
      guardian->temporizadorRespawn += delta;
      if (guardian->temporizadorRespawn >= INTERVALO_RESPAWN_GUARDIAN) {
        guardian->posicion = juego->posicionesGuardianesInicio[i];
        guardian->temporizadorAtaque = 0.0f;
        guardian->temporizadorRespawn = 0.0f;
        guardian->vida = 2;
      }
      continue;
    }
    Vector3 haciaJugador = Vector3Subtract(jugador.pos_es, guardian->posicion);
    haciaJugador.y = 0.0f;
    float distancia = Vector3Length(haciaJugador);

    if (distancia <= DISTANCIA_ATAQUE_GUARDIAN) {
      /* Al entrar en alcance, el guardian se detiene y espera el enfriamiento. */
      guardian->temporizadorAtaque += delta;
      if (guardian->temporizadorAtaque >= INTERVALO_ATAQUE_GUARDIAN) {
        /* Se acerca solo hasta el borde del alcance para evitar atravesar a Maya. */
        guardian->temporizadorAtaque = 0.0f;
        causarDano(juego, DANIO_ATAQUE_GUARDIAN);
        if (obtenerEstado(juego) != JUGANDO) {
          return;
        }
      }
      continue;
    }

    guardian->temporizadorAtaque = 0.0f;
    if (distancia > 0.0001f) {
      float recorrido =
          fminf(VELOCIDAD_GUARDIAN * delta,
                distancia - DISTANCIA_ATAQUE_GUARDIAN);
      guardian->posicion = Vector3Add(
          guardian->posicion,
          Vector3Scale(Vector3Scale(haciaJugador, 1.0f / distancia),
                       recorrido));
      guardian->posicion.x =
          Clamp(guardian->posicion.x, -LIMITE_JUGADOR, LIMITE_JUGADOR);
      guardian->posicion.z =
          Clamp(guardian->posicion.z, -LIMITE_JUGADOR, LIMITE_JUGADOR);
    }
  }
}

/* Busca un hueso por nombre y devuelve -1 si el modelo no lo contiene. */
static int buscarHueso(Model modelo, const char *nombre) {
  for (unsigned int i = 0; i < modelo.skeleton.boneCount; i++) {
    if (strcmp(modelo.skeleton.bones[i].name, nombre) == 0) {
      return (int)i;
    }
  }
  return -1;
}

/* Elige el fotograma de Walk mas cercano a la pose base para las pausas. */
static int buscarFotogramaReposo(Model modelo, ModelAnimation animacion) {
  if (modelo.skeleton.bindPose == NULL || animacion.keyframePoses == NULL ||
      animacion.keyframeCount <= 0) {
    return 0;
  }

  int mejorFotograma = 0;
  float mejorPuntaje = FLT_MAX;
  for (int f = 0; f < animacion.keyframeCount; f++) {
    if (animacion.keyframePoses[f] == NULL) {
      continue;
    }

    float puntaje = 0.0f;
    unsigned int cantidadHuesos = modelo.skeleton.boneCount;
    if (cantidadHuesos > animacion.boneCount) {
      cantidadHuesos = animacion.boneCount;
    }
    for (unsigned int b = 0; b < cantidadHuesos; b++) {
      Transform pose = animacion.keyframePoses[f][b];
      Transform base = modelo.skeleton.bindPose[b];
      Vector3 diferenciaTraslacion =
          Vector3Subtract(pose.translation, base.translation);
      Vector3 diferenciaEscala = Vector3Subtract(pose.scale, base.scale);
      float similitudRotacion =
          pose.rotation.x * base.rotation.x +
          pose.rotation.y * base.rotation.y +
          pose.rotation.z * base.rotation.z +
          pose.rotation.w * base.rotation.w;
      puntaje += Vector3LengthSqr(diferenciaTraslacion) +
                 0.1f * Vector3LengthSqr(diferenciaEscala) +
                 0.25f * (1.0f - Clamp(fabsf(similitudRotacion), 0.0f, 1.0f));
    }

    if (puntaje < mejorPuntaje) {
      mejorPuntaje = puntaje;
      mejorFotograma = f;
    }
  }
  return mejorFotograma;
}

/* Estima el centro de la empunadura examinando las piezas del modelo de espada. */
static Vector3 obtenerCentroEmpunadura(Model espada) {
  BoundingBox limitesEspada = GetModelBoundingBox(espada);
  float altoEspada = limitesEspada.max.y - limitesEspada.min.y;
  float limiteSuperior = limitesEspada.min.y + altoEspada * 0.25f;
  float mayorAltura = 0.0f;
  Vector3 centro = {0.0f, limitesEspada.min.y + altoEspada * 0.1f, 0.0f};

  for (int i = 0; i < espada.meshCount; i++) {
    if (espada.meshes[i].vertices == NULL) {
      continue;
    }
    BoundingBox limitesPieza = GetMeshBoundingBox(espada.meshes[i]);
    float alturaPieza = limitesPieza.max.y - limitesPieza.min.y;
    if (limitesPieza.max.y <= limiteSuperior && alturaPieza > mayorAltura) {
      mayorAltura = alturaPieza;
      centro = Vector3Scale(
          Vector3Add(limitesPieza.min, limitesPieza.max), 0.5f);
    }
  }

  if (mayorAltura <= 0.0f) {
    TraceLog(LOG_WARNING,
             "No se identifico la empunadura; se usara el origen de sword.glb");
  }
  return centro;
}

/* Calcula la transformacion de mano y arma para fijar la espada a Maya. */
static void dibujarEspada(Juego *juego, Vector3 posicionMaya,
                          float giroMaya, float escalaPersonaje) {
  if (!juego->tieneEspada) {
    return;
  }

  // Reproducir la matriz que construye DrawModelEx para Maya.
  Matrix transformacionEscala =
      MatrixScale(jugador.tam.x * escalaPersonaje,
                  jugador.tam.y * escalaPersonaje,
                  jugador.tam.z * escalaPersonaje);
  Matrix transformacionGiro = MatrixRotateY(giroMaya * DEG2RAD);
  Matrix transformacionPosicion =
      MatrixTranslate(posicionMaya.x, posicionMaya.y, posicionMaya.z);
  Matrix transformacionDibujo = MatrixMultiply(
      MatrixMultiply(transformacionEscala, transformacionGiro),
      transformacionPosicion);
  Matrix transformacionMaya =
      MatrixMultiply(juego->maya.transform, transformacionDibujo);
  Quaternion rotacionMano = {0.0f, 0.0f, 0.0f, 1.0f};
  int hueso = juego->huesoManoDerecha;
  Matrix transformacionMundoMano;
  Matrix rotacionMundoMano = MatrixRotateY(giroMaya * DEG2RAD);
  /* Usa la pose animada si existe; de lo contrario, aproxima la mano. */
  if (hueso >= 0 && juego->maya.skeleton.bones != NULL &&
      (juego->maya.currentPose != NULL ||
       juego->maya.skeleton.bindPose != NULL) &&
      juego->maya.skeleton.boneCount > 0 &&
      (unsigned int)hueso < juego->maya.skeleton.boneCount) {
    Transform pose =
        juego->maya.currentPose != NULL
            ? juego->maya.currentPose[hueso]
            : juego->maya.skeleton.bindPose[hueso];
    Matrix transformacionPose = MatrixMultiply(
        MatrixMultiply(
            MatrixScale(pose.scale.x, pose.scale.y, pose.scale.z),
            QuaternionToMatrix(pose.rotation)),
        MatrixTranslate(pose.translation.x, pose.translation.y,
                        pose.translation.z));
    transformacionMundoMano =
        MatrixMultiply(transformacionPose, transformacionMaya);
    rotacionMundoMano = MatrixMultiply(QuaternionToMatrix(pose.rotation),
                                       MatrixRotateY(giroMaya * DEG2RAD));
  } else {
    Matrix manoAproximada = MatrixTranslate(0.35f, 1.3f, 0.0f);
    transformacionMundoMano =
        MatrixMultiply(manoAproximada, transformacionMaya);
  }

  /* Alinea la empunadura con la palma, no el centro del modelo de espada. */
  Vector3 posicionMano = Vector3Transform(
      (Vector3){0.0f, DESPLAZAMIENTO_PALMA, 0.0f},
      transformacionMundoMano);
  rotacionMano =
      QuaternionNormalize(QuaternionFromMatrix(rotacionMundoMano));

  float escalaArma = juego->escalaEspada * escalaPersonaje;
  Vector3 escalaEspada = {escalaArma, escalaArma, escalaArma};
  /* Corrige el eje de importacion antes de aplicar la rotacion de la mano. */
  Matrix rotacionCorrectora = MatrixRotateX(PI);
  Matrix rotacionArma =
      MatrixMultiply(rotacionCorrectora,
                     QuaternionToMatrix(rotacionMano));
  Matrix transformacionEspadaSinPosicion = MatrixMultiply(
      juego->espada.transform,
      MatrixMultiply(MatrixScale(escalaEspada.x, escalaEspada.y,
                                 escalaEspada.z),
                     rotacionArma));
  Vector3 desplazamientoEmpunadura = Vector3Transform(
      juego->centroEmpunadura, transformacionEspadaSinPosicion);
  Vector3 posicionEspada =
      Vector3Subtract(posicionMano, desplazamientoEmpunadura);

  Vector3 ejeRotacion;
  float anguloRotacion;
  Quaternion rotacionFinal =
      QuaternionNormalize(QuaternionFromMatrix(rotacionArma));
  QuaternionToAxisAngle(rotacionFinal, &ejeRotacion, &anguloRotacion);
  DrawModelEx(juego->espada, posicionEspada, ejeRotacion,
              anguloRotacion * RAD2DEG,
              escalaEspada, WHITE);
}

/* Orienta el frente de la mascara hacia la posicion actual de Maya. */
static float calcularGiroMascara(void) {
  Vector3 dir = Vector3Subtract(jugador.pos_es, enemigo.pos_ene);
  dir.y = 0.0f;
  if (Vector3LengthSqr(dir) <= 0.0001f) {
    return 0.0f;
  }
  return atan2f(dir.x, dir.z) * RAD2DEG;
}

/* Transforma un punto local usando la escala actual de la mascara. */
static Vector3 transformarPuntoMascara(Vector3 puntoLocal,
                                        Vector3 posicionMascara, float giro) {
  return transformarPuntoMascaraEscala(puntoLocal, posicionMascara, giro,
                                       enemigo.tam);
}

/* Escala, gira y traslada un punto de la malla de la mascara al mundo. */
static Vector3 transformarPuntoMascaraEscala(Vector3 puntoLocal,
                                              Vector3 posicionMascara,
                                              float giro, Vector3 escala) {
  Vector3 centro = Vector3Multiply(puntoLocal, escala);
  float radianes = giro * DEG2RAD;
  float coseno = cosf(radianes);
  float seno = sinf(radianes);

  return (Vector3){posicionMascara.x + coseno * centro.x + seno * centro.z,
                   posicionMascara.y + centro.y,
                   posicionMascara.z - seno * centro.x + coseno * centro.z};
}

/* Devuelve el centro geometrico de la mascara en coordenadas del mundo. */
static Vector3 calcularCentroMascara(Juego *juego, Vector3 posicionMascara,
                                     float giro) {
  return transformarPuntoMascara(juego->centroMascaraLocal,
                                 posicionMascara, giro);
}

/* Dibuja el frente texturizado y el reverso negro con la escala indicada. */
static void dibujarModeloMascara(Juego *juego, Vector3 posicionMascara,
                                 float giro, Vector3 escala) {
  Vector3 centroReverso = transformarPuntoMascaraEscala(
      juego->centroReversoLocal, posicionMascara, giro, escala);
  Vector3 factorEscala = {escala.x / enemigo.tam.x,
                          escala.y / enemigo.tam.y,
                          escala.z / enemigo.tam.z};
  Vector3 escalaReverso = Vector3Multiply(juego->escalaReverso, factorEscala);
  int textureEnabled = juego->tieneTexturaCara ? 1 : 0;
  int maskMode = 0;

  SetShaderValue(juego->shader, juego->maskTextureLoc, &textureEnabled,
                 SHADER_UNIFORM_INT);

  /* Primero cubre la parte trasera y luego dibuja el frente con la textura. */
  maskMode = 2;
  SetShaderValue(juego->shader, juego->maskModeLoc, &maskMode,
                 SHADER_UNIFORM_INT);
  DrawModelEx(juego->reversoMascara, centroReverso, (Vector3){0, 1, 0}, giro,
              escalaReverso, BLACK);
  maskMode = 1;
  SetShaderValue(juego->shader, juego->maskModeLoc, &maskMode,
                 SHADER_UNIFORM_INT);
  DrawModelEx(juego->mascara, posicionMascara, (Vector3){0, 1, 0}, giro,
              escala, juego->tieneTexturaCara ? WHITE : YELLOW);
  maskMode = 0;
  SetShaderValue(juego->shader, juego->maskModeLoc, &maskMode,
                 SHADER_UNIFORM_INT);
}

/* Crea un proyectil libre y lo dirige desde la mascara hasta Maya. */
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

  /* La normal frontal define el punto de salida y el primer rumbo del disparo. */
  float radianes = giro * DEG2RAD;
  Vector3 frente = {sinf(radianes), 0.0f, cosf(radianes)};
  Vector3 centroMascara =
      calcularCentroMascara(juego, enemigo.pos_ene, giro);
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

/* Avanza proyectiles, los elimina al caducar y aplica dano por impacto. */
static void actualizarProyectiles(Juego *juego, float delta) {
  Vector3 centroJugador =
      Vector3Add(jugador.pos_es, (Vector3){0.0f, juego->centroJugadorY, 0.0f});

  for (int i = 0; i < MAX_PROYECTILES; i++) {
    Proyectil *proyectil = &juego->proyectiles[i];
    if (!proyectil->estado) {
      continue;
    }

    /* Avanza en linea recta; cada impacto consume el proyectil y causa dano. */
    proyectil->pos_pro =
        Vector3Add(proyectil->pos_pro,
                   Vector3Scale(proyectil->dir, VELOCIDAD_PROYECTIL * delta));
    proyectil->tiempoRestante -= delta;

    if (proyectil->tiempoRestante <= 0.0f) {
      proyectil->estado = false;
    } else if (CheckCollisionSpheres(proyectil->pos_pro, 0.25f,
                                     centroJugador, juego->radioJugador)) {
      proyectil->estado = false;
      causarDano(juego, 10);
      if (obtenerEstado(juego) != JUGANDO) {
        break;
      }
    }
  }
}

/* Resta vida y cambia a derrota cuando Maya llega a cero puntos de vida. */
static void causarDano(Juego *juego, int cantidad) {
  if (obtenerEstado(juego) != JUGANDO) {
    return;
  }

  jugador.vida -= cantidad;
  if (jugador.vida <= 0) {
    jugador.vida = 0;
    iniciarExplosion(juego);
    cambiarEstado(juego, GAME_OVER);
    EnableCursor();
    StopMusicStream(juego->musicaFondo);
    StopMusicStream(juego->musicaVictoria);
    PlayMusicStream(juego->musicaGameOver);
  }
}

/* Dispersa particulas rojas y reproduce el efecto de derrota de Maya. */
static void iniciarExplosion(Juego *juego) {
  static const Color colores[] = {
      {255, 30, 30, 255}, {220, 0, 0, 255}, {155, 0, 0, 255}};
  juego->origenExplosion =
      Vector3Add(jugador.pos_es, (Vector3){0.0f, juego->centroJugadorY, 0.0f});
  juego->tiempoExplosion = 0.0f;
  juego->explosionActiva = true;
  // El audio se dispara junto con la expansion visual de Maya.
  if (juego->tieneSonidoExplosion) {
    PlaySound(juego->sonidoExplosion);
  }

  /* Direcciones aleatorias reparten particulas rojas desde el centro de Maya. */
  for (int i = 0; i < CANTIDAD_PARTICULAS_EXPLOSION; i++) {
    ParticulaExplosiva *particula = &juego->particulas[i];
    Vector3 direccion = {
        GetRandomValue(-1000, 1000) / 1000.0f,
        GetRandomValue(-1000, 1000) / 1000.0f,
        GetRandomValue(-1000, 1000) / 1000.0f};
    if (Vector3LengthSqr(direccion) < 0.0001f) {
      direccion = (Vector3){0.0f, 1.0f, 0.0f};
    } else {
      direccion = Vector3Normalize(direccion);
    }

    particula->posicion = juego->origenExplosion;
    particula->velocidad =
        Vector3Scale(direccion, GetRandomValue(35, 90) / 10.0f);
    particula->vida = GetRandomValue(10, 20) / 10.0f;
    particula->vidaMaxima = particula->vida;
    particula->radio = GetRandomValue(6, 14) / 100.0f;
    particula->color = colores[i % (sizeof(colores) / sizeof(colores[0]))];
  }
}

/* Actualiza movimiento, gravedad y vida de las particulas de derrota. */
static void actualizarExplosion(Juego *juego, float delta) {
  if (!juego->explosionActiva) {
    return;
  }

  juego->tiempoExplosion += delta;
  int particulasVivas = 0;
  for (int i = 0; i < CANTIDAD_PARTICULAS_EXPLOSION; i++) {
    ParticulaExplosiva *particula = &juego->particulas[i];
    if (particula->vida <= 0.0f) {
      continue;
    }

    particula->vida -= delta;
    if (particula->vida <= 0.0f) {
      particula->vida = 0.0f;
      continue;
    }
    particula->posicion =
        Vector3Add(particula->posicion,
                   Vector3Scale(particula->velocidad, delta));
    particula->velocidad.y -= 2.5f * delta;
    particula->velocidad =
        Vector3Scale(particula->velocidad, fmaxf(0.0f, 1.0f - delta * 0.8f));
    particulasVivas++;
  }

  if (particulasVivas == 0) {
    juego->explosionActiva = false;
  }
}

/* Dibuja la onda inicial y las particulas que aun siguen activas. */
static void dibujarExplosion(const Juego *juego) {
  if (juego->tiempoExplosion < 0.25f) {
    float progreso = juego->tiempoExplosion / 0.25f;
    DrawSphere(juego->origenExplosion, 0.25f + progreso * 2.5f,
               Fade(RED, 1.0f - progreso));
  }

  for (int i = 0; i < CANTIDAD_PARTICULAS_EXPLOSION; i++) {
    const ParticulaExplosiva *particula = &juego->particulas[i];
    if (particula->vida <= 0.0f) {
      continue;
    }

    Color color = particula->color;
    color.a = (unsigned char)(255.0f *
                              Clamp(particula->vida / particula->vidaMaxima,
                                    0.0f, 1.0f));
    DrawSphere(particula->posicion, particula->radio, color);
  }
}

/* Suaviza interpolaciones para que las transiciones no arranquen bruscamente. */
static float suavizarCinematica(float progreso) {
  progreso = Clamp(progreso, 0.0f, 1.0f);
  return progreso * progreso * (3.0f - 2.0f * progreso);
}

/* Prepara audio, particulas y pose para la transformacion final de Maya. */
static void iniciarCinematicaVictoria(Juego *juego) {
  StopMusicStream(juego->musicaFondo);
  StopMusicStream(juego->musicaGameOver);
  StopMusicStream(juego->musicaVictoria);
  PlayMusicStream(juego->musicaVictoria);
  memset(juego->particulasPoder, 0, sizeof(juego->particulasPoder));
  juego->tiempoCinematicaVictoria = 0.0f;
  juego->temporizadorParticulasPoder = 0.0f;
  juego->sonidoCrackReproducido = false;
  juego->sonidoExplosionFinalReproducido = false;
  juego->sonidoGritoFinalReproducido = false;
  juego->expresionMascara = 6;
  if (juego->animacionWalk >= 0) {
    UpdateModelAnimation(
        juego->maya, juego->animacionesMaya[juego->animacionWalk], 0);
  }
  cambiarEstado(juego, CINEMATICA_VICTORIA);
  DisableCursor();
}

/* Emite una particula desde el frente de la mascara hacia Maya. */
static void emitirParticulaPoder(Juego *juego) {
  ParticulaPoder *particula = NULL;
  for (int i = 0; i < CANTIDAD_PARTICULAS_PODER; i++) {
    if (juego->particulasPoder[i].vida <= 0.0f) {
      particula = &juego->particulasPoder[i];
      break;
    }
  }
  if (particula == NULL) {
    return;
  }

  Vector3 centroMascara =
      calcularCentroMascara(juego, enemigo.pos_ene, calcularGiroMascara());
  Vector3 centroMaya =
      Vector3Add(jugador.pos_es, (Vector3){0.0f, juego->centroJugadorY, 0.0f});
  Vector3 direccion = Vector3Subtract(centroMaya, centroMascara);
  if (Vector3LengthSqr(direccion) < 0.0001f) {
    direccion = (Vector3){0.0f, 0.0f, 1.0f};
  } else {
    direccion = Vector3Normalize(direccion);
  }

  /* El eje lateral dispersa el abanico sin perder el rumbo hacia Maya. */
  Vector3 lateral =
      Vector3CrossProduct(direccion, (Vector3){0.0f, 1.0f, 0.0f});
  if (Vector3LengthSqr(lateral) < 0.0001f) {
    lateral = (Vector3){1.0f, 0.0f, 0.0f};
  } else {
    lateral = Vector3Normalize(lateral);
  }
  /* El azar distribuye el origen por la cara, en lugar de un solo punto. */
  float desplazamientoLateral = GetRandomValue(-100, 100) / 100.0f *
                                juego->anchoMascara * 0.22f;
  float desplazamientoVertical = GetRandomValue(-100, 100) / 100.0f *
                                 juego->altoMascara * 0.22f;
  particula->posicion =
      Vector3Add(centroMascara,
                 Vector3Add(Vector3Scale(lateral, desplazamientoLateral),
                            (Vector3){0.0f, desplazamientoVertical, 0.0f}));
  particula->posicion = Vector3Add(
      particula->posicion,
      Vector3Scale(direccion, juego->profundidadMascara * 0.5f));
  particula->posicionAnterior = particula->posicion;
  particula->velocidad =
      Vector3Add(Vector3Scale(direccion, GetRandomValue(30, 55) / 10.0f),
                 Vector3Add(Vector3Scale(lateral, GetRandomValue(-15, 15) / 10.0f),
                            (Vector3){0.0f, GetRandomValue(-10, 25) / 10.0f,
                                      0.0f}));
  particula->vida = GetRandomValue(10, 20) / 10.0f;
  particula->vidaMaxima = particula->vida;
  particula->radio = GetRandomValue(5, 11) / 100.0f;
  particula->color = GetRandomValue(0, 2) == 0
                         ? (Color){255, 125, 245, 255}
                         : (Color){180, 125, 255, 255};
}

/* Anima sonidos, energia y camara; al final habilita la pantalla de victoria. */
static void actualizarCinematicaVictoria(Juego *juego, float delta) {
  if (juego->animacionWalk >= 0) {
    UpdateModelAnimation(
        juego->maya, juego->animacionesMaya[juego->animacionWalk], 0);
  }
  juego->tiempoCinematicaVictoria =
      fminf(juego->tiempoCinematicaVictoria + delta,
            DURACION_CINEMATICA_VICTORIA);
  // El crujido marca el inicio del cambio y la explosion, su culminacion.
  if (!juego->sonidoCrackReproducido &&
      juego->tiempoCinematicaVictoria >= 2.4f) {
    if (juego->tieneSonidoCrack) {
      PlaySound(juego->sonidoCrack);
    }
    juego->sonidoCrackReproducido = true;
  }
  if (!juego->sonidoExplosionFinalReproducido &&
      juego->tiempoCinematicaVictoria >=
          DURACION_CINEMATICA_VICTORIA - 0.7f) {
    if (juego->tieneSonidoExplosion) {
      PlaySound(juego->sonidoExplosion);
    }
    juego->sonidoExplosionFinalReproducido = true;
  }
  if (!juego->sonidoGritoFinalReproducido &&
      juego->tiempoCinematicaVictoria >=
          DURACION_CINEMATICA_VICTORIA - DURACION_SONIDO_GRITO) {
    if (juego->tieneSonidoGrito) {
      PlaySound(juego->sonidoGrito);
    }
    juego->sonidoGritoFinalReproducido = true;
  }
  juego->temporizadorParticulasPoder += delta;
  while (juego->temporizadorParticulasPoder >=
         INTERVALO_PARTICULA_PODER) {
    juego->temporizadorParticulasPoder -= INTERVALO_PARTICULA_PODER;
    emitirParticulaPoder(juego);
  }

  Vector3 centroMaya =
      Vector3Add(jugador.pos_es, (Vector3){0.0f, juego->centroJugadorY, 0.0f});
  /* Atrae ligeramente cada particula a Maya para que la energia la alcance. */
  for (int i = 0; i < CANTIDAD_PARTICULAS_PODER; i++) {
    ParticulaPoder *particula = &juego->particulasPoder[i];
    if (particula->vida <= 0.0f) {
      continue;
    }

    particula->posicionAnterior = particula->posicion;
    particula->vida -= delta;
    if (particula->vida <= 0.0f) {
      particula->vida = 0.0f;
      continue;
    }
    Vector3 haciaMaya = Vector3Subtract(centroMaya, particula->posicion);
    if (Vector3LengthSqr(haciaMaya) > 0.0001f) {
      haciaMaya = Vector3Normalize(haciaMaya);
      particula->velocidad =
          Vector3Add(particula->velocidad,
                     Vector3Scale(haciaMaya, 5.0f * delta));
    }
    particula->velocidad =
        Vector3Scale(particula->velocidad, fmaxf(0.0f, 1.0f - delta * 0.35f));
    particula->posicion =
        Vector3Add(particula->posicion,
                   Vector3Scale(particula->velocidad, delta));
    if (Vector3Distance(particula->posicion, centroMaya) < 0.25f) {
      particula->vida = 0.0f;
    }
  }

  /* La camara empieza mostrando a los dos personajes y termina en Maya. */
  float progreso =
      juego->tiempoCinematicaVictoria / DURACION_CINEMATICA_VICTORIA;
  Vector3 centroMascara =
      calcularCentroMascara(juego, enemigo.pos_ene, calcularGiroMascara());
  Vector3 centro = Vector3Lerp(
      Vector3Scale(Vector3Add(centroMascara, centroMaya), 0.5f), centroMaya,
      suavizarCinematica(progreso));
  float angulo = 0.45f + progreso * 0.65f;
  float distancia = 10.0f - progreso * 2.0f;
  camara.position =
      Vector3Add(centro, (Vector3){sinf(angulo) * distancia, 4.0f,
                                   cosf(angulo) * distancia});
  camara.target = centro;
  camara.up = (Vector3){0.0f, 1.0f, 0.0f};
  camara.fovy = 42.0f;
  camara.projection = CAMERA_PERSPECTIVE;

  if (juego->tiempoCinematicaVictoria >= DURACION_CINEMATICA_VICTORIA) {
    cambiarEstado(juego, VICTORIA);
    EnableCursor();
  }
}

/* Dibuja el rastro luminoso de las particulas que absorbe Maya. */
static void dibujarParticulasPoder(const Juego *juego) {
  for (int i = 0; i < CANTIDAD_PARTICULAS_PODER; i++) {
    const ParticulaPoder *particula = &juego->particulasPoder[i];
    if (particula->vida <= 0.0f) {
      continue;
    }

    Color color = particula->color;
    color.a = (unsigned char)(
        255.0f * Clamp(particula->vida / particula->vidaMaxima, 0.0f, 1.0f));
    DrawLine3D(particula->posicionAnterior, particula->posicion, color);
    DrawSphere(particula->posicion, particula->radio, color);
  }
}

/* Aplica el golpe de Maya al jefe y a cualquier guardian que tenga cerca. */
static void atacarMascara(Juego *juego) {
  float giro = calcularGiroMascara();
  Vector3 centroJugador =
      Vector3Add(jugador.pos_es, (Vector3){0.0f, juego->centroJugadorY, 0.0f});
  Vector3 centroMascara =
      calcularCentroMascara(juego, enemigo.pos_ene, giro);
  if (Vector3Distance(centroJugador, centroMascara) <= RANGO_ATAQUE_MAYA) {
    enemigo.vida -= DANIO_ATAQUE_MAYA;
    juego->temporizadorReaccionMascara = 1.5f;
    if (enemigo.vida <= 0) {
      enemigo.vida = 0;
      iniciarCinematicaVictoria(juego);
    }
  }

  for (int i = 0; i < CANTIDAD_GUARDIANES; i++) {
    Guardian *guardian = &juego->guardianes[i];
    if (guardian->vida <= 0 || obtenerEstado(juego) != JUGANDO) {
      continue;
    }

    Vector3 distancia = Vector3Subtract(jugador.pos_es, guardian->posicion);
    distancia.y = 0.0f;
    if (Vector3Length(distancia) <= RANGO_ATAQUE_MAYA) {
      guardian->vida--;
    }
  }
}

/* Presenta un boton con estado visual distinto cuando el cursor lo enfoca. */
static void dibujarBoton(Rectangle rect, const char *texto) {
  bool hover = CheckCollisionPointRec(GetMousePosition(), rect);
  DrawRectangleRec(rect, hover ? (Color){80, 90, 110, 245}
                               : (Color){35, 40, 55, 235});
  DrawRectangleLinesEx(rect, 2.0f, LIGHTGRAY);
  int anchoTexto = MeasureText(texto, 24);
  DrawText(texto, (int)(rect.x + (rect.width - anchoTexto) * 0.5f),
           (int)(rect.y + (rect.height - 24) * 0.5f), 24, RAYWHITE);
}

/* Comparte geometria entre el dibujo y la deteccion de botones del menu. */
static Rectangle rectanguloBotonMenu(int indice) {
  float x = GetScreenWidth() * 0.08f;
  float y = GetScreenHeight() * 0.57f + indice * 82.0f;
  return (Rectangle){x, y, 350.0f, 60.0f};
}

static Rectangle rectanguloBotonCinematica(int indice) {
  float ancho = 150.0f;
  float alto = 44.0f;
  return (Rectangle){GetScreenWidth() - ancho - 24.0f,
                     24.0f + indice * (alto + 10.0f), ancho, alto};
}

static Rectangle rectanguloBotonFin(int indice, bool victoria) {
  int cantidad = victoria ? 2 : 3;
  float separacion = 14.0f;
  float alto = 58.0f;
  float anchoDisponible =
      (float)GetScreenWidth() - 40.0f - separacion * (cantidad - 1);
  float ancho = fminf(280.0f, anchoDisponible / cantidad);
  float inicioX =
      ((float)GetScreenWidth() - cantidad * ancho -
       (cantidad - 1) * separacion) *
      0.5f;
  float y = GetScreenHeight() * 0.72f;
  return (Rectangle){inicioX + indice * (ancho + separacion), y, ancho, alto};
}

/* Dibuja el fondo ilustrado del menu, titulo y opciones interactivas. */
static void dibujarMenu(Juego *juego) {
  (void)juego;
  int ancho = GetScreenWidth();
  int alto = GetScreenHeight();
  Vector2 centroMascara = {ancho * 0.73f, alto * 0.43f};
  float radio = alto * 0.31f;

  /* El degradado y los anillos hacen de fondo sin depender de una imagen. */
  DrawRectangleGradientV(0, 0, ancho, alto, (Color){8, 13, 24, 255},
                         (Color){42, 17, 26, 255});
  DrawCircleGradient(centroMascara, radio * 1.2f,
                     (Color){119, 26, 37, 100}, (Color){24, 13, 22, 0});
  DrawRingLinesEx(centroMascara, radio * 0.9f, radio * 0.915f, 0.0f, 360.0f,
                  96, 2.0f, (Color){174, 76, 63, 135});
  DrawRingLinesEx(centroMascara, radio * 1.04f, radio * 1.05f, 0.0f, 360.0f,
                  96, 1.0f, (Color){108, 91, 94, 90});
  DrawPoly(centroMascara, 5, radio * 0.58f, 18.0f,
           (Color){30, 29, 37, 255});
  DrawPolyLinesEx(centroMascara, 5, radio * 0.58f, 18.0f, 3.0f,
                  (Color){176, 77, 70, 220});
  DrawEllipse((int)(centroMascara.x - radio * 0.2f),
              (int)(centroMascara.y - radio * 0.03f), radio * 0.095f,
              radio * 0.055f, (Color){8, 8, 13, 255});
  DrawEllipse((int)(centroMascara.x + radio * 0.2f),
              (int)(centroMascara.y - radio * 0.03f), radio * 0.095f,
              radio * 0.055f, (Color){8, 8, 13, 255});
  DrawLineEx((Vector2){centroMascara.x - radio * 0.15f,
                       centroMascara.y + radio * 0.24f},
             (Vector2){centroMascara.x + radio * 0.15f,
                       centroMascara.y + radio * 0.24f},
             4.0f, (Color){184, 69, 64, 230});

  DrawText("MALDITA", (int)(ancho * 0.08f), (int)(alto * 0.21f), 28,
           (Color){204, 174, 164, 255});
  DrawText("MASCARA", (int)(ancho * 0.08f), (int)(alto * 0.26f), 58,
           RAYWHITE);
  DrawText("Una voluntad que no se deja dominar.", (int)(ancho * 0.08f),
           (int)(alto * 0.37f), 20, (Color){190, 185, 190, 255});
  dibujarBoton(rectanguloBotonMenu(0), "Jugar");
  dibujarBoton(rectanguloBotonMenu(1), "Salir");
  DrawText("ENTER: iniciar   ESC: salir", (int)(ancho * 0.08f),
           (int)(alto * 0.79f), 18, LIGHTGRAY);
}

/* Superpone controles de pausa sin alterar la escena 3D del juego. */
static void dibujarPausa(Juego *juego) {
  (void)juego;
  DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.72f));
  DrawText("PAUSA", 425, 300, 48, WHITE);
  dibujarBoton((Rectangle){300, 400, 400, 60}, "Continuar");
  dibujarBoton((Rectangle){300, 480, 400, 60}, "Volver al menu");
  DrawText("P: continuar   ESC: menu", 380, 570, 20, LIGHTGRAY);
}

/* Muestra el resultado, dialogo de derrota y opcion para volver a jugar. */
static void dibujarFinPartida(Juego *juego) {
  bool victoria = obtenerEstado(juego) == VICTORIA;
  float opacidad = !victoria && juego->explosionActiva ? 0.48f : 0.78f;
  DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                Fade(BLACK, opacidad));
  const char *titulo = victoria ? "¿VICTORIA?" : "GAME OVER";
  Color color = victoria ? GREEN : RED;
  DrawText(titulo, (GetScreenWidth() - MeasureText(titulo, 52)) / 2, 310, 52,
           color);
  if (!victoria) {
    const char *dialogo = "Maya: \"No quiero que me controles\"";
    DrawText(dialogo, (GetScreenWidth() - MeasureText(dialogo, 24)) / 2, 385,
             24, RAYWHITE);
  }
  dibujarBoton(rectanguloBotonFin(0, victoria), "Jugar de nuevo");
  if (!victoria) {
    dibujarBoton(rectanguloBotonFin(1, false), "Ver introducción");
  }
  dibujarBoton(rectanguloBotonFin(victoria ? 1 : 2, victoria),
               "Menú principal");
}

/* Renderiza el mundo 3D y la interfaz correspondiente al estado activo. */
static void dibujarJuego(Juego *juego) {
  Estado estado = obtenerEstado(juego);
  Vector3 posicionMaya = jugador.pos_es;
  float giroMaya = jugador.giro;
  Vector3 posicionMascara = enemigo.pos_ene;
  float giro = calcularGiroMascara();
  bool cinematicaVictoria =
      estado == CINEMATICA_VICTORIA || estado == VICTORIA;
  float progresoTransformacion =
      cinematicaVictoria
          ? Clamp(juego->tiempoCinematicaVictoria /
                      DURACION_CINEMATICA_VICTORIA,
                  0.0f, 1.0f)
          : 0.0f;
  /* La introduccion aporta poses propias; los demas estados usan el combate. */
  if (estado == CINEMATICA) {
    posicionMaya = juego->frameCinematica.posicionMaya;
    giroMaya = juego->frameCinematica.giroMaya;
    posicionMascara = juego->frameCinematica.posicionMascara;
    giro = juego->frameCinematica.giroMascara;
  }

  /* Primero se dibujan suelo y plaza para que los actores queden encima. */
  BeginMode3D(camara);
  if (juego->tieneTexturaCesped) {
    DrawModel(juego->sueloCesped,
              (Vector3){0.0f, ALTURA_PLAZA - 0.01f, 0.0f}, 1.0f, WHITE);
  } else {
    DrawPlane((Vector3){0.0f, ALTURA_PLAZA - 0.01f, 0.0f},
              (Vector2){TAMANO_MAPA, TAMANO_MAPA}, GREEN);
  }
  if (juego->tieneEscenario) {
    DrawModelEx(juego->escenario, Vector3Zero(), (Vector3){0, 1, 0}, 0.0f,
                (Vector3){juego->escalaEscenario, juego->escalaEscenario,
                          juego->escalaEscenario},
                (Color){165, 165, 165, 255});
  }
  if (estado == CINEMATICA || estado == JUGANDO || estado == PAUSA) {
    for (int i = 0; i < CANTIDAD_GUARDIANES; i++) {
      if (juego->guardianes[i].vida <= 0) {
        continue;
      }
      Vector3 inicio =
          Vector3Add(juego->guardianes[i].posicion,
                     (Vector3){0.0f, RADIO_GUARDIAN, 0.0f});
      Vector3 fin =
          Vector3Add(juego->guardianes[i].posicion,
                     (Vector3){0.0f, ALTURA_GUARDIAN - RADIO_GUARDIAN, 0.0f});
      Color color = i == 0 ? (Color){165, 55, 55, 255}
                           : (Color){65, 95, 155, 255};
      DrawCapsule(inicio, fin, RADIO_GUARDIAN, 16, 8, color);
    }
  }
  /* Maya se encoge mientras la mascara sustituta crece sobre su posicion. */
  if (estado != GAME_OVER) {
    float encogimiento =
        cinematicaVictoria
            ? suavizarCinematica((progresoTransformacion - 0.24f) / 0.76f)
            : 0.0f;
    float escalaMaya = 1.0f - encogimiento;
    if (escalaMaya > 0.015f) {
      Color tinteMaya = {
          (unsigned char)(255.0f - progresoTransformacion * 60.0f),
          (unsigned char)(255.0f - progresoTransformacion * 100.0f), 255, 255};
      DrawModelEx(juego->maya, posicionMaya, (Vector3){0, 1, 0}, giroMaya,
                  Vector3Scale(jugador.tam, escalaMaya), tinteMaya);
    }
    if (!cinematicaVictoria || progresoTransformacion < 0.42f) {
      dibujarEspada(juego, posicionMaya, giroMaya, escalaMaya);
    }
  } else {
    BeginBlendMode(BLEND_ADDITIVE);
    dibujarExplosion(juego);
    EndBlendMode();
  }
  /* La mascara original se encoge hasta desaparecer al culminar la transferencia. */
  float desaparicionMascara =
      cinematicaVictoria
          ? suavizarCinematica((progresoTransformacion - 0.84f) / 0.16f)
          : 0.0f;
  float escalaMascaraOriginal = 1.0f - desaparicionMascara;
  if (escalaMascaraOriginal > 0.01f) {
    Vector3 escalaOriginal =
        Vector3Scale(enemigo.tam, escalaMascaraOriginal);
    Vector3 centroOriginal =
        calcularCentroMascara(juego, posicionMascara, giro);
    Vector3 offsetCentro = transformarPuntoMascaraEscala(
        juego->centroMascaraLocal, Vector3Zero(), giro, escalaOriginal);
    Vector3 posicionOriginal = Vector3Subtract(centroOriginal, offsetCentro);
    dibujarModeloMascara(juego, posicionOriginal, giro, escalaOriginal);
  }
  if (cinematicaVictoria) {
    float crecimiento =
        suavizarCinematica((progresoTransformacion - 0.08f) / 0.92f);
    if (crecimiento > 0.08f) {
      Vector3 escalaFinal =
          Vector3Scale(enemigo.tam, juego->alturaMaya / juego->altoMascara);
      Vector3 escalaTransformada = Vector3Scale(escalaFinal, crecimiento);
      float minMascaraY =
          juego->centroMascaraLocal.y -
          juego->altoMascara / (2.0f * enemigo.tam.y);
      Vector3 posicionTransformada = posicionMaya;
      posicionTransformada.y -= minMascaraY * escalaTransformada.y;
      dibujarModeloMascara(juego, posicionTransformada, giroMaya,
                           escalaTransformada);
    }
  }
  /* La mezcla aditiva ilumina los rastros de energia en la escena final. */
  if (estado == CINEMATICA_VICTORIA) {
    BeginBlendMode(BLEND_ADDITIVE);
    dibujarParticulasPoder(juego);
    EndBlendMode();
  }
  for (int i = 0; i < MAX_PROYECTILES; i++) {
    if (juego->proyectiles[i].estado &&
        (estado == JUGANDO || estado == PAUSA)) {
      DrawSphere(juego->proyectiles[i].pos_pro, 0.25f, RED);
    }
  }
  EndMode3D();

  /* La interfaz se pinta despues del mundo 3D para permanecer legible. */
  if (estado == MENU) {
    dibujarMenu(juego);
  } else if (estado == CINEMATICA) {
    DrawRectangle(0, GetScreenHeight() - 70, GetScreenWidth(), 70,
                  Fade(BLACK, 0.65f));
    DrawText(juego->frameCinematica.narracion, 40,
             GetScreenHeight() - 48, 28, WHITE);
    if (juego->cinematicaPausada) {
      DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                    Fade(BLACK, 0.48f));
      const char *titulo = "CINEMÁTICA PAUSADA";
      DrawText(titulo, (GetScreenWidth() - MeasureText(titulo, 42)) / 2,
               GetScreenHeight() / 2 - 30, 42, WHITE);
    }
    dibujarBoton(rectanguloBotonCinematica(0),
                 juego->cinematicaPausada ? "Continuar" : "Pausar");
    dibujarBoton(rectanguloBotonCinematica(1), "Omitir");
  } else if (estado == CINEMATICA_VICTORIA) {
    DrawRectangle(0, GetScreenHeight() - 82, GetScreenWidth(), 82,
                  Fade(BLACK, 0.68f));
    const char *narracion =
        juego->tiempoCinematicaVictoria < 3.0f
            ? "La mascara libera su poder sobre Maya."
            : juego->tiempoCinematicaVictoria < 7.0f
                  ? "Su cuerpo comienza a ceder ante la maldicion."
                  : "La mascara ya tiene un nuevo rostro.";
    DrawText(narracion, 40, GetScreenHeight() - 52, 26, WHITE);
  } else if (estado == JUGANDO || estado == PAUSA) {
    DrawRectangle(1, 1, 120, 20, GRAY);
    DrawRectangle(1, 1, (jugador.vida * 120) / 100, 20, RED);
    DrawText(TextFormat("%d", jugador.vida), 1, 1, 15, BLACK);
    DrawRectangle(1, 27, 120, 14, DARKGRAY);
    DrawRectangle(1, 27, (enemigo.vida * 120) / 1000, 14, PURPLE);
    DrawText(TextFormat("Mascara: %d", enemigo.vida), 130, 25, 16, WHITE);
    DrawText(TextFormat("Expresion: %s", ExpresionNombre(juego->expresionMascara)),
             12, 47, 16, WHITE);
    DrawText("Click derecho/K: atacar   O: proyeccion   P: pausa", 12,
             GetScreenHeight() - 28, 18, WHITE);
    if (estado == PAUSA) {
      dibujarPausa(juego);
    }
  } else if (estado == VICTORIA || estado == GAME_OVER) {
    dibujarFinPartida(juego);
  }
}

/* Libera los recursos cargados antes de cerrar las ventanas y el audio. */
static void descargarJuego(Juego *juego) {
  /* Detiene sonidos activos antes de liberar sus buffers de audio. */
  if (juego->tieneSonidoCrack) {
    StopSound(juego->sonidoCrack);
    UnloadSound(juego->sonidoCrack);
  }
  if (juego->tieneSonidoExplosion) {
    StopSound(juego->sonidoExplosion);
    UnloadSound(juego->sonidoExplosion);
  }
  if (juego->tieneSonidoGrito) {
    StopSound(juego->sonidoGrito);
    UnloadSound(juego->sonidoGrito);
  }
  /* Cada recurso opcional se libera solo si se cargo con exito. */
  UnloadMusicStream(juego->musicaMenu);
  UnloadMusicStream(juego->musicaFondo);
  UnloadMusicStream(juego->musicaGameOver);
  UnloadMusicStream(juego->musicaVictoria);
  ExpresionesLiberar(&juego->expresionesMascara);
  UnloadModel(juego->mascara);
  UnloadModel(juego->reversoMascara);
  if (juego->tieneTexturaCesped) {
    UnloadModel(juego->sueloCesped);
    UnloadTexture(juego->texturaCesped);
  }
  if (juego->tieneEscenario) {
    UnloadModel(juego->escenario);
  }
  if (juego->tieneEspada) {
    UnloadModel(juego->espada);
  }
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

/* Reinicia posiciones, vida, camara y musica entre partidas. */
void Reseteo(Jugador *jug, Enemigo *ene, int maxHp, Music *mus_fond,
             Music *mus_over) {
  /* Reinicia los datos mutables sin cambiar las escalas ni el equipo. */
  jug->vida = maxHp;
  jug->pos_es =
      (Vector3){0.5f, 1.5f, CENTRO_PLAZA_Z + 5.0f};
  jug->ult_pos = (Vector3){0.0f, 0.0f, -1.0f};
  jug->velocidadVertical = 0.0f;
  jug->enSuelo = false;
  jug->giro = 0.0f;

  ene->vida = 1000;

  cameraYaw = 0.0f;
  cameraPitch = 0.3f;

  /* La derrota deja de sonar y vuelve a arrancar la pista de combate. */
  StopMusicStream(*mus_over);
  PlayMusicStream(*mus_fond);
  DisableCursor(); // deshabilitar el cursor
}

/* Lee WASD, mueve a Maya relativa a la camara y suaviza su orientacion. */
bool movJugador(Jugador *jug) {
  float delta = GetFrameTime();

  // Convierte el movimiento local en direcciones horizontales de la camara.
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

  // Normalizar evita que mover en diagonal aumente la velocidad.
  if (Vector3Length(mov) > 0) {
    mov = Vector3Normalize(mov);
    jug->pos_es = Vector3Add(jug->pos_es, Vector3Scale(mov, jug->vel * delta));

    // Se actualiza a donde se ve solo cuando nos movemos
    jug->ult_pos = mov;
    float giroObjetivo = atan2f(jug->ult_pos.x, jug->ult_pos.z) * RAD2DEG;

    /* El giro interpola de forma suave hacia la direccion de desplazamiento. */
    float velGiro = 10.0f;
    float factor = Clamp(velGiro * delta, 0.0f, 1.0f);

    jug->giro = Rotacion(jug->giro, giroObjetivo, factor);
    return true;
  }
  return false;
}

/* Sigue a Maya desde atras y conmuta entre proyeccion perspectiva y ortografica. */
void Cam(Jugador *jug, bool ortografica) {
  // El mouse controla yaw y pitch; el objetivo se mantiene a la altura de Maya.
  Vector2 mouseDelta = GetMouseDelta();
  cameraYaw -= mouseDelta.x * sensibilidad;
  cameraPitch += mouseDelta.y * sensibilidad;

  /* Coordenadas esfericas convierten angulos y distancia en desplazamiento. */
  Vector3 offset = {sinf(cameraYaw) * cosf(cameraPitch) * cameraDistance,
                    sinf(cameraPitch) * cameraDistance,
                    cosf(cameraYaw) * cosf(cameraPitch) * cameraDistance};

  Vector3 objetivo =
      Vector3Add(jug->pos_es, (Vector3){0.0f, jug->tam.y, 0.0f});
  camara.position = Vector3Add(objetivo, offset);
  camara.target = objetivo;
  camara.up = (Vector3){0, 1, 0};
  camara.fovy = ortografica ? 20.0f : 45.0f;
  camara.projection =
      ortografica ? CAMERA_ORTHOGRAPHIC : CAMERA_PERSPECTIVE;

  /* Evita que la vista atraviese el piso o se invierta verticalmente. */
  cameraPitch = Clamp(cameraPitch, 0.0f, 0.95f);
}

/* Interpola por el camino angular mas corto entre dos rotaciones. */
float Rotacion(float actual, float objetivo, float factor) {
  float diferencia = fmodf(objetivo - actual, 360.0f);
  if (diferencia > 180.0f)
    diferencia -= 360.0f;
  if (diferencia < -180.0f)
    diferencia += 360.0f;
  return actual + diferencia * factor;
}