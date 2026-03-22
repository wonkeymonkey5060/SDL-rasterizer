#include <SDL2/SDL.h>
#include <iostream>
#include <vector>
#include <array>
#include <algorithm>
#include <cmath>
#include <chrono>


const float PI = 3.14159265358979323846f; 
const int WIDTH = 800;
const int HEIGHT = 600;
const float FOV = 90.0f;
const float NEAR = 0.1f;
const float FAR = 100.0f;
const float ASPECT = (float)WIDTH/(float)HEIGHT;
void setPixel(SDL_Renderer* renderer, int x, int y, Uint8 r, Uint8 g, Uint8 b) {
    SDL_SetRenderDrawColor(renderer, r, g, b, 255);
    SDL_RenderDrawPoint(renderer, x, y);
}

void mat4x4Multiply(float* a, float* b, float* result) {
    for(int row = 0; row < 4; row++) {
        for(int col = 0; col < 4; col++) {
            result[col*4 + row] = 0.0f;              
            for(int k = 0; k < 4; k++) {
                result[col*4 + row] += a[k*4 + row] * b[col*4 + k];
            }
        }
    }
}

void matVecMultiply(float* mat, float* vec, float* result){
    float x = vec[0];
    float y = vec[1];
    float z = vec[2];
    float w = 1.0f;

    float tx = mat[0]*x + mat[4]*y + mat[8]*z + mat[12]*w;
    float ty = mat[1]*x + mat[5]*y + mat[9]*z + mat[13]*w;
    float tz = mat[2]*x + mat[6]*y + mat[10]*z + mat[14]*w;
    float tw = mat[3]*x + mat[7]*y + mat[11]*z + mat[15]*w;

    if (tw != 0.0f) {
        result[0] = tx / tw;
        result[1] = ty / tw;
        result[2] = tz / tw;
    } else {
        result[0] = tx;
        result[1] = ty;
        result[2] = tz;
    }
    result[3] = tw;
}



struct Vertex{
    float x, y, z, u, v;
};

struct Pixel{
    Uint8 r, g, b;
    float depth;
};

struct Poly{
    Vertex v1, v2, v3;
};


class Shader;

class Object;


class Shader{
public:
    Shader(Object* object);
    Shader(){}
    void run(Pixel* pixelBuffer);
    void polyLoop(Pixel* pixelBuffer, Poly* poly);
    void rasterize(Pixel* pixelBuffer, Vertex v1, Vertex v2, Vertex v3, float w1, float w2, float w3 );
    void genModelMatrix();
    void genPerspectiveMatrix(float fovy, float near, float far, float aspect);
private:
    Object* object;
    float modelMatrix[16];
    float perspectiveMatrix[16];
};

class Object{
    public:
        Object(){
            polys = {
                // ===== Front (+Z) =====
                { {-1,-1, 1, 0,0}, { 1,-1, 1, 1,0}, { 1, 1, 1, 1,1} },
                { {-1,-1, 1, 0,0}, { 1, 1, 1, 1,1}, {-1, 1, 1, 0,1} },

                // ===== Back (-Z) =====
                { { 1,-1,-1, 0,0}, {-1,-1,-1, 1,0}, {-1, 1,-1, 1,1} },
                { { 1,-1,-1, 0,0}, {-1, 1,-1, 1,1}, { 1, 1,-1, 0,1} },

                // ===== Left (-X) =====
                { {-1,-1,-1, 0,0}, {-1,-1, 1, 1,0}, {-1, 1, 1, 1,1} },
                { {-1,-1,-1, 0,0}, {-1, 1, 1, 1,1}, {-1, 1,-1, 0,1} },

                // ===== Right (+X) =====
                { { 1,-1, 1, 0,0}, { 1,-1,-1, 1,0}, { 1, 1,-1, 1,1} },
                { { 1,-1, 1, 0,0}, { 1, 1,-1, 1,1}, { 1, 1, 1, 0,1} },

                // ===== Top (+Y) =====
                { {-1, 1, 1, 0,0}, { 1, 1, 1, 1,0}, { 1, 1,-1, 1,1} },
                { {-1, 1, 1, 0,0}, { 1, 1,-1, 1,1}, {-1, 1,-1, 0,1} },

                // ===== Bottom (-Y) =====
                { {-1,-1,-1, 0,0}, { 1,-1,-1, 1,0}, { 1,-1, 1, 1,1} },
                { {-1,-1,-1, 0,0}, { 1,-1, 1, 1,1}, {-1,-1, 1, 0,1} },
            };
            shader = Shader(this);
            position = {0.0f, 0.0f, 6.5f};
            rotation = {0.0f, 0.0f, 0.0f};
            scale = {1.0f, 1.0f, 1.0f};
        }
        void draw(Pixel* pixelBuffer){
            shader.run(pixelBuffer);
        }
        std::vector<Poly> polys;
        std::array<float, 3> position;
        std::array<float, 3> rotation;
        std::array<float, 3> scale;
    private:
        /*
        char shaderStorage[1024];
        Shader* shader = nullptr; */
        Shader shader;
};




