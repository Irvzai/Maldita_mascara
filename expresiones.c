#include "expresiones.h"

#include <float.h>
#include <math.h>
#include <raymath.h>
#include <rlgl.h>
#include <stdlib.h>
#include <string.h>

typedef struct PuntoControl {
  float x;
  float y;
  float dx;
  float dy;
  float dz;
} PuntoControl;

// El OBJ actual no conserva los indices del grafo legado; se deforman zonas equivalentes.
static const PuntoControl expresionFeliz[] = {
    {-0.32f, -0.55f, -0.3f, 1.0f, 0.0f},
    {0.32f, -0.55f, 0.3f, 1.0f, 0.0f},
    {-0.45f, -0.12f, 0.0f, 0.5f, 0.0f},
    {0.45f, -0.12f, 0.0f, 0.5f, 0.0f},
    {-0.28f, -0.35f, 0.0f, 0.6f, 0.0f},
    {0.28f, -0.35f, 0.0f, 0.6f, 0.0f},
    {-0.22f, 0.34f, 0.0f, 0.2f, 0.0f},
    {0.22f, 0.34f, 0.0f, 0.2f, 0.0f},
};

static const PuntoControl expresionEnojada[] = {
    {-0.12f, 0.40f, 0.5f, -1.0f, 0.5f},
    {0.12f, 0.40f, -0.5f, -1.0f, 0.5f},
    {-0.38f, 0.43f, 0.0f, 0.4f, 0.0f},
    {0.38f, 0.43f, 0.0f, 0.4f, 0.0f},
    {-0.28f, -0.52f, 0.0f, -0.3f, 0.0f},
    {0.28f, -0.52f, 0.0f, -0.3f, 0.0f},
};

static const PuntoControl expresionTriste[] = {
    {-0.32f, -0.55f, 0.0f, -1.0f, 0.0f},
    {0.32f, -0.55f, 0.0f, -1.0f, 0.0f},
    {0.0f, -0.62f, 0.0f, 0.35f, 0.0f},
    {-0.42f, -0.12f, 0.0f, -1.0f, 0.0f},
    {0.42f, -0.12f, 0.0f, -1.0f, 0.0f},
    {-0.12f, 0.40f, 0.0f, 1.0f, 0.0f},
    {0.12f, 0.40f, 0.0f, 1.0f, 0.0f},
};

static const PuntoControl expresionLocura[] = {
    {-0.24f, 0.40f, 0.0f, 1.6f, 0.0f},
    {0.24f, 0.40f, 0.0f, -0.8f, 0.4f},
    {-0.34f, -0.55f, -0.6f, 1.4f, 0.0f},
    {0.34f, -0.55f, 0.6f, 1.4f, 0.0f},
    {-0.42f, -0.12f, 0.0f, 0.8f, 0.0f},
    {0.42f, -0.12f, 0.0f, -0.5f, 0.0f},
    {-0.28f, -0.34f, -0.3f, 0.8f, 0.4f},
    {0.28f, -0.34f, 0.3f, 0.8f, 0.4f},
};

static const PuntoControl expresionMalicia[] = {
    {-0.32f, -0.55f, 0.0f, 0.3f, 0.0f},
    {0.32f, -0.55f, 0.4f, 1.2f, 0.0f},
    {-0.12f, 0.40f, 0.0f, 0.8f, 0.0f},
    {0.12f, 0.40f, 0.0f, -1.0f, 0.4f},
    {-0.42f, -0.12f, 0.0f, 0.8f, 0.3f},
    {0.42f, -0.12f, 0.0f, 0.8f, 0.3f},
};

static const char *nombresExpresiones[] = {
    "", "SERIO", "FELIZ", "ENOJADO", "TRISTE", "LOCURA", "MALICIA"};

