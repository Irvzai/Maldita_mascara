#include <stdio.h>
#include <raylib.h>
#include <raymath.h>

static Vector3 pos_es = {0.5f, 0.5f, 0.5f};
static Vector3 pos_cu = {0.9f, 0.5f, 0.5f};
static float vel = 5.0f;
static Camera3D camara = {0};
float cameraYaw = 0.0f;
float cameraPitch = 0.3f;
float sensibilidad = 0.003f;
float cameraDistance = 10.0f;

void entradas()
{
    float delta = GetFrameTime();
    if(IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) {pos_es.x -= vel * delta; pos_cu.x -= vel * delta;}
    if(IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) {pos_es.x += vel * delta;pos_cu.x += vel * delta;}
    if(IsKeyDown(KEY_UP) || IsKeyDown(KEY_W)) {pos_es.z += vel * delta; pos_cu.z += vel * delta;}
    if(IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S)) {pos_es.z -= vel * delta; pos_cu.z -= vel * delta;}
}

void cam()
{
    camara.position = (Vector3){ pos_es.x + 0.1f, pos_es.y + 0.2f, pos_es.z + 0.1f };
    camara.target = pos_es;
    camara.up = (Vector3){0, 1, 0};

    camara.fovy = 45.0f;
    camara.projection = CAMERA_PERSPECTIVE;
}

void movCam()
{   
    
    Vector2 mouseDelta = GetMouseDelta();
    cameraYaw -= mouseDelta.x * sensibilidad;
    cameraPitch += mouseDelta.y * sensibilidad;

    cameraPitch = Clamp(cameraPitch, 0.0f, 1.2f);
    
    Vector3 offset = {
        sinf(cameraYaw) * cosf(cameraPitch) * cameraDistance,
        sinf(cameraPitch) * cameraDistance,
        cosf(cameraYaw) * cosf(cameraPitch) * cameraDistance
    };
    
    camara.target = pos_es;
    camara.position = Vector3Add(pos_es,offset);
    

    //dejo camaras comentadas porque la tengo que realizar yo :c
    //UpdateCameraPro(&camara,(Vector3){0,0,0},(Vector3){-mouseDelta.x * 0.1f, -mouseDelta.y * 0.1f},GetMouseWheelMove());
    //UpdateCamera(&camara,CAMERA_THIRD_PERSON);
}

int main(int argc, char const *argv[])
{
    InitWindow(700, 600, "maldita mascara");
    SetTargetFPS(60);
    Model modelo =LoadModel("rostro.obj");

    cam();
    DisableCursor();
    
    while (!WindowShouldClose())
    {
        if(IsKeyPressed(KEY_Q))break;
        entradas();
        movCam();
        
        BeginDrawing();
        ClearBackground(WHITE);
        BeginMode3D(camara);
        
        DrawPlane((Vector3){0,0,0},(Vector2){1200,12},RED);
        DrawSphere(pos_es, 0.4f, GREEN);
        DrawCube(pos_cu, 0.2f, 0.2f, 0.2f, BLUE);
        DrawModel(modelo,(Vector3){0.0f, 0.0f, 0.0f}, 0.6f, BLACK);
        EndMode3D();
        EndDrawing();
    }
    
    UnloadModel(modelo);
    CloseWindow();
    return 0;
}
