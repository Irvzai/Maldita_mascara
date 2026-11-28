#include <raylib.h>
#include <raymath.h>
#define RAYGUI_IMPLEMENTATION
#include <raygui.h>
#define RLIGHTS_IMPLEMENTATION
#include "rlights.h"

//variables globales
static Camera3D camara = {0};
float cameraYaw = 0.0f;
float cameraPitch = 0.3f;
float sensibilidad = 0.003f;
float cameraDistance = 10.0f;

//Structs

//Datos del jugador
typedef struct Jugador
{
    Vector3 pos_es;
    Vector3 ult_pos;
    Vector3 tam;
    float vel;
    int vida;
    float giro;
}Jugador;

//Datos de los enemido
typedef struct Enemigo
{
    Vector3 pos_ene;
    Vector3 tam;
    float vel;
    int vida;
}Enemigo;

//Datos de los proyectiles
typedef struct Proyectil
{
    Vector3 pos_pro;
    Vector3 dir;
    bool estado;
}Proyectil;

//Estados del juego
typedef enum {
    MENU,
    JUGANDO,
    GAME_OVER
}Estado;

//Inicializacion del jugador
Jugador jugador = {
    .pos_es = {0.5f, 1.5f, 0.5f},
    .ult_pos = {0.0f, 0.0f, -1.0f},
    .tam = {1.5f, 1.5f, 1.5f},
    .vel = 8.0f,
    .vida = 100,
    .giro = 0.0f
};

//Inicializacion de la cara
Enemigo enemigo ={
    .pos_ene = {0.0f, 2.0f, 0.0f},
    .tam = {3.0f, 3.0f, 3.0f},
    .vida = 1000
};

void Reseteo(Jugador *jug, Enemigo *ene, int maxHp, Music *mus_fond, Music *mus_over);
void movJugador(Jugador *jug);
void Cam(Jugador *jug);
float Rotacion(float actual, float objetivo, float factor);
void luz();


//Funcion principal 
int main(int argc, char const *argv[])
{
    InitWindow(1000, 900, "maldita mascara");
    SetTargetFPS(120);
    Model modelo =LoadModel("rostro.obj");
    Model maya = LoadModel("maya.glb");
    Image imagen = LoadImage("images.jpg");
    
    InitAudioDevice();
    Music mus_fond = LoadMusicStream("Fondo.mp3");

    Music mus_over = LoadMusicStream("perder.mp3");

    Music final = LoadMusicStream("final.mp3");

    Music menu = LoadMusicStream("fondo_menu.mp3");

    PlayMusicStream(mus_fond);
    bool pausado = false;

    BoundingBox cajaModelo = GetModelBoundingBox(modelo);
        cajaModelo.min = Vector3Add(cajaModelo.min, enemigo.pos_ene);
        cajaModelo.max = Vector3Add(cajaModelo.max, enemigo.pos_ene);

    Estado estadoActual = JUGANDO;    

    DisableCursor();

    // 1. Cargar shader de iluminación (GLSL 330 para PC)
    Shader shader = LoadShader("lighting.vs", "lighting.fs");
    shader.locs[SHADER_LOC_VECTOR_VIEW] = GetShaderLocation(shader, "viewPos");

    // Luz ambiental tenue para que las sombras no queden totalmente negras
    int ambientLoc = GetShaderLocation(shader, "ambient");
    float ambientColor[4] = { 0.2f, 0.2f, 0.2f, 1.0f };
    SetShaderValue(shader, ambientLoc, ambientColor, SHADER_UNIFORM_VEC4);

    // 2. Asignar el shader a TODOS los materiales de tus modelos
    for (int i = 0; i < modelo.materialCount; i++) {
        modelo.materials[i].shader = shader;
    }
    for (int i = 0; i < maya.materialCount; i++) {
        maya.materials[i].shader = shader;
    }

    // 3. Crear una luz (puede ser LIGHT_DIRECTIONAL como el sol, o LIGHT_POINT como una lámpara)
    Light luz = CreateLight(LIGHT_POINT, (Vector3){ 0.0f, 10.0f, 5.0f }, Vector3Zero(), WHITE, shader);

    
    while (!WindowShouldClose())
    {
        float cameraPos[3] = { camara.position.x, camara.position.y, camara.position.z };
        SetShaderValue(shader, shader.locs[SHADER_LOC_VECTOR_VIEW], cameraPos, SHADER_UNIFORM_VEC3);

        // Si quieres que la luz siga al jugador (como una antorcha), actualiza su posición:
        // luz.position = (Vector3){ jugador.pos_es.x, jugador.pos_es.y + 4.0f, jugador.pos_es.z };
        UpdateLightValues(shader, luz);

        BeginDrawing();
        ClearBackground(BLACK);

        //prueba
        Vector3 dir = Vector3Subtract(jugador.pos_es, enemigo.pos_ene);
        dir.y = 0.0f;
        float giro = 0.0f;

        if(Vector3LengthSqr(dir) > 0.0001f)
        {
            dir = Vector3Normalize(dir);
            giro = atan2f(dir.x, dir.z) * RAD2DEG;
        }

        //Escena 3D
        BeginMode3D(camara);
            DrawPlane((Vector3){0,0,0},(Vector2){1200,1200},RED);
            DrawModelEx(maya, jugador.pos_es, (Vector3){0, 1, 0}, jugador.giro, jugador.tam ,WHITE);
            DrawModelEx(modelo, enemigo.pos_ene, (Vector3){0, 1, 0}, giro, enemigo.tam, YELLOW);
        EndMode3D();

        //actualizar segun el estado
        if (estadoActual == JUGANDO)
        {
            DrawRectangle(1, 1, 120, 20, GRAY);
            DrawRectangle(1, 1, (jugador.vida * 120) / 100, 20, RED);
            DrawText(TextFormat("%d",jugador.vida),1,1,15,BLACK);

            if(pausado)
            {
                DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.75f));
                DrawText("PAUSA", 430, 420, 40, WHITE);
            }

            UpdateMusicStream(mus_fond);

            if (IsKeyPressed(KEY_P)) {
                pausado = !pausado;
                if (pausado) PauseMusicStream(mus_fond);
                else ResumeMusicStream(mus_fond);
            }

            if (!pausado) {
                movJugador(&jugador);
                Cam(&jugador);

                // Daño por colisión
                bool colision = CheckCollisionBoxSphere(cajaModelo, jugador.pos_es, 0.4f);
                if (colision) {
                    jugador.vida--;
                    if (jugador.vida <= 0) {
                        jugador.vida = 0;
                        estadoActual = GAME_OVER;
                        EnableCursor(); // Liberar mouse para hacer clic en raygui
                        StopMusicStream(mus_fond);
                        PlayMusicStream(mus_over);
                    }
                }
            }
        }
        else if (estadoActual == GAME_OVER)
        {
            UpdateMusicStream(mus_over);

            DrawRectangle(0,0,GetScreenWidth(),GetScreenHeight(),Fade(BLACK, 0.75f));
            DrawText("GAME OVER", 350, 320, 50, RED);

            //Boton usando raygui
            if(GuiButton((Rectangle){400, 420,200,50}, "REINTENTAR") || IsKeyPressed(KEY_P))
            {
                Reseteo(&jugador, &enemigo, 100, &mus_fond, &mus_over);
                estadoActual = JUGANDO;

            }
        }

        EndDrawing();
    }   

    UnloadMusicStream(menu);
    UnloadMusicStream(mus_fond);
    UnloadMusicStream(mus_over);
    UnloadMusicStream(final);
    CloseAudioDevice();
    UnloadImage(imagen);
    UnloadModel(modelo);
    CloseWindow();
    return 0;
}

