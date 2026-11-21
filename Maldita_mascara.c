#include <stdio.h>
#include <raylib.h>

static Vector3 pos_es = {0.4f, 0.4f, 0.4f};
static float vel = 5.0f;
static Camera3D camara = {0};

void entradas()
{
    float delta = GetFrameTime();
    if(IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) pos_es.x += vel * delta;
    if(IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) pos_es.x -= vel * delta;
    if(IsKeyDown(KEY_UP) || IsKeyDown(KEY_W)) pos_es.z += vel * delta;
    if(IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S)) pos_es.z -= vel * delta;
}

void cam()
{
    camara.position = (Vector3){ 0.0f, 0.0f, 6.0f };
    camara.target = pos_es;
    camara.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    camara.fovy = 45.0f;
    camara.projection = CAMERA_PERSPECTIVE;
}

void movCam()
{
    Vector2 mouseDelta = GetMouseDelta();
    
    
    //camara.target = pos_es;
    //UpdateCameraPro(&camara,(Vector3){0,0,0},(Vector3){-mouseDelta.x * 0.1f, -mouseDelta.y * 0.1f},GetMouseWheelMove());
    UpdateCamera(&camara,CAMERA_THIRD_PERSON);
}

int main(int argc, char const *argv[])
{
    InitWindow(700, 600, "maldita mascara");
    SetTargetFPS(60);
    Model modelo =LoadModel("rostro.obj");

    cam();
    DisableCursor();

    
    //IsModelReady(modelo);
    
    while (!WindowShouldClose())
    {
        if(IsKeyPressed(KEY_Q))break;
        
        movCam();
        
        BeginDrawing();
        ClearBackground(WHITE);
        BeginMode3D(camara);
        entradas();
        DrawSphere(pos_es, 0.4f, GREEN);
        DrawModel(modelo,(Vector3){0, 0, 0}, 0.6f, BLACK);
        EndMode3D();
        EndDrawing();
    }
    
    UnloadModel(modelo);
    CloseWindow();
    return 0;
}
