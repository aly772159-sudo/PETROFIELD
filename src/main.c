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
static float camDist = 9.0f, camYaw = 0.4f, camHeight = 1.5f;
static float bitAngle = 0.0f;
static SceCtrlData pad;

typedef struct { float x,y,z; unsigned int color; } Vertex;
#define VTYPE (GU_VERTEX_32BITF | GU_COLOR_8888 | GU_TRANSFORM_3D)

static void drawBox(float x,float y,float z,float sx,float sy,float sz,unsigned int color) {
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
    drawLine(-1.2f,-1.0f,-0.8f, -0.35f,4.0f,-0.25f,steel);
    drawLine( 1.2f,-1.0f,-0.8f,  0.35f,4.0f,-0.25f,steel);
    drawLine(-1.2f,-1.0f, 0.8f, -0.35f,4.0f, 0.25f,steel);
    drawLine( 1.2f,-1.0f, 0.8f,  0.35f,4.0f, 0.25f,steel);
    drawLine(-0.85f,1.0f,0.6f, 0.85f,1.0f,0.6f,dark);
    drawLine(-0.68f,2.0f,0.45f, 0.68f,2.0f,0.45f,dark);
    drawLine(-0.52f,3.0f,0.35f, 0.52f,3.0f,0.35f,dark);
    drawBox(0,4.0f,0,0.55f,0.12f,0.55f,yellow);
    drawBox(-3.0f,-0.75f,1.5f,0.8f,0.45f,0.7f,0xff287e9b);
    drawBox( 3.0f,-0.75f,1.5f,0.8f,0.45f,0.7f,0xff287e9b);

    /* Rotating drill string */
    sceGumPushMatrix();
    sceGumRotateY(bitAngle);
    drawBox(0,-0.1f,0,0.09f,1.0f,0.09f,yellow);
    sceGumPopMatrix();
}

static void drawSubsurface(void) {
    unsigned int soil1=0xff795b40, soil2=0xff5d4939, casing=0xffc5d1d4, mud=0xff168da5;
    drawBox(0,-3.0f,-2.0f,4.2f,1.0f,0.45f,soil1);
    drawBox(0,-5.0f,-2.0f,4.2f,1.0f,0.45f,soil2);
    drawBox(0,-7.0f,-2.0f,4.2f,1.0f,0.45f,soil1);
    drawBox(-0.45f,-4.2f,-1.0f,0.10f,3.4f,0.10f,casing);
    drawBox( 0.45f,-4.2f,-1.0f,0.10f,3.4f,0.10f,casing);
    drawBox(0,-4.2f,-1.0f,0.28f,3.25f,0.08f,mud);

    sceGumPushMatrix();
    sceGumTranslate(&((ScePspFVector3){0, -3.7f, -0.72f}));
    sceGumRotateY(bitAngle);
    drawBox(0,0,0,0.085f,3.7f,0.085f,0xffe5e9e7);
    drawBox(0,-2.3f,0,0.18f,0.9f,0.18f,0xff9caeb6);
    drawBox(0,-3.35f,0,0.34f,0.18f,0.34f,0xffd9b04e);
    sceGumPopMatrix();
}