void Reseteo(Jugador *jug, Enemigo *ene, int maxHp, Music *mus_fond, Music *mus_over)
{
    jug->vida = maxHp;
    jug->pos_es = (Vector3){0.5f, 1.5f, 10.0f}; //Lejos de la mascara mala malosa
    jug->ult_pos = (Vector3){0.0f, 0.0f, -1.0f};
    jug->giro = 0.0f;

    ene->vida = 1000;

    cameraYaw = 0.0f;
    cameraPitch = 0.3f;

    StopMusicStream(*mus_over);
    PlayMusicStream(*mus_fond);
    DisableCursor(); // deshabilitar el cursor
}

//Movimiento del jugador con WASD 
void movJugador(Jugador *jug)
{
    float delta = GetFrameTime();

    //Vector delante camara
    Vector3 frente = Vector3Subtract(camara.target, camara.position);
    frente.y = 0.0f; //pa que no se incline el jugador
    frente = Vector3Normalize(frente);

    //Vector hacia la derecha
    Vector3 derecha = Vector3CrossProduct(frente,(Vector3){0.0f, 1.0f, 0.0f});
    derecha = Vector3Normalize(derecha);

    Vector3 mov = {0.0f, 0.0f, 0.0f};
    if(IsKeyDown(KEY_W)) {mov = Vector3Add(mov, frente);} //Adelante
    if(IsKeyDown(KEY_S)) {mov = Vector3Subtract(mov, frente);} //Atras
    if(IsKeyDown(KEY_A)) {mov = Vector3Subtract(mov, derecha);} //Izquierda
    if(IsKeyDown(KEY_D)) {mov = Vector3Add(mov, derecha);} //Derecha

    //Normalizar para que no vaya rapido (tranquilo viejo)
    if(Vector3Length(mov) > 0){
        mov = Vector3Normalize(mov);
        jug->pos_es = Vector3Add(jug->pos_es, Vector3Scale(mov, jug->vel * delta));

        //Se actualiza a donde se ve solo cuando nos movemos
        jug->ult_pos = mov;
        float giroObjetivo = atan2f(jug->ult_pos.x, jug->ult_pos.z) * RAD2DEG;

        float velGiro = 10.0f;
        float factor = Clamp(velGiro * delta, 0.0f, 1.0f);

        jug->giro = Rotacion(jug->giro, giroObjetivo, factor);
    }
}

//Spawneo de la camara
//Seguimiento de la camara a el jugador, movimiento usando el mouse 
void Cam(Jugador *jug)
{   
     //deteccion de valores del mouse
    Vector2 mouseDelta = GetMouseDelta();
    cameraYaw -= mouseDelta.x * sensibilidad;
    cameraPitch += mouseDelta.y * sensibilidad;

    Vector3 offset = {
        sinf(cameraYaw) * cosf(cameraPitch) * cameraDistance,
        sinf(cameraPitch) * cameraDistance,
        cosf(cameraYaw) * cosf(cameraPitch) * cameraDistance
    };

    camara.position = Vector3Add(jug->pos_es,offset);
    camara.target = jug->pos_es;
    camara.up = (Vector3){0, 1, 0};
    camara.fovy = 45.0f;
    camara.projection = CAMERA_PERSPECTIVE;

    cameraPitch = Clamp(cameraPitch, 0.0f, 1.2f);
    
}

float Rotacion(float actual, float objetivo, float factor)
{
    float diferencia = fmodf(objetivo - actual, 360.0f);
    if (diferencia > 180.0f) diferencia -= 360.0f;
    if (diferencia < -180.0f) diferencia += 360.0f;
    return actual + diferencia * factor;
}