static const PuntoControl *obtenerControles(int expresion, int *cantidad) {
  switch (expresion) {
  case 2:
    *cantidad = (int)(sizeof(expresionFeliz) / sizeof(expresionFeliz[0]));
    return expresionFeliz;
  case 3:
    *cantidad = (int)(sizeof(expresionEnojada) / sizeof(expresionEnojada[0]));
    return expresionEnojada;
  case 4:
    *cantidad = (int)(sizeof(expresionTriste) / sizeof(expresionTriste[0]));
    return expresionTriste;
  case 5:
    *cantidad = (int)(sizeof(expresionLocura) / sizeof(expresionLocura[0]));
    return expresionLocura;
  case 6:
    *cantidad = (int)(sizeof(expresionMalicia) / sizeof(expresionMalicia[0]));
    return expresionMalicia;
  default:
    *cantidad = 0;
    return NULL;
  }
}

static void calcularNormales(Mesh malla, const float *normalesBase) {
  if (malla.normals == NULL) {
    return;
  }

  memset(malla.normals, 0,
         (size_t)malla.vertexCount * 3 * sizeof(*malla.normals));
  int cantidadIndices = malla.triangleCount * 3;
  for (int i = 0; i + 2 < cantidadIndices; i += 3) {
    int indice0 = malla.indices != NULL ? malla.indices[i] : i;
    int indice1 = malla.indices != NULL ? malla.indices[i + 1] : i + 1;
    int indice2 = malla.indices != NULL ? malla.indices[i + 2] : i + 2;
    if (indice0 >= malla.vertexCount || indice1 >= malla.vertexCount ||
        indice2 >= malla.vertexCount) {
      continue;
    }

    Vector3 a = {malla.vertices[indice0 * 3],
                 malla.vertices[indice0 * 3 + 1],
                 malla.vertices[indice0 * 3 + 2]};
    Vector3 b = {malla.vertices[indice1 * 3],
                 malla.vertices[indice1 * 3 + 1],
                 malla.vertices[indice1 * 3 + 2]};
    Vector3 c = {malla.vertices[indice2 * 3],
                 malla.vertices[indice2 * 3 + 1],
                 malla.vertices[indice2 * 3 + 2]};
    Vector3 normal = Vector3CrossProduct(Vector3Subtract(b, a),
                                         Vector3Subtract(c, a));
    for (int j = 0; j < 3; j++) {
      int indice = j == 0 ? indice0 : (j == 1 ? indice1 : indice2);
      malla.normals[indice * 3] += normal.x;
      malla.normals[indice * 3 + 1] += normal.y;
      malla.normals[indice * 3 + 2] += normal.z;
    }
  }

  for (int i = 0; i < malla.vertexCount; i++) {
    Vector3 normal = {malla.normals[i * 3], malla.normals[i * 3 + 1],
                      malla.normals[i * 3 + 2]};
    if (Vector3LengthSqr(normal) > 0.000001f) {
      normal = Vector3Normalize(normal);
    } else if (normalesBase != NULL) {
      normal = (Vector3){normalesBase[i * 3], normalesBase[i * 3 + 1],
                         normalesBase[i * 3 + 2]};
    } else {
      normal = (Vector3){0.0f, 0.0f, 1.0f};
    }
    malla.normals[i * 3] = normal.x;
    malla.normals[i * 3 + 1] = normal.y;
    malla.normals[i * 3 + 2] = normal.z;
  }
}

void ExpresionesLiberar(Expresiones *expresiones) {
  if (expresiones == NULL) {
    return;
  }
  for (int i = 0; i < expresiones->cantidadMallas; i++) {
    free(expresiones->verticesBase != NULL ? expresiones->verticesBase[i]
                                           : NULL);
    free(expresiones->verticesActuales != NULL
             ? expresiones->verticesActuales[i]
             : NULL);
    free(expresiones->normalesBase != NULL ? expresiones->normalesBase[i]
                                           : NULL);
  }
  free(expresiones->verticesBase);
  free(expresiones->verticesActuales);
  free(expresiones->normalesBase);
  memset(expresiones, 0, sizeof(*expresiones));
}

