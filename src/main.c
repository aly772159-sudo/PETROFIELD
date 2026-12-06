#include <pspkernel.h>
#include <pspdebug.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <pspgum.h>
#include <math.h>
#include <string.h>
#include <stdio.h>

PSP_MODULE_INFO("PETROLEUM FIELD SIMULATOR", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

#define BUF_WIDTH 512
#define SCR_WIDTH 480
#define SCR_HEIGHT 272
#define PI 3.14159265f

static unsigned int __attribute__((aligned(16))) list[262144];
static int scene = 0;
static int menu = 0;
static float camX = 0.0f, camZ = 8.0f, camYaw = 0.0f;
static SceCtrlData pad;

typedef struct { float x,y,z; unsigned int color; } Vertex;
#define VTYPE (GU_VERTEX_32BITF | GU_COLOR_8888 | GU_TRANSFORM_3D)

static void drawBox(float x,float y,float z,float sx,float sy,float sz,unsigned int color) {
    ScePspIMatrix m;
    sceGumPushMatrix();
    sceGumTranslate(&((ScePspFVector3){x,y,z}));
    sceGumScale(&((ScePspFVector3){sx,sy,sz}));
    Vertex v[] = {
      {-1,-1,-1,color},{1,-1,-1,color},{1,1,-1,color},{-1,1,-1,color},
      {-1,-1,1,color},{1,-1,1,color},{1,1,1,color},{-1,1,1,color}
    };
    unsigned short idx[] = {
      0,1,2,0,2,3, 4,6,5,4,7,6, 0,4,5,0,5,1,
      3,2,6,3,6,7, 1,5,6,1,6,2, 0,3,7,0,7,4
    };
    sceGumDrawArray(GU_TRIANGLES, VTYPE|GU_INDEX_16BIT, 36, idx, v);
    sceGumPopMatrix();
}

static void drawLine(float x1,float y1,float z1,float x2,float y2,float z2,unsigned int c) {
    Vertex v[2]={{x1,y1,z1,c},{x2,y2,z2,c}};
    sceGumDrawArray(GU_LINES,VTYPE,2,0,v);
}

static void drawRig(void) {
    unsigned int steel=0xffb9cbd3, dark=0xff627d89, yellow=0xffe5ae42;
    drawBox(0,-1.2f,0,5.5f,0.12f,4.0f,0xff66503a);
    /* derrick legs and cross-bracing */
    drawLine(-1.2f,-1.0f,0, -0.35f,4.0f,0,steel);
    drawLine( 1.2f,-1.0f,0,  0.35f,4.0f,0,steel);
    drawLine(-1.2f,-1.0f,0,  1.2f,-1.0f,0,steel);
    drawLine(-0.35f,4.0f,0,0.35f,4.0f,0,steel);
    drawLine(-0.85f,1.0f,0,0.85f,1.0f,0,dark);
    drawLine(-0.68f,2.0f,0,0.68f,2.0f,0,dark);
    drawLine(-0.52f,3.0f,0,0.52f,3.0f,0,dark);
    drawLine(-1.2f,-1.0f,0,0.68f,2.0f,0,dark);
    drawLine(1.2f,-1.0f,0,-0.68f,2.0f,0,dark);
    drawBox(0,4.0f,0,0.55f,0.12f,0.55f,yellow);
    /* surface tanks */
    drawBox(-3.0f,-0.75f,1.5f,0.8f,0.45f,0.7f,0xff287e9b);
    drawBox( 3.0f,-0.75f,1.5f,0.8f,0.45f,0.7f,0xff287e9b);
    /* drill string */
    drawBox(0,-0.1f,0,0.07f,1.0f,0.07f,steel);
}

static void drawSubsurface(void) {
    unsigned int soil1=0xff795b40, soil2=0xff5d4939, casing=0xffc5d1d4, mud=0xff168da5;
    /* cutaway geological layers */
    drawBox(0,-3.0f,-2.0f,4.2f,1.0f,0.45f,soil1);
    drawBox(0,-5.0f,-2.0f,4.2f,1.0f,0.45f,soil2);
    drawBox(0,-7.0f,-2.0f,4.2f,1.0f,0.45f,soil1);
    /* casing walls and bore */
    drawBox(-0.45f,-4.2f,-1.0f,0.10f,3.4f,0.10f,casing);
    drawBox( 0.45f,-4.2f,-1.0f,0.10f,3.4f,0.10f,casing);
    drawBox(0,-4.2f,-1.0f,0.28f,3.25f,0.08f,mud);
    /* pipe and collars */
    drawBox(0,-3.7f,-0.72f,0.075f,3.7f,0.075f,0xffe5e9e7);
    drawBox(0,-6.0f,-0.72f,0.16f,0.9f,0.16f,0xff9caeb6);
    drawBox(0,-7.05f,-0.72f,0.32f,0.18f,0.30f,0xffd9b04e);
}

static void drawWorld(void) {
    sceGuClearColor(0xff172b3a);
    sceGuClearDepth(0);
    sceGuClear(GU_COLOR_BUFFER_BIT|GU_DEPTH_BUFFER_BIT);
    sceGumMatrixMode(GU_PROJECTION); sceGumLoadIdentity();
    sceGumPerspective(55.0f,16.0f/9.0f,0.5f,100.0f);
    sceGumMatrixMode(GU_VIEW); sceGumLoadIdentity();
    ScePspFVector3 pos={camX,1.0f,camZ};
    ScePspFVector3 at={0.0f,-1.0f,0.0f};
    ScePspFVector3 up={0.0f,1.0f,0.0f};
    sceGumLookAt(&pos,&at,&up);
    sceGumMatrixMode(GU_MODEL); sceGumLoadIdentity();
    sceGuDisable(GU_TEXTURE_2D);
    sceGuEnable(GU_DEPTH_TEST);
    sceGuShadeModel(GU_SMOOTH);
    drawRig();
    drawSubsurface();
    sceGuDisable(GU_DEPTH_TEST);
}

static void startGu(void) {
    sceGuInit();
    sceGuStart(GU_DIRECT,list);
    sceGuDrawBuffer(GU_PSM_8888,(void*)0,BUF_WIDTH);
    sceGuDispBuffer(SCR_WIDTH,SCR_HEIGHT,(void*)0x88000,BUF_WIDTH);
    sceGuDepthBuffer((void*)0x110000,BUF_WIDTH);
    sceGuOffset(2048-(SCR_WIDTH/2),2048-(SCR_HEIGHT/2));
    sceGuViewport(2048,2048,SCR_WIDTH,SCR_HEIGHT);
    sceGuDepthRange(65535,0);
    sceGuScissor(0,0,SCR_WIDTH,SCR_HEIGHT);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuFinish(); sceGuSync(0,0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
}

static void drawHud(void) {
    pspDebugScreenSetXY(1,1);
    pspDebugScreenSetTextColor(0xffffc45c);
    pspDebugScreenPrintf(" PETROLEUM FIELD SIMULATOR  |  PSP HOMEbrew\n");
    pspDebugScreenSetTextColor(0xffffffff);
    pspDebugScreenPrintf(" FIELD WORLD: Drilling Fluid Volume & Capacities\n\n");
    pspDebugScreenPrintf(" D-PAD: move camera     LEFT/RIGHT: rotate view\n");
    pspDebugScreenPrintf(" CROSS: next learning station   CIRCLE: previous\n");
    pspDebugScreenPrintf(" START: lecture panel   SELECT: return to field\n\n");
    pspDebugScreenSetTextColor(0xff72e5e9);
    if(scene==0) pspDebugScreenPrintf(" STATION 1: DRILLING RIG / WELL CROSS-SECTION\n");
    if(scene==1) pspDebugScreenPrintf(" STATION 2: INTERNAL & ANNULAR CAPACITY\n");
    if(scene==2) pspDebugScreenPrintf(" STATION 3: PUMP STROKES & CIRCULATION TIME\n");
    if(scene==3) pspDebugScreenPrintf(" STATION 4: BARITE & MUD VOLUME INCREASE\n");
    pspDebugScreenSetTextColor(0xffffffff);
    if(menu) {
      pspDebugScreenPrintf("\n\n === LECTURE FIELD GUIDE ===\n");
      if(scene==0) {
        pspDebugScreenPrintf("Know the volume inside drill string and\n");
        pspDebugScreenPrintf("the different parts of the annulus.\n");
        pspDebugScreenPrintf("Capacities can be calculated or read from tables.\n");
      } else if(scene==1) {
        pspDebugScreenPrintf("Pipe internal capacity = d^2 / 1029.4 bbl/ft\n");
        pspDebugScreenPrintf("Annular capacity = (OD^2 - ID^2) / 1029.4\n");
        pspDebugScreenPrintf("d, OD and ID are in inches.\n");
      } else if(scene==2) {
        pspDebugScreenPrintf("Strokes = volume / pump output per stroke\n");
        pspDebugScreenPrintf("Surface-to-bit: drill string volume.\n");
        pspDebugScreenPrintf("Bit-to-surface: annular volume.\n");
        pspDebugScreenPrintf("Time (min) = strokes / SPM.\n");
      } else {
        pspDebugScreenPrintf("Barite raises drilling-fluid density.\n");
        pspDebugScreenPrintf("MWi = initial mud weight; MWf = final.\n");
        pspDebugScreenPrintf("Lecture example: 900 bbl, 10.5 to 13.5 ppg.\n");
        pspDebugScreenPrintf("Actual chart value: 224 sacks/100 bbl.\n");
        pspDebugScreenPrintf("Volume rise: 22.5 bbl/100 bbl.\n");
      }
      pspDebugScreenPrintf("\nPress START to close this guide.");
    } else {
      pspDebugScreenPrintf("\n Press START to inspect the station's lecture notes.");
    }
}

int main(void) {
    pspDebugScreenInit();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    startGu();
    while(1) {
        sceCtrlReadBufferPositive(&pad,1);
        if(pad.Buttons & PSP_CTRL_START) { menu=!menu; sceKernelDelayThread(180000); }
        if(pad.Buttons & PSP_CTRL_SELECT) { menu=0; scene=0; }
        if(!menu) {
            if(pad.Buttons & PSP_CTRL_CROSS) { scene=(scene+1)%4; sceKernelDelayThread(180000); }
            if(pad.Buttons & PSP_CTRL_CIRCLE) { scene=(scene+3)%4; sceKernelDelayThread(180000); }
            if(pad.Buttons & PSP_CTRL_LEFT) camYaw-=0.025f;
            if(pad.Buttons & PSP_CTRL_RIGHT) camYaw+=0.025f;
            if(pad.Buttons & PSP_CTRL_UP) camZ-=0.06f;
            if(pad.Buttons & PSP_CTRL_DOWN) camZ+=0.06f;
            camX=sinf(camYaw)*0.7f;
        }
        sceGuStart(GU_DIRECT,list);
        drawWorld();
        sceGuFinish(); sceGuSync(0,0);
        sceGuSwapBuffers();
        pspDebugScreenSetXY(0,0);
        drawHud();
        sceDisplayWaitVblankStart();
    }
    sceGuTerm();
    sceKernelExitGame();
    return 0;
}