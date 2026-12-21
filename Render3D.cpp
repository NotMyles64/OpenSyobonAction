#include "Render3D.h"
#include <SDL/SDL.h>
#include <SDL/SDL_opengl.h>
#include <math.h>

static float cameraX = 0.0f;
static float cameraY = 2.2f;
static float cameraZ = 9.0f;
static float cameraYaw = 0.0f;
static float cameraPitch = -8.0f;
static float verticalVelocity = 0.0f;
static bool grounded = true;
static Uint32 lastFrameTicks = 0;

static void cube(float x, float y, float z, float sx, float sy, float sz,
                 float r, float g, float b)
{
    float x0=x-sx/2, x1=x+sx/2, y0=y, y1=y+sy, z0=z-sz/2, z1=z+sz/2;
    glColor3f(r,g,b);
    glBegin(GL_QUADS);
    glVertex3f(x0,y0,z1); glVertex3f(x1,y0,z1); glVertex3f(x1,y1,z1); glVertex3f(x0,y1,z1);
    glVertex3f(x1,y0,z0); glVertex3f(x0,y0,z0); glVertex3f(x0,y1,z0); glVertex3f(x1,y1,z0);
    glVertex3f(x0,y0,z0); glVertex3f(x0,y0,z1); glVertex3f(x0,y1,z1); glVertex3f(x0,y1,z0);
    glVertex3f(x1,y0,z1); glVertex3f(x1,y0,z0); glVertex3f(x1,y1,z0); glVertex3f(x1,y1,z1);
    glVertex3f(x0,y1,z1); glVertex3f(x1,y1,z1); glVertex3f(x1,y1,z0); glVertex3f(x0,y1,z0);
    glVertex3f(x0,y0,z0); glVertex3f(x1,y0,z0); glVertex3f(x1,y0,z1); glVertex3f(x0,y0,z1);
    glEnd();
}

static void cylinder(float x, float y, float z, float radius, float height)
{
    const int sides=20;
    glColor3f(0.10f,0.65f,0.18f);
    glBegin(GL_QUAD_STRIP);
    for(int i=0;i<=sides;i++){
        float a=(float)i*6.2831853f/(float)sides;
        float px=x+cosf(a)*radius, pz=z+sinf(a)*radius;
        glVertex3f(px,y,pz); glVertex3f(px,y+height,pz);
    }
    glEnd();
    glColor3f(0.05f,0.35f,0.10f);
    glBegin(GL_TRIANGLE_FAN);
    glVertex3f(x,y+height,z);
    for(int i=0;i<=sides;i++){
        float a=(float)i*6.2831853f/(float)sides;
        glVertex3f(x+cosf(a)*radius,y+height,z+sinf(a)*radius);
    }
    glEnd();
}

void Render3D_ResetCamera()
{
    cameraX=0.0f; cameraY=2.2f; cameraZ=9.0f;
    cameraYaw=0.0f; cameraPitch=-8.0f;
    verticalVelocity=0.0f; grounded=true;
    lastFrameTicks=SDL_GetTicks();
    SDL_WM_GrabInput(SDL_GRAB_ON);
    SDL_ShowCursor(SDL_DISABLE);
}

void Render3D_Leave()
{
    SDL_WM_GrabInput(SDL_GRAB_OFF);
    SDL_ShowCursor(SDL_ENABLE);
}

void Render3D_Render(int width, int height)
{
    Uint32 now=SDL_GetTicks();
    float dt=lastFrameTicks ? (now-lastFrameTicks)/1000.0f : 0.016f;
    lastFrameTicks=now;
    if(dt>0.05f) dt=0.05f;
    int mouseX=0, mouseY=0;
    SDL_GetRelativeMouseState(&mouseX,&mouseY);
    cameraYaw += mouseX*0.16f;
    cameraPitch -= mouseY*0.16f;
    if(cameraPitch>85.0f) cameraPitch=85.0f;
    if(cameraPitch< -85.0f) cameraPitch=-85.0f;

    Uint8* keys=SDL_GetKeyState(NULL);
    float forward=(keys[SDLK_w]?1.0f:0.0f)-(keys[SDLK_s]?1.0f:0.0f);
    float side=(keys[SDLK_d]?1.0f:0.0f)-(keys[SDLK_a]?1.0f:0.0f);
    float yaw=cameraYaw*0.0174532925f;
    float speed=5.0f*dt;
    cameraX += (sinf(yaw)*forward + cosf(yaw)*side)*speed;
    cameraZ += (-cosf(yaw)*forward + sinf(yaw)*side)*speed;
    if(keys[SDLK_SPACE] && grounded){ verticalVelocity=5.0f; grounded=false; }
    verticalVelocity -= 12.0f*dt;
    cameraY += verticalVelocity*dt;
    if(cameraY<2.2f){cameraY=2.2f;verticalVelocity=0.0f;grounded=true;}

    if(width<1 || height<1) return;
    glViewport(0,0,width,height);
    glClearColor(0.48f,0.70f,0.94f,1.0f);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    float aspect=(float)width/(float)height;
    float nearPlane=0.1f, top=nearPlane*0.577350269f;
    glFrustum(-top*aspect,top*aspect,-top,top,nearPlane,500.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glRotatef(-cameraPitch,1,0,0);
    glRotatef(-cameraYaw,0,1,0);
    glTranslatef(-cameraX,-cameraY,-cameraZ);

    // First 3D test room: shallow platform blocks and a cylindrical pipe.
    glColor3f(0.24f,0.62f,0.20f);
    glBegin(GL_QUADS);
    glVertex3f(-30,0,-30); glVertex3f(30,0,-30);
    glVertex3f(30,0,30); glVertex3f(-30,0,30);
    glEnd();
    for(int x=-8;x<=8;x++){
        cube((float)x,0.0f,-2.0f,1.0f,0.45f,3.0f,0.25f,0.68f,0.22f);
        cube((float)x,0.0f,2.0f,1.0f,0.45f,3.0f,0.25f,0.68f,0.22f);
    }
    cube(-3.0f,0.45f,-2.0f,1.0f,0.8f,3.0f,0.65f,0.30f,0.12f);
    cube(-1.0f,0.45f,-2.0f,1.0f,0.8f,3.0f,0.48f,0.48f,0.48f);
    cylinder(3.0f,0.0f,0.0f,0.65f,1.8f);
    glDisable(GL_DEPTH_TEST);
}