bool ExpresionesIniciar(Expresiones *expresiones, Model modelo) {
  if (expresiones == NULL || modelo.meshCount <= 0 || modelo.meshes == NULL) {
    return false;
  }
  memset(expresiones, 0, sizeof(*expresiones));
  expresiones->cantidadMallas = modelo.meshCount;
  expresiones->verticesBase =
      calloc((size_t)modelo.meshCount, sizeof(*expresiones->verticesBase));
  expresiones->verticesActuales =
      calloc((size_t)modelo.meshCount, sizeof(*expresiones->verticesActuales));
  expresiones->normalesBase =
      calloc((size_t)modelo.meshCount, sizeof(*expresiones->normalesBase));
  if (expresiones->verticesBase == NULL ||
      expresiones->verticesActuales == NULL ||
      expresiones->normalesBase == NULL) {
    ExpresionesLiberar(expresiones);
    return false;
  }

  Vector3 minimo = {FLT_MAX, FLT_MAX, FLT_MAX};
  Vector3 maximo = {-FLT_MAX, -FLT_MAX, -FLT_MAX};
  for (int m = 0; m < modelo.meshCount; m++) {
    Mesh malla = modelo.meshes[m];
    if (malla.vertices == NULL || malla.vertexCount <= 0) {
      ExpresionesLiberar(expresiones);
      return false;
    }
    size_t bytesVertices =
        (size_t)malla.vertexCount * 3 * sizeof(*malla.vertices);
    expresiones->verticesBase[m] = malloc(bytesVertices);
    expresiones->verticesActuales[m] = malloc(bytesVertices);
    if (expresiones->verticesBase[m] == NULL ||
        expresiones->verticesActuales[m] == NULL) {
      ExpresionesLiberar(expresiones);
      return false;
    }
    memcpy(expresiones->verticesBase[m], malla.vertices, bytesVertices);
    memcpy(expresiones->verticesActuales[m], malla.vertices, bytesVertices);

    if (malla.texcoords == NULL) {
      malla.texcoords = MemAlloc(
          (unsigned int)malla.vertexCount * 2 * sizeof(*malla.texcoords));
      if (malla.texcoords == NULL) {
        ExpresionesLiberar(expresiones);
        return false;
      }
      modelo.meshes[m].texcoords = malla.texcoords;
    }

    if (malla.normals != NULL) {
      size_t bytesNormales =
          (size_t)malla.vertexCount * 3 * sizeof(*malla.normals);
      expresiones->normalesBase[m] = malloc(bytesNormales);
      if (expresiones->normalesBase[m] == NULL) {
        ExpresionesLiberar(expresiones);
        return false;
      }
      memcpy(expresiones->normalesBase[m], malla.normals, bytesNormales);
    }

    for (int i = 0; i < malla.vertexCount; i++) {
      Vector3 vertice = {malla.vertices[i * 3], malla.vertices[i * 3 + 1],
                         malla.vertices[i * 3 + 2]};
      minimo.x = fminf(minimo.x, vertice.x);
      minimo.y = fminf(minimo.y, vertice.y);
      minimo.z = fminf(minimo.z, vertice.z);
      maximo.x = fmaxf(maximo.x, vertice.x);
      maximo.y = fmaxf(maximo.y, vertice.y);
      maximo.z = fmaxf(maximo.z, vertice.z);
    }
  }

  expresiones->centro = Vector3Scale(Vector3Add(minimo, maximo), 0.5f);
  expresiones->mitadAncho = (maximo.x - minimo.x) * 0.5f;
  expresiones->mitadAlto = (maximo.y - minimo.y) * 0.5f;
  if (expresiones->mitadAncho <= 0.0f || expresiones->mitadAlto <= 0.0f) {
    ExpresionesLiberar(expresiones);
    return false;
  }

  for (int m = 0; m < modelo.meshCount; m++) {
    Mesh malla = modelo.meshes[m];
    float *base = expresiones->verticesBase[m];
    for (int i = 0; i < malla.vertexCount; i++) {
      malla.texcoords[i * 2] =
          (base[i * 3] - expresiones->centro.x) /
              (2.0f * expresiones->mitadAncho) +
          0.5f;
      malla.texcoords[i * 2 + 1] =
          0.5f - (base[i * 3 + 1] - expresiones->centro.y) /
                     (2.0f * expresiones->mitadAlto);
    }
    int bytesTexcoords =
        malla.vertexCount * 2 * (int)sizeof(*malla.texcoords);
    if (malla.vboId == NULL) {
      ExpresionesLiberar(expresiones);
      return false;
    }
    if (malla.vboId[1] != 0) {
      UpdateMeshBuffer(malla, 1, malla.texcoords, bytesTexcoords, 0);
    } else {
      malla.vboId[1] = rlLoadVertexBuffer(malla.texcoords, bytesTexcoords,
                                          false);
      if (malla.vboId[1] == 0) {
        ExpresionesLiberar(expresiones);
        return false;
      }
      if (malla.vaoId != 0 && rlEnableVertexArray(malla.vaoId)) {
        rlEnableVertexBuffer(malla.vboId[1]);
        rlSetVertexAttribute(RL_DEFAULT_SHADER_ATTRIB_LOCATION_TEXCOORD, 2,
                             RL_FLOAT, false, 0, 0);
        rlEnableVertexAttribute(RL_DEFAULT_SHADER_ATTRIB_LOCATION_TEXCOORD);
        rlDisableVertexBuffer();
        rlDisableVertexArray();
      }
    }
  }
  return true;
}