Shader::Shader(Object* object){
    this->object = object;   
        genPerspectiveMatrix(90.0f, 0.1f, 100.0f, (float)WIDTH/(float)HEIGHT);
}

void Shader::run(Pixel* pixelBuffer){
    genModelMatrix();
    for(Poly poly : object->polys){
        polyLoop(pixelBuffer, &poly); 
    }
}

void::Shader::genModelMatrix(){
    float tx = object->position[0];
    float ty = object->position[1];
    float tz = object->position[2];

    float rx = PI/180 * object->rotation[0];
    float ry = PI/180 * object->rotation[1];
    float rz = PI/180 * object->rotation[2];

    float sinx = sin(rx);
    float cosx = cos(rx);

    float siny = sin(ry);
    float cosy = cos(ry);

    float sinz = sin(rz);
    float cosz = cos(rz);

    float scalex = object->scale[0];
    float scaley = object->scale[1];
    float scalez = object->scale[2];

    float translationMatrix[16] = {
    1, 0, 0, 0,
    0, 1, 0, 0, 
    0, 0, 1, 0, 
    -tx, ty, tz, 1
    };

    float rotationX[16] = {
    1, 0, 0, 0,
    0, cosx, sinx, 0,
    0, -sinx, cosx, 0,
    0, 0, 0, 1
    };

    float rotationY[16] = {
    cosy, 0, -siny, 0,
    0, 1, 0, 0,
    siny, 0, cosy, 0,
    0, 0, 0, 1
    };

    float rotationZ[16] = {
    cosz, -sinz, 0, 0,
    sinz, cosz, 0, 0,
    0, 0, 1, 0,
    0, 0, 0, 1
    };

    float scaleMatrix[16] = {
    -scalex, 0, 0, 0,
    0, scaley, 0, 0,
    0, 0, scalez, 0,
    0, 0, 0, 1
    };

    //float rotationMatrix[16] = rotationX;

    float tempMatrix[16];
    float tempMatrix2[16];
    float tempRotation[16];
    float rotationMatrix[16];
    mat4x4Multiply(rotationX, rotationY, tempRotation);
    mat4x4Multiply(tempRotation, rotationZ, rotationMatrix);
    mat4x4Multiply(scaleMatrix, rotationMatrix, tempMatrix2);
    mat4x4Multiply(translationMatrix, tempMatrix2, tempMatrix);
    
    for(int i = 0; i < 16; i++){
        modelMatrix[i] = tempMatrix[i];
    }


}

void Shader::genPerspectiveMatrix(float fovy, float near, float far, float aspect){
    float f = 1/tan((PI/180*fovy)/2.0f);
    float a = f/aspect;
    float b = f;
    float c = far/(far-near);
    float d = (-near*far)/(far-near);
    float matrix[16] = {
        a, 0, 0, 0,
        0, b, 0, 0,
        0, 0, c, -1,
        0, 0, d, 0};
    for (int i = 0; i < 16; i++){
        perspectiveMatrix[i] = matrix[i];
    }
}

void Shader::polyLoop(Pixel* pixelBuffer, Poly* poly){
    float MP[16];
    mat4x4Multiply(perspectiveMatrix, modelMatrix, MP);

    Vertex v1 = poly->v1;
    float v1b[4] = {v1.x, v1.y, v1.z, 1.0f};
    float v1c[4];
    matVecMultiply(MP, v1b, v1c);
    v1.x = v1c[0];
    v1.y = v1c[1];
    v1.z = v1c[2];

    Vertex v2 = poly->v2;
    float v2b[4] = {v2.x, v2.y, v2.z, 1.0f};
    float v2c[4];
    matVecMultiply(MP, v2b, v2c);
    v2.x = v2c[0];
    v2.y = v2c[1];
    v2.z = v2c[2];

    Vertex v3 = poly->v3;
    float v3b[4] = {v3.x, v3.y, v3.z, 1.0f};
    float v3c[4];
    matVecMultiply(MP, v3b, v3c);
    v3.x = v3c[0];
    v3.y = v3c[1];
    v3.z = v3c[2];

    //std::cout << v3c[3] << std::endl;

    rasterize(pixelBuffer, v1, v2, v3, v1c[3], v2c[3], v3c[3]);
}