static void drawWorld(void) {
    sceGuClearColor(0xff172b3a);
    sceGuClearDepth(0);
    sceGuClear(GU_COLOR_BUFFER_BIT|GU_DEPTH_BUFFER_BIT);
    sceGumMatrixMode(GU_PROJECTION); sceGumLoadIdentity();
    sceGumPerspective(55.0f,16.0f/9.0f,0.5f,100.0f);
    sceGumMatrixMode(GU_VIEW); sceGumLoadIdentity();
    float cx = sinf(camYaw) * camDist;
    float cz = cosf(camYaw) * camDist;
    ScePspFVector3 pos={cx, camHeight, cz};
    ScePspFVector3 at={0.0f,-1.8f,0.0f};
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
    pspDebugScreenPrintf(" PETROLEUM FIELD SIMULATOR  |  PSP HOMEBREW\n");
    pspDebugScreenSetTextColor(0xffffffff);
    pspDebugScreenPrintf(" D-PAD / ANALOG: rotate & zoom   L/R: camera height\n");
    pspDebugScreenPrintf(" CROSS (X): next station   CIRCLE (O): prev station\n");
    pspDebugScreenPrintf(" START: lecture notes      SELECT: reset camera\n\n");
    pspDebugScreenSetTextColor(0xff72e5e9);
    if(scene==0) pspDebugScreenPrintf(" STATION 1: DRILLING RIG / WELL CROSS-SECTION\n");
    if(scene==1) pspDebugScreenPrintf(" STATION 2: INTERNAL & ANNULAR CAPACITY\n");
    if(scene==2) pspDebugScreenPrintf(" STATION 3: PUMP STROKES & CIRCULATION TIME\n");
    if(scene==3) pspDebugScreenPrintf(" STATION 4: BARITE & MUD VOLUME INCREASE\n");
    pspDebugScreenSetTextColor(0xffffffff);
    if(menu) {
      pspDebugScreenPrintf("\n === LECTURE FIELD GUIDE ===\n");
      if(scene==0) {
        pspDebugScreenPrintf(" Know volume inside drill string & annulus.\n");
        pspDebugScreenPrintf(" Capacities: calculated or from tables.\n");
      } else if(scene==1) {
        pspDebugScreenPrintf(" Pipe capacity = d^2 / 1029.4 (bbl/ft)\n");
        pspDebugScreenPrintf(" Annular capacity = (OD^2 - ID^2) / 1029.4\n");
      } else if(scene==2) {
        pspDebugScreenPrintf(" Strokes = Volume / Pump Output\n");
        pspDebugScreenPrintf(" Time (min) = Strokes / SPM\n");
      } else {
        pspDebugScreenPrintf(" Barite raises mud density (MWi -> MWf).\n");
        pspDebugScreenPrintf(" Ex: 900 bbl, 10.5->13.5 ppg = 224 sx/100bbl\n");
      }
      pspDebugScreenPrintf("\n Press START to close notes.");
    } else {
      pspDebugScreenPrintf("\n Press START to open lecture notes.");
    }
}

int main(void) {
    pspDebugScreenInit();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    startGu();
    while(1) {
        sceCtrlReadBufferPositive(&pad,1);
        bitAngle += 0.04f;
        if(pad.Buttons & PSP_CTRL_START) { menu=!menu; sceKernelDelayThread(180000); }
        if(pad.Buttons & PSP_CTRL_SELECT) { menu=0; scene=0; camDist=9.0f; camYaw=0.4f; camHeight=1.5f; }
        if(!menu) {
            if(pad.Buttons & PSP_CTRL_CROSS) { scene=(scene+1)%4; sceKernelDelayThread(180000); }
            if(pad.Buttons & PSP_CTRL_CIRCLE) { scene=(scene+3)%4; sceKernelDelayThread(180000); }
            if(pad.Buttons & PSP_CTRL_LEFT) camYaw -= 0.05f;
            if(pad.Buttons & PSP_CTRL_RIGHT) camYaw += 0.05f;
            if(pad.Buttons & PSP_CTRL_UP) camDist -= 0.15f;
            if(pad.Buttons & PSP_CTRL_DOWN) camDist += 0.15f;
            if(pad.Buttons & PSP_CTRL_LTRIGGER) camHeight += 0.12f;
            if(pad.Buttons & PSP_CTRL_RTRIGGER) camHeight -= 0.12f;

            int ax = (int)pad.Lx - 128;
            int ay = (int)pad.Ly - 128;
            if(ax < -25 || ax > 25) camYaw += (ax / 128.0f) * 0.06f;
            if(ay < -25 || ay > 25) camDist += (ay / 128.0f) * 0.18f;

            if(camDist < 3.0f) camDist = 3.0f;
            if(camDist > 22.0f) camDist = 22.0f;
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