void ExpresionesActualizar(Expresiones *expresiones, Model modelo,
                           int expresion, float delta) {
  if (expresiones == NULL || expresiones->verticesBase == NULL ||
      modelo.meshes == NULL ||
      modelo.meshCount != expresiones->cantidadMallas || expresion < 1 ||
      expresion > 6 || delta <= 0.0f) {
    return;
  }

  int cantidadControles = 0;
  const PuntoControl *controles =
      obtenerControles(expresion, &cantidadControles);
  float radio = 0.22f;
  float desplazamientoBase =
      0.05f * fmaxf(expresiones->mitadAncho, expresiones->mitadAlto);
  float interpolacion = 1.0f - expf(-12.0f * delta);

  for (int m = 0; m < modelo.meshCount; m++) {
    Mesh malla = modelo.meshes[m];
    float *base = expresiones->verticesBase[m];
    float *actual = expresiones->verticesActuales[m];
    for (int i = 0; i < malla.vertexCount; i++) {
      float x = base[i * 3];
      float y = base[i * 3 + 1];
      float z = base[i * 3 + 2];
      float xNormalizado = (x - expresiones->centro.x) /
                           expresiones->mitadAncho;
      float yNormalizado =
          (y - expresiones->centro.y) / expresiones->mitadAlto;
      float dx = 0.0f;
      float dy = 0.0f;
      float dz = 0.0f;

      for (int c = 0; c < cantidadControles; c++) {
        float separacionX = xNormalizado - controles[c].x;
        float separacionY = yNormalizado - controles[c].y;
        float distanciaCuadrada =
            separacionX * separacionX + separacionY * separacionY;
        float peso = expf(-0.5f * distanciaCuadrada / (radio * radio));
        dx += controles[c].dx * desplazamientoBase * peso;
        dy += controles[c].dy * desplazamientoBase * peso;
        dz += controles[c].dz * desplazamientoBase * peso;
      }

      actual[i * 3] += (x + dx - actual[i * 3]) * interpolacion;
      actual[i * 3 + 1] += (y + dy - actual[i * 3 + 1]) * interpolacion;
      actual[i * 3 + 2] += (z + dz - actual[i * 3 + 2]) * interpolacion;
      malla.vertices[i * 3] = actual[i * 3];
      malla.vertices[i * 3 + 1] = actual[i * 3 + 1];
      malla.vertices[i * 3 + 2] = actual[i * 3 + 2];
    }

    calcularNormales(malla, expresiones->normalesBase[m]);
    UpdateMeshBuffer(malla, 0, malla.vertices,
                     malla.vertexCount * 3 * (int)sizeof(*malla.vertices), 0);
    if (malla.normals != NULL) {
      UpdateMeshBuffer(
          malla, 2, malla.normals,
          malla.vertexCount * 3 * (int)sizeof(*malla.normals), 0);
    }
  }
}

const char *ExpresionNombre(int expresion) {
  if (expresion < 1 || expresion > 6) {
    return nombresExpresiones[1];
  }
  return nombresExpresiones[expresion];
}