void Shader::rasterize(Pixel* pixelBuffer, Vertex v1, Vertex v2, Vertex v3, float w1, float w2, float w3 ){
    int A[3] = { (int)(v1.x*(WIDTH/2.0f)+(WIDTH/2.0f)), (int)(v1.y*-1*(HEIGHT/2.0f)+HEIGHT/2.0f)};
    int B[3] = { (int)(v2.x*(WIDTH/2.0f)+(WIDTH/2.0f)), (int)(v2.y*-1*(HEIGHT/2.0f)+HEIGHT/2.0f)};
    int C[3] = { (int)(v3.x*(WIDTH/2.0f)+(WIDTH/2.0f)), (int)(v3.y*-1*(HEIGHT/2.0f)+HEIGHT/2.0f)};

    int minX = std::max(0, std::min(A[0], std::min(B[0], C[0])));
    int maxX = std::min(WIDTH,  std::max(A[0], std::max(B[0], C[0])));
    int minY = std::max(0, std::min(A[1], std::min(B[1], C[1])));
    int maxY = std::min(HEIGHT, std::max(A[1], std::max(B[1], C[1])));

    float scalarA, scalarB, scalarC;
    float vecAB[2];
    float vecCA[2];
    float vecBC[2];
    float vecD[2];
    vecAB[0] = B[0] - A[0];
    vecAB[1] = B[1] - A[1];

    vecCA[0] = A[0] - C[0];
    vecCA[1] = A[1] - C[1];

    vecBC[0] = C[0] - B[0];
    vecBC[1] = C[1] - B[1];
    float area = (vecAB[0] * vecCA[1] - vecAB[1] * vecCA[0]);
    float depth, r, g, b;
    for(int x = minX; x <= maxX; x++){  // Per-pixel testing rasterization
        for(int y = minY; y <= maxY; y++){
            vecD[0] = x - A[0];
            vecD[1] = y - A[1];
            scalarA = (vecAB[0] * vecD[1] - vecAB[1] * vecD[0]);

            vecD[0] = x - B[0];
            vecD[1] = y - B[1];
            scalarB = (vecBC[0] * vecD[1] - vecBC[1] * vecD[0]);

            vecD[0] = x - C[0];
            vecD[1] = y - C[1];
            scalarC = (vecCA[0] * vecD[1] - vecCA[1] * vecD[0]);
    
            if( (scalarA <= 0 && scalarB <= 0) && scalarC <= 0 ){    
                depth = 0.0f;
                depth += v3.z*(scalarA/area);
                depth += v1.z*(scalarB/area);
                depth += v2.z*(scalarC/area);
                
                r = v3.u*(-scalarA/area);
                r += v1.u*(-scalarB/area);
                r += v2.u*(-scalarC/area);
  

                b = v3.v*(-scalarA/area);
                b += v1.v*(-scalarB/area);
                b += v2.v*(-scalarC/area);
                
                if  (depth <= pixelBuffer[x+y*WIDTH].depth && depth > 0.0f){
                    pixelBuffer[x+y*WIDTH].depth = depth;
                    pixelBuffer[x+y*WIDTH].r = std::max(0.0f, std::min(255.0f, r*255.0f));
                    pixelBuffer[x+y*WIDTH].b = std::max(0.0f, std::min(255.0f, b*255.0f));
                }
                
            } 

        }
    }

    /* Scanline Rasterization:
    float midpointBC[2] = {(B[0] + C[0])/2.0f, (B[1] + C[1])/2.0f};
    float aMidpointDistance = std::sqrt((midpointBC[0] - A[0])*(midpointBC[0] - A[0])+(midpointBC[1] - A[1])*(midpointBC[1] - A[1]));
    float aMidpoint[2] = {midpointBC[0] - A[0], midpointBC[1] - A[1]};
    float bMidpointDistance = std::sqrt((midpointBC[0] - B[0])*(midpointBC[0] - B[0])+(midpointBC[1] - B[1])*(midpointBC[1] - B[1]));
    float bMidpoint[2] = {midpointBC[0] - B[0], midpointBC[1] - B[1]};
    float cMidpointDistance = std::sqrt((midpointBC[0] - C[0])*(midpointBC[0] - C[0])+(midpointBC[1] - C[1])*(midpointBC[1] - C[1]));
    float cMidpoint[2] = {midpointBC[0] - C[0], midpointBC[1] - C[1]};

    int sideA[2];
    int sideB[2];
    int middle[2];
    int BCDistance = std::sqrt((B[0] - C[0])*(B[0] - C[0])+(B[1] - C[1])*(B[1] - C[1]));
    int sideSideDistance;
    int sideSide[2];
    for(int y = 0; y < aMidpointDistance; y++){
        middle[0] = A[0] + y*(aMidpoint[0]/aMidpointDistance);
        middle[1] = A[1] + y*(aMidpoint[1]/aMidpointDistance);
        sideA[0] = middle[0] + (y/aMidpointDistance)*bMidpoint[0];
        sideA[1] = middle[1] + (y/aMidpointDistance)*bMidpoint[1];
        sideB[0] = middle[0] + (y/aMidpointDistance)*cMidpoint[0];
        sideB[1] = middle[1] + (y/aMidpointDistance)*cMidpoint[1];
        sideSideDistance = BCDistance*(y/aMidpointDistance);
        sideSide[0] = sideB[0] - sideA[0];
        sideSide[1] = sideB[1] - sideA[1];
        int steps = sideSideDistance;       // number of pixels to fill
        for(int i = 0; i <= steps; i++){
            float t = (float)i / steps;
            int px = (int)std::floor(sideA[0] + t*sideSide[0]);
            int py = (int)std::floor(sideA[1] + t*sideSide[1]);
            if(px >= 0 && px < WIDTH && py >= 0 && py < HEIGHT){
                pixelBuffer[px + py*WIDTH].r = 255;
            }
        }
        //std::cout << middle[0] << ", " << middle[1] << std::endl;
    }
    */
}


void mainLoop(SDL_Renderer* renderer) {
    int frames = 0;
    bool quit = false;
    SDL_Event e;
    Pixel* pixelBuffer = new Pixel[WIDTH*HEIGHT];
    Object object;
    object.position[2] = 5.0f;
    object.position[0] = 2.0f;
    float dtime = 0.0f;
    typedef std::chrono::high_resolution_clock Clock;
    int now = SDL_GetTicks64();  //gets number of milliseconds since SDL_Init()
    float lastTime = SDL_GetTicks64();

    while (!quit) {
        frames++;
        while (SDL_PollEvent(&e) != 0) {
            if (e.type == SDL_QUIT) quit = true;
        }

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        
        object.rotation[0] += 90.0*dtime;
        std::cout << dtime << std::endl;
        object.draw(&pixelBuffer[0]);

        // Draw a 2x2 square in the center
        for (int x = 0; x < WIDTH; x++){
             for (int y = 0; y < HEIGHT; y++){
                 setPixel(renderer, x, y, pixelBuffer[x+y*WIDTH].r, pixelBuffer[x+y*WIDTH].g, pixelBuffer[x+y*WIDTH].b);
                 pixelBuffer[x+y*WIDTH].r = 0;
                 pixelBuffer[x+y*WIDTH].g = 0;
                 pixelBuffer[x+y*WIDTH].b = 0;
                 pixelBuffer[x+y*WIDTH].depth = 1000.0f;
             }
        }

        SDL_RenderPresent(renderer);
        
        
        now = SDL_GetTicks64();  //gets number of milliseconds since SDL_Init()
        dtime = (now - lastTime)/1000;
        lastTime = now;
    }
}

int main(int argc, char* argv[]) {
    float matA[16] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
    float matB[16]; 
    mat4x4Multiply(matA, matA, matB);

    for(int i = 0; i < 16; i++){
        std::cout << matB[i] << std::endl;
    }
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL Error: " << SDL_GetError() << std::endl;
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow("Pixel Window", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, WIDTH, HEIGHT, SDL_WINDOW_SHOWN);
    if (!window) return 1;

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    if (!renderer) return 1;

    mainLoop(renderer);

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
